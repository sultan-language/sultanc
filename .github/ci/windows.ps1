# Windows CI (x64 and ARM64). PowerShell. Windows is a Native host: the
# compiler is built here with SultanC's Native backend, as on Linux and macOS,
# through bootstrap.c (build.sh and the build driver are POSIX). One job per
# workflow step (as linux.sh and macos.sh):
#
#   build         pull-request tier: one build of the compiler with the
#                 previous compiler: $env:SULTANC_PREVIOUS (the cached compiler
#                 of the base commit) when it exists, else as seed-compiler
#                 -> build\sultanc.exe
#   seed-compiler the full tier: seed -> Stage1 -> S2 (bootstrap.c with MSVC)
#                 -> build\sultanc.exe; the fixpoint job checks it apart
#   fixpoint      S2 ($env:SULTANC_FIXPOINT_COMPILER) builds S3; when they differ S3 builds S4,
#                 and S3 == S4 (common.sh, ci_fixpoint_stages)
#   seed          Stage1 from the seed (bootstrap.c, no LLVM) with every C
#                 toolchain: MSVC (cl), clang-cl, and MinGW gcc (x64). The
#                 MSVC Stage1 of the seed's commit (the last to change
#                 bootstrap-wasm/seed) rebuilds the committed seed from that
#                 commit's sources, which must match byte for byte.
#   llvm-sdk      the pinned LLVM SDK (llvm.lock) in $env:LLVM_SDK, unless cached
#   chain         (manual only) bootstrap/chain.ps1: the frozen C Stage0 ->
#                 the pinned commit's compiler -> the current compiler, equal
#                 to the seed route's; the LLVM-enabled result -> build\sultanc.exe
#   release       (release.yml) the compiler of a release: Stage1 from the seed
#                 builds the current sources once with the Native backend and
#                 the version the release reports ($env:SULTANC_RELEASE_VERSION)
#                 -> build\sultanc.exe
#   packages      the packages the compiler and the library import, for a job that
#                 takes build\sultanc.exe from another one
#   test          the test suite on build\sultanc.exe, reported to the job summary
#
# LLVM: the upstream Windows archive builds only some targets, so the SDK
# (LLVM-C.dll + LLVM-C.lib) is built from the pinned source with the pinned
# archive's clang-cl, once, and cached by the workflow in $env:LLVM_SDK.
param([Parameter(Mandatory)][ValidateSet('build', 'seed-compiler', 'fixpoint', 'seed', 'llvm-sdk', 'chain', 'release', 'packages', 'test')][string]$Job)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

function Check([string]$what) {
    if ($LASTEXITCODE -ne 0) { throw "$what failed with exit code $LASTEXITCODE" }
}

$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
Set-Location $root
$lock = Get-Content (Join-Path $PSScriptRoot 'llvm.lock') | Where-Object { $_ -match '^LLVM_VERSION=' }
$version = ($lock -split '=', 2)[1].Trim()
$arm = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$arch = if ($arm) { 'arm64' } else { 'amd64' }
$triple = if ($arm) { 'aarch64-pc-windows-msvc' } else { 'x86_64-pc-windows-msvc' }
$base = "https://github.com/llvm/llvm-project/releases/download/llvmorg-$version"
$sdk = if ($env:LLVM_SDK) { $env:LLVM_SDK } else { Join-Path $HOME "llvm-sdk-$version" }
$work = Join-Path $env:RUNNER_TEMP 'llvm-work'

# Downloads are pinned by version and file name.
function Fetch([string]$name) {
    New-Item -ItemType Directory -Force $work | Out-Null
    $file = Join-Path $work $name
    if (-not (Test-Path $file)) { Invoke-WebRequest "$base/$name" -OutFile $file }
    tar -xf $file -C $work; Check "extract $name"
}

# The pinned upstream clang-cl/lld-link (also the clang-cl seed driver).
function Get-HostLlvm {
    $bin = Join-Path $work "clang+llvm-$version-$triple\bin"
    if (-not (Test-Path "$bin\clang-cl.exe")) { Fetch "clang+llvm-$version-$triple.tar.xz" }
    return $bin
}

$hostTarget = if ($arm) { 'aarch64-windows-msvc' } else { 'x86_64-windows-msvc' }
# A compiler build runs at most this long (as SULTANC_COMPILE_TIMEOUT in
# build.sh); it takes minutes.
$compileTimeout = if ($env:SULTANC_CI_COMPILE_TIMEOUT) { [int]$env:SULTANC_CI_COMPILE_TIMEOUT } else { 5400 }

# Native MSVC developer environment of the runner's Visual Studio.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=$arch -host_arch=$arch"

# Stage1 from the seed with bootstrap.c and the C compiler named, into $out.
function Invoke-SeedStage1([string]$cc, [string]$out) {
    if (Test-Path $out) { Remove-Item -Recurse -Force $out }
    New-Item -ItemType Directory -Force $out | Out-Null
    cl /nologo "/Fe:$out\build-bootstrap.exe" bootstrap-wasm/bootstrap.c; Check 'bootstrap.c'
    & "$out\build-bootstrap.exe" "--cc=$cc" "--out=$out" --jobs=4 --stage1-only; Check "Stage1 ($cc)"
    & "$out\sultanc-stage1.exe" version; Check "Stage1 ($cc) run"
}

if ($Job -eq 'seed') {
    # 1. MSVC (cl), then the seed check: the MSVC Stage1 of the commit that
    #    last changed the seed (bootstrap-wasm/seed) rebuilds the committed seed
    #    from that commit's sources (Native-only, wasm32-wasi, -O2), which must
    #    match byte for byte. The seed is refreshed only when it can no longer
    #    build the compiler; between refreshes the sources move on. Needs the
    #    full history (fetch-depth: 0).
    $out = 'build\ci-seed-msvc'
    if ((git rev-parse --is-shallow-repository) -eq 'true') {
        throw 'seed check: a shallow checkout; the commit that last changed the seed needs the full history (fetch-depth: 0)'
    }
    $seedCommit = git log -1 --format=%H -- bootstrap-wasm/seed; Check 'seed commit'
    $head = git rev-parse HEAD; Check 'HEAD'
    $tree = '.'
    if ($seedCommit -and $seedCommit -ne $head) {
        Write-Host "seed check: the seed was last changed by $seedCommit; its sources must rebuild it"
        $tree = 'build\seed-commit'
        if (Test-Path $tree) { Remove-Item -Recurse -Force $tree }
        git worktree prune; Check 'worktree prune'
        git worktree add --detach $tree $seedCommit; Check 'worktree add'
        Invoke-SeedStage1 'cl' $out
    }
    Push-Location $tree
    try {
        Invoke-SeedStage1 'cl' $out
        # The packages the compiler imports, when the seed's commit has any.
        $packages = @()
        if (Test-Path 'Supax.lock') {
            & "$out\build-bootstrap.exe" --packages-only; Check 'packages'
            $packages = @('--package-graph=build/packages/package-graph.toml')
        }
        # The compiler is packages (compiler/*) since after the first seeds: a
        # seed's commit before that has compiler/main.sn.
        $main = 'compiler/sultanc/src/main.sn'
        $nativeOnly = 'sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn'
        if (-not (Test-Path $main)) {
            $main = 'compiler/main.sn'
            $nativeOnly = 'compiler.backend.provider.llvm.llvm_codegen=compiler/backend/provider/llvm/unavailable.sn'
        }
        & "$out\sultanc-stage1.exe" $main -O2 --backend=native --target=wasm32-wasi @packages `
            "--module-source=$nativeOnly" `
            -o "$out\sultanc.wasm"; Check 'seed rebuild'
        & "$out\sultanc-wasm2c.exe" --decompress bootstrap-wasm/seed/sultanc.wasm.zst "$out\sultanc.committed.wasm"; Check 'seed decompress'
        if ((Get-FileHash "$out\sultanc.wasm").Hash -ne (Get-FileHash "$out\sultanc.committed.wasm").Hash) {
            throw "seed check: the sources of $seedCommit (the seed's commit) give a different seed"
        }
    } finally {
        Pop-Location
    }
    Write-Host 'seed check: the committed seed is reproduced exactly from the sources of its commit'

    # 2. clang-cl (the pinned upstream clang-cl).
    Invoke-SeedStage1 (Join-Path (Get-HostLlvm) 'clang-cl.exe') 'build\ci-seed-clang-cl'

    # 3. MinGW gcc (x64 runners ship MinGW-w64).
    if (-not $arm) {
        $out = 'build\ci-seed-mingw'
        if (Test-Path $out) { Remove-Item -Recurse -Force $out }
        New-Item -ItemType Directory -Force $out | Out-Null
        gcc -O2 -o "$out\build-bootstrap.exe" bootstrap-wasm/bootstrap.c; Check 'MinGW driver'
        & "$out\build-bootstrap.exe" --cc=gcc --out=$out --stage1-only; Check 'MinGW Stage1'
        & "$out\sultanc-stage1.exe" version; Check 'MinGW Stage1 run'
    }
    exit 0
}

# --- the compiler -----------------------------------------------------------------

# One build of compiler/sultanc/src/main.sn by $producer, as the build driver and
# bootstrap.c build it: -O2, the Native backend, this host's target, Native-only
# (the LLVM provider bound to its stub); $extra adds module sources.
function Invoke-CompilerBuild([string]$producer, [string]$output, [string[]]$extra = @()) {
    New-Item -ItemType Directory -Force (Split-Path $output) | Out-Null
    Invoke-Packages
    $env:SULTANC_CACHE = 'off'
    $arguments = @('compiler/sultanc/src/main.sn', '-O2', '--backend=native', "--target=$hostTarget",
        '--package-graph=build/packages/package-graph.toml',
        '--module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn') +
        $extra + @('-o', $output)
    $process = Start-Process -FilePath $producer -ArgumentList $arguments -NoNewWindow -PassThru
    $null = $process.Handle # keeps the exit code readable after the wait
    if (-not $process.WaitForExit($compileTimeout * 1000)) {
        $process.Kill()
        throw "the compiler build by $producer ran longer than $compileTimeout seconds (hung)"
    }
    if ($process.ExitCode -ne 0) { throw "the compiler build by $producer failed with exit code $($process.ExitCode)" }
}

# bootstrap.c, built with MSVC: the seed translated to C and compiled. What
# cl prints goes to the log: anything else a function writes is part of what
# it returns, and the caller runs the returned path.
function Get-BuildBootstrap {
    New-Item -ItemType Directory -Force build | Out-Null
    cl /nologo /Fe:build\build-bootstrap.exe bootstrap-wasm/bootstrap.c | Out-Host; Check 'bootstrap.c'
    return 'build\build-bootstrap.exe'
}

# The packages the compiler imports, into build\packages (bootstrap.c); nothing
# is downloaded when they are there.
function Invoke-Packages {
    $driver = Get-BuildBootstrap
    & $driver --packages-only | Out-Host; Check 'packages'
}

# From the seed: Stage1 builds S2 -> build\sultanc.exe (bootstrap.c's default).
function Invoke-SeedCompiler {
    $driver = Get-BuildBootstrap
    & $driver --cc=cl --jobs=4; Check 'seed -> Stage1 -> compiler'
    & build\sultanc.exe version; Check 'compiler run'
}

# The previous compiler of a pull request: the cached compiler of its base
# commit, when the cache has it (an N-1 compiler); else the seed.
function Invoke-Build {
    $previous = $env:SULTANC_PREVIOUS
    if ($previous -and (Test-Path $previous)) {
        Write-Host "previous compiler: $previous (the base commit's)"
        New-Item -ItemType Directory -Force build | Out-Null
        Copy-Item -Force $previous build\ci-previous.exe
        Invoke-CompilerBuild 'build\ci-previous.exe' 'build\sultanc.exe'
        & build\sultanc.exe version; Check 'compiler run'
    } else {
        Write-Host 'previous compiler: Stage1 from the seed'
        Invoke-SeedCompiler
    }
}

# The self-host fixpoint of a compiler built earlier, with no rebuild of it, in
# the stages of common.sh's ci_fixpoint_stages: S2 is the code the previous
# compiler generates for the current sources, S3 the code they generate for
# themselves, and S3 must build itself again byte for byte.
function Invoke-Fixpoint {
    $s2 = $env:SULTANC_FIXPOINT_COMPILER
    if (-not $s2 -or -not (Test-Path $s2)) { throw 'SULTANC_FIXPOINT_COMPILER: the compiler under test' }
    $out = 'build\ci-fixpoint'
    if (Test-Path $out) { Remove-Item -Recurse -Force $out }
    New-Item -ItemType Directory -Force $out | Out-Null
    Copy-Item $s2 "$out\sultanc-s2.exe"
    Invoke-CompilerBuild "$out\sultanc-s2.exe" "$out\sultanc-s3.exe"
    if ((Get-FileHash "$out\sultanc-s2.exe").Hash -eq (Get-FileHash "$out\sultanc-s3.exe").Hash) {
        Write-Host 'fixpoint: S2 == S3'
        return
    }
    Write-Host 'S2 and S3 differ (the previous compiler generates other code); S3 builds S4'
    Invoke-CompilerBuild "$out\sultanc-s3.exe" "$out\sultanc-s4.exe"
    if ((Get-FileHash "$out\sultanc-s3.exe").Hash -ne (Get-FileHash "$out\sultanc-s4.exe").Hash) {
        throw 'fixpoint failed: S3 and S4 differ'
    }
    Write-Host 'fixpoint: S3 == S4'
}

# --- LLVM SDK and the release check ----------------------------------------------
function Write-Summary([string]$line) {
    if ($env:GITHUB_STEP_SUMMARY) { Add-Content -Path $env:GITHUB_STEP_SUMMARY -Value $line -Encoding utf8 }
    else { Write-Host "summary: $line" }
}

function Step([string]$name, [scriptblock]$body) {
    Write-Host "::group::$name"
    $watch = [Diagnostics.Stopwatch]::StartNew()
    # The step's output is also kept, so a failure can show its end outside
    # the collapsed group.
    $log = Join-Path $root 'build\ci-step.log'
    New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
    try {
        & $body *>&1 | Tee-Object -FilePath $log | Out-Host
        $ok = $true
    } catch {
        $ok = $false
        $failure = $_
    }
    $watch.Stop()
    Write-Host '::endgroup::'
    # A failed test run's failures (report.py), outside the collapsed group.
    $failures = Join-Path $root 'build\tests-failures.txt'
    if (-not $ok -and (Test-Path $failures)) { Get-Content -Encoding utf8 $failures | Write-Host }
    elseif (-not $ok -and (Test-Path $log)) {
        Write-Host "--- $name failed; the last 80 lines of its output:"
        Get-Content $log -Tail 80 | Write-Host
    }
    $time = '{0}:{1:00}' -f [int][Math]::Floor($watch.Elapsed.TotalMinutes), $watch.Elapsed.Seconds
    if ($ok) { Write-Summary "- ✅ $name ($time)" }
    else {
        Write-Summary "- ❌ ${name}: $failure ($time)"
        Write-Host "::error title=$name::$failure"
        throw $failure
    }
}

function Invoke-LlvmSdk {
    if (Test-Path "$sdk\bin\LLVM-C.dll") { Write-Host "LLVM SDK restored from cache: $sdk"; return }
    $hostLlvm = Get-HostLlvm
    Fetch "llvm-project-$version.src.tar.xz"
    $install = Join-Path $work 'install'
    cmake -S "$work\llvm-project-$version.src\llvm" -B "$work\build" -G Ninja `
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$install" `
        -DCMAKE_C_COMPILER="$hostLlvm\clang-cl.exe" -DCMAKE_CXX_COMPILER="$hostLlvm\clang-cl.exe" `
        -DCMAKE_LINKER="$hostLlvm\lld-link.exe" -DCMAKE_AR="$hostLlvm\llvm-lib.exe" `
        -DLLVM_TARGETS_TO_BUILD=all -DLLVM_BUILD_LLVM_C_DYLIB=ON `
        -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `
        -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_DIA_SDK=OFF `
        -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF `
        -DLLVM_INCLUDE_DOCS=OFF -DLLVM_ENABLE_BINDINGS=OFF -DLLVM_BUILD_UTILS=OFF `
        -DLLVM_PARALLEL_LINK_JOBS=1; Check 'LLVM configure'
    cmake --build "$work\build" --parallel 4; Check 'LLVM build'
    cmake --install "$work\build"; Check 'LLVM install'
    # Keep only what the SultanC build uses: a small cache.
    New-Item -ItemType Directory -Force "$sdk\bin", "$sdk\lib" | Out-Null
    foreach ($f in 'llvm-config.exe', 'llvm-nm.exe', 'llvm-readobj.exe', 'LLVM-C.dll') {
        Copy-Item "$install\bin\$f" "$sdk\bin\"
    }
    Copy-Item "$install\lib\LLVM-C.lib" "$sdk\lib\"
    Copy-Item -Recurse "$install\include" "$sdk\include"
    Remove-Item -Recurse -Force $work
    Write-Host "LLVM SDK built: $sdk"
}

# The release check (bootstrap/chain.ps1): the frozen C Stage0 builds the
# pinned commit's compiler, the chain climbs to the current sources, and the
# result must equal the seed route's compiler. Its LLVM-enabled compiler is
# the one the tests run.
function Invoke-Chain {
    if (-not (Test-Path "$sdk\bin\LLVM-C.dll")) { throw "no LLVM SDK in $sdk (run: windows.ps1 llvm-sdk)" }
    $env:LLVM_SDK = $sdk
    & (Join-Path $root 'bootstrap\chain.ps1'); Check 'C Stage0 chain'
    Copy-Item build\chain\sultanc-a.exe build\sultanc.exe
    Copy-Item "$sdk\bin\LLVM-C.dll" build\LLVM-C.dll
    & build\sultanc.exe version; Check 'chain compiler run'
}

# The compiler of a release (release.yml), as linux.sh and macos.sh build it
# (./build.sh --bootstrap=wasm --release-version): Stage1 from the seed builds
# the current sources once with the Native backend, the release version bound
# as the module sultanc_driver.version. The build driver's --release-version
# (tools/build/steps.sn) writes the same module; the driver does not run here
# (build.sh is POSIX), so this writes it. The self-host fixpoint is the
# nightly full tier's.
function Invoke-Release {
    $version = $env:SULTANC_RELEASE_VERSION
    if (-not $version -or $version -cnotmatch '^[A-Za-z0-9.+_-]+$') {
        throw 'set SULTANC_RELEASE_VERSION (letters, digits and . + _ - only)'
    }
    $generated = 'build\bootstrap\generated'
    New-Item -ItemType Directory -Force $generated, 'build\release' | Out-Null
    $module = "$generated\compiler_version.sn"
    $source = "// Generated by .github/ci/windows.ps1 release, as the build driver writes it for`n" +
        "// --release-version; bound to the module sultanc_driver.version in place of compiler/sultanc_driver/src/version.sn.`n" +
        "عام عرف إصدار_السلطان(): اختياري نص {`n" +
        "    أرجع اختياري.موجود(«${version}»);`n}`n"
    [IO.File]::WriteAllText((Join-Path $root $module), $source, (New-Object Text.UTF8Encoding $false))
    $driver = Get-BuildBootstrap
    & $driver --cc=cl --jobs=4 --stage1-only; Check 'Stage1 from the seed'
    Invoke-CompilerBuild 'build\bootstrap\seed\sultanc-stage1.exe' 'build\release\sultanc.exe' `
        @("--module-source=sultanc_driver.version=$($module -replace '\\', '/')")
    Copy-Item -Force build\release\sultanc.exe build\sultanc.exe
    & build\sultanc.exe version; Check 'release compiler run'
}

function Invoke-Tests {
    # The test suite is a bash script; Git for Windows provides bash on the runner.
    $env:PATH = "$sdk\bin;$env:PATH"
    # The suite's target is the machine's own, as the compiler under test was
    # built for it. ci_run.sh runs in Git for
    # Windows' bash, an x64 program that runs emulated on an ARM64 runner and
    # sees an x64 machine: the ARM64 job tested x86_64 code, and its
    # convergence check ran an x86_64 Stage3 under emulation.
    $arch = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture
    $env:TARGET = if ($arch -eq [System.Runtime.InteropServices.Architecture]::Arm64) { 'aarch64-windows-msvc' } else { 'x86_64-windows-msvc' }
    Write-Host "Test target: $env:TARGET (OS architecture $arch)"
    Remove-Item -Force -ErrorAction SilentlyContinue (Join-Path $root 'build\tests-failures.txt')
    Invoke-Packages
    & "$env:ProgramFiles\Git\bin\bash.exe" tools/tests/ci_run.sh
    $status = $LASTEXITCODE
    python "$PSScriptRoot\report.py" "$root"
    if ($status -ne 0) { throw "tests failed with exit code $status" }
}

switch ($Job) {
    'build' { Step 'Compiler from the previous compiler' { Invoke-Build } }
    'seed-compiler' { Step 'Compiler from the seed' { Invoke-SeedCompiler } }
    'fixpoint' { Step 'Fixpoint' { Invoke-Fixpoint } }
    'llvm-sdk' { Step "LLVM $version SDK" { Invoke-LlvmSdk } }
    'chain' { Step 'C Stage0 chain' { Invoke-Chain } }
    'release' { Step 'Release compiler' { Invoke-Release } }
    'packages' { Step 'Packages' { Invoke-Packages } }
    'test' { Step 'Tests' { Invoke-Tests } }
}
