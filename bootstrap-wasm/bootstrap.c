/* bootstrap.c: build SultanC from source with a C compiler.
 * Copyright 2026 SultanC contributors. MIT license (see repository LICENSE).
 *
 * Build (from the repository root; the result is build/sultanc, or
 * build/sultanc.exe on Windows, the same compiler ./build.sh gives):
 *
 *   cc -o build-bootstrap bootstrap-wasm/bootstrap.c && ./build-bootstrap   (POSIX)
 *   gcc -o build-bootstrap.exe bootstrap-wasm/bootstrap.c                   (Windows, MinGW)
 *   cl /Fe:build-bootstrap.exe bootstrap-wasm/bootstrap.c                   (Windows, MSVC)
 *
 * With a shell, ./build.sh does the same and more. The last line printed is
 *   build: compiler: build/sultanc
 *
 * Check: ./build-bootstrap --verify (with a shell: ./build.sh verify) builds
 * the compiler again with itself and requires the two to be identical.
 *
 * Maintainers: --check-seed and --update-seed compare and replace the
 * committed seed (./build.sh seed-check and ./build.sh seed-update);
 * ./build.sh chain is the release check of the frozen C Stage0.
 *
 * How it works: sultanc-wasm2c (wasm2c/) translates the committed,
 * zstd-compressed WASI seed bootstrap-wasm/seed/sultanc.wasm.zst to C; the C
 * is compiled with the runtime (runtime/w2c.c) and the WASI host
 * (runtime/wasi.c) into Stage1, the seed compiler; Stage1 compiles
 * compiler/sultanc/src/main.sn into the native compiler (Stage2), which is copied to
 * build/sultanc. Stages are intermediates in build/bootstrap/seed/, the
 * directory ./build.sh uses for the seed too: it reuses that Stage1 (the
 * seed.stamp written here is the one it checks). No shell, LLVM or
 * WebAssembly runtime is needed: a C99 compiler with gcc-style options (gcc,
 * clang, MinGW, tcc...) or MSVC-style options (cl, clang-cl: chosen by the
 * compiler's name, or with --msvc).
 *
 * The compiler and the library import packages, which Supax gets for build.sh
 * where it is installed. Here, for a machine without it, git
 * fetches the sources of the ones Supax.lock and library/Supax.lock pin into
 * build/packages/ (docs/en/internals/bootstrap.md, "Packages"). Their
 * repositories are kept where Supax keeps its own ($SUPAX_HOME/git or
 * ~/.supax/git), so a build needs the network only for a commit this machine
 * never had.
 *
 * Options
 *   --cc=CC          C compiler command (default: $CC, else "cc")
 *   --cflags=FLAGS   C flags (default: $CFLAGS, else "-std=c99 -O2", or
 *                    "/nologo /O2" for an MSVC-style compiler)
 *   --msvc           the C compiler takes MSVC-style options (cl, clang-cl)
 *   --jobs=N         parallel C compilations (default 4)
 *   --output=PATH    where the compiler goes (default build/sultanc, or
 *                    build/cross/TRIPLE/sultanc for another --target)
 *   --out=DIR        directory of the intermediates (default
 *                    build/bootstrap/seed)
 *   --target=TRIPLE  target of the compiler (default: this host)
 *   --verbose        show each command as it runs, and its output
 *   --packages-only  only fetch the packages into build/packages/
 *   --stage1-only    stop after the seed compiler (Stage1); it is copied to
 *                    --output only when --output is given
 *   --verify         build Stage3 with Stage2 and, when the two differ (a seed
 *                    older than the sources generates other code), Stage4 with
 *                    Stage3; the last two must be identical. Stage3 is kept
 *   --check-seed     rebuild the seed with Stage2 and compare it, byte for byte,
 *                    with the committed seed decompressed (exit status 3 when
 *                    they differ)
 *   --update-seed    rebuild the seed with Stage2 and replace the committed one
 *                    (needs the `zstd` command)
 *
 * Stage2 needs SultanC's Native backend for the host: x86_64-linux,
 * aarch64-linux-gnu, arm64-darwin, x86_64-darwin, x86_64-windows-msvc and
 * aarch64-windows-msvc (NATIVE_TARGETS). On other hosts build/sultanc is
 * Stage1, the seed compiler, which works there and builds for those targets
 * and wasm32-wasi; a host-native compiler there needs an LLVM-enabled
 * compiler.
 *
 * The compilers are Native-only: compiler/sultanc/src/main.sn is compiled with the LLVM
 * provider boundary bound to unavailable.sn (docs/en/internals/compiler-architecture.md),
 * always at an explicit -O2 (without -O the compiler optimizes nothing).
 */
#if defined(_WIN32)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <direct.h>
#include <windows.h>
#else
/* The other systems declare everything unless one of these asks for less. */
#if defined(__linux__)
#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#if !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE
#endif
#endif
#include <fcntl.h>
#include <sys/file.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SEED "bootstrap-wasm/seed/sultanc.wasm.zst"
#define SELF "bootstrap-wasm/bootstrap.c"
/* The packages the compiler imports, and their graphs. The directory is
 * inside the checkout and the graph's paths are relative, so the compiler
 * built does not depend on where the checkout is. */
#define PACKAGES_DIR "build/packages"
#define PACKAGES_GRAPH PACKAGES_DIR "/package-graph.toml"
#define PACKAGES "--package-graph=" PACKAGES_GRAPH
/* The library's own: the compiler reads it beside the library's packages. */
#define LIBRARY_GRAPH "library/package-graph.toml"
#define NATIVE_ONLY \
    "--module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn"
/* The translator's sources, and the translated seed's units. */
static const char *const wasm2c_sources[] = {"common.c", "stream.c", "module.c", "funcgen.c", "output.c", "main.c"};
#define UNITS 8

#if defined(_WIN32)
#define EXE ".exe"
#else
#define EXE ""
#endif

/* The compiler for this host, as ./build.sh leaves it, and the stamp the build
 * driver (tools/build) keeps beside it ("seed compiler" when it is Stage1, on
 * a host without a native backend). */
#define COMPILER "build/sultanc" EXE
#define COMPILER_STAMP "build/sultanc.stamp"

static const char *cc = "cc";
static const char *cflags = NULL;
/* The C compiler takes MSVC-style options (cl, clang-cl). */
static int msvc = 0;

/* Whether a C compiler command names cl or clang-cl (any directory, any case,
 * with or without .exe). */
static int msvc_name(const char *command) {
    const char *base = command, *p;
    char name[16];
    size_t n = 0;
    for (p = command; *p && *p != ' '; p++)
        if (*p == '/' || *p == '\\') base = p + 1;
    while (base[n] && base[n] != ' ' && n + 1 < sizeof(name)) {
        char c = base[n];
        name[n] = (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        n++;
    }
    name[n] = 0;
    return strcmp(name, "cl") == 0 || strcmp(name, "cl.exe") == 0 || strcmp(name, "clang-cl") == 0 ||
           strcmp(name, "clang-cl.exe") == 0;
}
/* The intermediates: the same directory ./build.sh gets the seed compiler in. */
static const char *out_dir = "build/bootstrap/seed";
static int jobs = 4;
/* --verbose: each command is shown and its output goes to the terminal.
 * Otherwise a command's output goes to a log, shown only when it fails. */
static int verbose = 0;
static const char *command_log = NULL;

static void fail(const char *fmt, ...) {
    va_list ap;
    fflush(stdout);
    va_start(ap, fmt);
    fputs("build: error: ", stderr);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

/* One line of progress. */
static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fputs("build: ", stdout);
    vprintf(fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}

static char *fmt(const char *f, ...) {
    va_list ap;
    int n;
    char *s;
    va_start(ap, f);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) fail("formatting failed");
    s = (char *)malloc((size_t)n + 1);
    if (!s) fail("out of memory");
    va_start(ap, f);
    vsnprintf(s, (size_t)n + 1, f, ap);
    va_end(ap);
    return s;
}

/* ---- host commands -------------------------------------------------------------- */

#if defined(_WIN32)
/* cmd.exe: double quotes; paths may not contain them. */
static char *quote(const char *s) {
    if (strchr(s, '"')) fail("path contains a double quote: %s", s);
    return fmt("\"%s\"", s);
}
/* cmd /c strips one outer pair of quotes from a command that starts with one. */
static char *shell_line(const char *cmd) { return fmt("\"%s\"", cmd); }
#else
/* /bin/sh: single quotes. */
static char *quote(const char *s) {
    size_t n = 3, i, j = 0;
    char *q;
    for (i = 0; s[i]; i++) n += s[i] == '\'' ? 4 : 1;
    q = (char *)malloc(n);
    if (!q) fail("out of memory");
    q[j++] = '\'';
    for (i = 0; s[i]; i++) {
        if (s[i] == '\'') { memcpy(q + j, "'\\''", 4); j += 4; }
        else q[j++] = s[i];
    }
    q[j++] = '\'';
    q[j] = 0;
    return q;
}
static char *shell_line(const char *cmd) { return fmt("%s", cmd); }
#endif

/* The command as the shell runs it: without --verbose its output (standard
 * output and errors, the same for sh and cmd.exe) goes to log. */
static char *logged(const char *cmd, const char *log) {
    if (verbose || !log) return fmt("%s", cmd);
    return fmt("%s > %s 2>&1", cmd, quote(log));
}

/* Stops with the command that failed and, without --verbose, its output. */
static void command_failed(const char *cmd, const char *log, int status) {
    FILE *f;
    fflush(stdout);
    fprintf(stderr, "build: error: this command failed (status %d):\n  %s\n", status, cmd);
    if (!verbose && log && (f = fopen(log, "rb")) != NULL) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) fwrite(buf, 1, n, stderr);
        fclose(f);
    }
    exit(1);
}

/* The status of a command, 0 when it succeeds. */
static int status_of(const char *cmd) {
    int rc;
    if (verbose) printf("+ %s\n", cmd);
    fflush(stdout);
    rc = system(shell_line(logged(cmd, command_log)));
#if !defined(_WIN32)
    if (rc != -1) rc = WIFEXITED(rc) ? WEXITSTATUS(rc) : 128;
#endif
    return rc;
}

static void run(const char *cmd) {
    int rc = status_of(cmd);
    if (rc != 0) command_failed(cmd, command_log, rc);
}

/* Runs `count` commands, at most `jobs` at a time; command i logs to logs[i].
 * When one fails, the others already running finish, and the first failure is
 * reported. */
static void run_parallel(char **cmds, char **logs, int count) {
    int failed = -1, failed_status = 0;
#if defined(_WIN32)
    HANDLE running[MAXIMUM_WAIT_OBJECTS];
    int which[MAXIMUM_WAIT_OBJECTS];
    int next = 0, n = 0, limit = jobs > MAXIMUM_WAIT_OBJECTS ? MAXIMUM_WAIT_OBJECTS : jobs;
    while (next < count || n > 0) {
        while (n < limit && next < count && failed < 0) {
            STARTUPINFOA si;
            PROCESS_INFORMATION pi;
            char *line = fmt("cmd.exe /c %s", shell_line(logged(cmds[next], logs[next])));
            memset(&si, 0, sizeof(si));
            si.cb = sizeof(si);
            if (verbose) printf("+ %s\n", cmds[next]);
            fflush(stdout);
            if (!CreateProcessA(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
                fail("cannot start: %s", cmds[next]);
            CloseHandle(pi.hThread);
            which[n] = next;
            running[n++] = pi.hProcess;
            next++;
        }
        if (n > 0) {
            DWORD w = WaitForMultipleObjects((DWORD)n, running, FALSE, INFINITE), code = 1;
            int k;
            if (w >= WAIT_OBJECT_0 + (DWORD)n) fail("wait failed"); /* WAIT_OBJECT_0 is 0 */
            k = (int)(w - WAIT_OBJECT_0);
            GetExitCodeProcess(running[k], &code);
            CloseHandle(running[k]);
            if (code != 0 && failed < 0) { failed = which[k]; failed_status = (int)code; }
            --n;
            running[k] = running[n];
            which[k] = which[n];
        }
        if (failed >= 0 && n == 0) break;
    }
#else
    int next = 0, running = 0;
    pid_t *pids = (pid_t *)calloc((size_t)count, sizeof(*pids));
    if (!pids) fail("out of memory");
    while (next < count || running > 0) {
        while (running < jobs && next < count && failed < 0) {
            pid_t pid;
            char *line = logged(cmds[next], logs[next]);
            if (verbose) printf("+ %s\n", cmds[next]);
            fflush(stdout);
            pid = fork();
            if (pid < 0) fail("fork failed");
            if (pid == 0) {
                execl("/bin/sh", "sh", "-c", line, (char *)NULL);
                _exit(127);
            }
            pids[next] = pid;
            next++;
            running++;
        }
        if (running > 0) {
            int status, k;
            pid_t pid = wait(&status);
            if (pid < 0) fail("wait failed");
            running--;
            for (k = 0; k < next && pids[k] != pid; k++) {}
            if ((!WIFEXITED(status) || WEXITSTATUS(status) != 0) && failed < 0 && k < next) {
                failed = k;
                failed_status = WIFEXITED(status) ? WEXITSTATUS(status) : 128;
            }
        }
        if (failed >= 0 && running == 0) break;
    }
    free(pids);
#endif
    if (failed >= 0) command_failed(cmds[failed], logs[failed], failed_status);
}

/* ---- files ------------------------------------------------------------------------ */

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

/* Creates a directory and those above it. Returns whether it is there. */
static int try_make_dir(const char *path) {
    char *copy = fmt("%s", path), *p;
    int made = 1;
    for (p = copy + 1; made; p++) {
        if ((*p == '/' || *p == '\\' || *p == 0) && p[-1] != ':') {
            char c = *p;
            int rc;
            *p = 0;
#if defined(_WIN32)
            rc = _mkdir(copy);
#else
            rc = mkdir(copy, 0777);
#endif
            made = rc == 0 || errno == EEXIST || file_exists(copy);
            *p = c;
        }
        if (*p == 0) break;
    }
    free(copy);
    return made;
}

static void make_dir(const char *path) {
    if (!try_make_dir(path)) fail("cannot create %s", path);
}

/* Removes a directory and what it has. */
static void remove_dir(const char *path) {
#if defined(_WIN32)
    char *copy = fmt("%s", path), *p;
    for (p = copy; *p; p++)
        if (*p == '/') *p = '\\';
    run(fmt("rmdir /s /q %s", quote(copy)));
    free(copy);
#else
    run(fmt("rm -rf %s", quote(path)));
#endif
}

/* The directory part of a path ("" for a bare name). */
static char *dir_of(const char *path) {
    char *copy = fmt("%s", path), *p, *last = NULL;
    for (p = copy; *p; p++)
        if (*p == '/' || *p == '\\') last = p;
    if (last) *last = 0;
    else copy[0] = 0;
    return copy;
}

static int same_file_contents(const char *a, const char *b) {
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int same = 1;
    if (!fa || !fb) fail("cannot open %s or %s", a, b);
    for (;;) {
        int ca = getc(fa), cb = getc(fb);
        if (ca != cb) { same = 0; break; }
        if (ca == EOF) break;
    }
    fclose(fa);
    fclose(fb);
    return same;
}

static void set_executable(const char *path) {
#if defined(_WIN32)
    (void)path; /* the .exe suffix makes it runnable */
#else
    /* WASI Preview 1 cannot set permission bits; Stage1 writes a plain file. */
    if (chmod(path, 0755) != 0) fail("cannot make %s executable", path);
#endif
}

/* Renames from to to, replacing to (rename does not replace on Windows). */
static void replace_file(const char *from, const char *to) {
    if (rename(from, to) != 0) {
        remove(to);
        if (rename(from, to) != 0) fail("cannot replace %s", to);
    }
}

/* Copies the compiler `from` to `to` through a temporary beside it, so `to` is
 * never half written; the copy is executable. */
static void install(const char *from, const char *to) {
    char *dir = dir_of(to), *tmp = fmt("%s.new", to), buf[65536];
    FILE *in, *out;
    size_t n;
    if (*dir) make_dir(dir);
    in = fopen(from, "rb");
    if (!in) fail("cannot read %s", from);
    out = fopen(tmp, "wb");
    if (!out) fail("cannot write %s", tmp);
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        if (fwrite(buf, 1, n, out) != n) fail("cannot write %s", tmp);
    if (ferror(in)) fail("cannot read %s", from);
    fclose(in);
    if (fclose(out) != 0) fail("cannot write %s", tmp);
    set_executable(tmp);
    replace_file(tmp, to);
    /* The build driver's stamp describes the compiler it built there; this one
     * replaces it, so the next ./build.sh builds a step of its own. */
    if (strcmp(to, COMPILER) == 0) remove(COMPILER_STAMP);
}

/* ---- the seed stamp ---------------------------------------------------------------- */

/* SHA-256 (FIPS 180-4), 32-bit words in unsigned long. */
#define W32(x) ((x) & 0xffffffffUL)
#define ROR(x, n) W32(((x) >> (n)) | ((x) << (32 - (n))))
typedef struct {
    unsigned long h[8];
    unsigned char block[64];
    size_t used;
    unsigned long long total;
} sha256_state;

static const unsigned long sha256_k[64] = {
    0x428a2f98UL, 0x71374491UL, 0xb5c0fbcfUL, 0xe9b5dba5UL, 0x3956c25bUL, 0x59f111f1UL, 0x923f82a4UL, 0xab1c5ed5UL,
    0xd807aa98UL, 0x12835b01UL, 0x243185beUL, 0x550c7dc3UL, 0x72be5d74UL, 0x80deb1feUL, 0x9bdc06a7UL, 0xc19bf174UL,
    0xe49b69c1UL, 0xefbe4786UL, 0x0fc19dc6UL, 0x240ca1ccUL, 0x2de92c6fUL, 0x4a7484aaUL, 0x5cb0a9dcUL, 0x76f988daUL,
    0x983e5152UL, 0xa831c66dUL, 0xb00327c8UL, 0xbf597fc7UL, 0xc6e00bf3UL, 0xd5a79147UL, 0x06ca6351UL, 0x14292967UL,
    0x27b70a85UL, 0x2e1b2138UL, 0x4d2c6dfcUL, 0x53380d13UL, 0x650a7354UL, 0x766a0abbUL, 0x81c2c92eUL, 0x92722c85UL,
    0xa2bfe8a1UL, 0xa81a664bUL, 0xc24b8b70UL, 0xc76c51a3UL, 0xd192e819UL, 0xd6990624UL, 0xf40e3585UL, 0x106aa070UL,
    0x19a4c116UL, 0x1e376c08UL, 0x2748774cUL, 0x34b0bcb5UL, 0x391c0cb3UL, 0x4ed8aa4aUL, 0x5b9cca4fUL, 0x682e6ff3UL,
    0x748f82eeUL, 0x78a5636fUL, 0x84c87814UL, 0x8cc70208UL, 0x90befffaUL, 0xa4506cebUL, 0xbef9a3f7UL, 0xc67178f2UL};

static void sha256_init(sha256_state *s) {
    static const unsigned long iv[8] = {0x6a09e667UL, 0xbb67ae85UL, 0x3c6ef372UL, 0xa54ff53aUL,
                                        0x510e527fUL, 0x9b05688cUL, 0x1f83d9abUL, 0x5be0cd19UL};
    memcpy(s->h, iv, sizeof(iv));
    s->used = 0;
    s->total = 0;
}

static void sha256_block(sha256_state *s, const unsigned char *p) {
    unsigned long w[64], v[8], t1, t2;
    int i;
    for (i = 0; i < 16; i++)
        w[i] = ((unsigned long)p[4 * i] << 24) | ((unsigned long)p[4 * i + 1] << 16) |
               ((unsigned long)p[4 * i + 2] << 8) | (unsigned long)p[4 * i + 3];
    for (i = 16; i < 64; i++) {
        unsigned long s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        unsigned long s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = W32(w[i - 16] + s0 + w[i - 7] + s1);
    }
    for (i = 0; i < 8; i++) v[i] = s->h[i];
    for (i = 0; i < 64; i++) {
        t1 = W32(v[7] + (ROR(v[4], 6) ^ ROR(v[4], 11) ^ ROR(v[4], 25)) + ((v[4] & v[5]) ^ (W32(~v[4]) & v[6])) +
                 sha256_k[i] + w[i]);
        t2 = W32((ROR(v[0], 2) ^ ROR(v[0], 13) ^ ROR(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2])));
        v[7] = v[6];
        v[6] = v[5];
        v[5] = v[4];
        v[4] = W32(v[3] + t1);
        v[3] = v[2];
        v[2] = v[1];
        v[1] = v[0];
        v[0] = W32(t1 + t2);
    }
    for (i = 0; i < 8; i++) s->h[i] = W32(s->h[i] + v[i]);
}

static void sha256_update(sha256_state *s, const unsigned char *p, size_t n) {
    s->total += n;
    while (n > 0) {
        size_t take = 64 - s->used;
        if (take > n) take = n;
        memcpy(s->block + s->used, p, take);
        s->used += take;
        p += take;
        n -= take;
        if (s->used == 64) {
            sha256_block(s, s->block);
            s->used = 0;
        }
    }
}

/* The digest as 64 lowercase hexadecimal digits (as sha256sum prints it). */
static void sha256_hex(sha256_state *s, char out[65]) {
    static const char digits[] = "0123456789abcdef";
    unsigned long long bits = s->total * 8;
    unsigned char pad = 0x80, len[8];
    int i;
    for (i = 0; i < 8; i++) len[i] = (unsigned char)(bits >> (56 - 8 * i));
    sha256_update(s, &pad, 1);
    pad = 0;
    while (s->used != 56) sha256_update(s, &pad, 1);
    sha256_update(s, len, 8);
    for (i = 0; i < 32; i++) {
        unsigned long b = (s->h[i / 4] >> (24 - 8 * (i % 4))) & 0xff;
        out[2 * i] = digits[b >> 4];
        out[2 * i + 1] = digits[b & 15];
    }
    out[64] = 0;
}

static void sha256_file(const char *path, char out[65]) {
    sha256_state s;
    unsigned char buf[65536];
    size_t n;
    FILE *f = fopen(path, "rb");
    if (!f) fail("cannot read %s", path);
    sha256_init(&s);
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) sha256_update(&s, buf, n);
    fclose(f);
    sha256_hex(&s, out);
}

/* The stamp of the files a result was made from, which ./build.sh and the
 * build driver compute too: the SHA-256 of the lines
 * "<SHA-256 of the file>  <path>\n" (sha256sum's format;
 * tools/build/support.sn). */
static void stamp_of(const char *const *inputs, int count, char hex[65]) {
    sha256_state s;
    char *line;
    int i;
    sha256_init(&s);
    for (i = 0; i < count; i++) {
        sha256_file(inputs[i], hex);
        line = fmt("%s  %s\n", hex, inputs[i]);
        sha256_update(&s, (const unsigned char *)line, strlen(line));
        free(line);
    }
    sha256_hex(&s, hex);
}

static void write_stamp(const char *path, const char *hex) {
    FILE *f = fopen(path, "wb");
    if (!f) fail("cannot write %s", path);
    fputs(hex, f);
    if (fclose(f) != 0) fail("cannot write %s", path);
}

static int stamp_matches(const char *path, const char *hex) {
    char have[65] = {0};
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) return 0;
    n = fread(have, 1, strlen(hex), f);
    fclose(f);
    return n == strlen(hex) && strcmp(have, hex) == 0;
}

/* ---- host ----------------------------------------------------------------------- */

/* SultanC target triple of this host (see `sultanc targets`). */
static const char *host_target(void) {
#if defined(_WIN32)
#if defined(_M_ARM64) || defined(__aarch64__)
    return "aarch64-windows-msvc";
#else
    return "x86_64-windows-msvc";
#endif
#elif defined(__APPLE__)
#if defined(__aarch64__) || defined(__arm64__)
    return "arm64-darwin";
#else
    return "x86_64-darwin";
#endif
#elif defined(__FreeBSD__)
#if defined(__aarch64__)
    return "aarch64-freebsd";
#elif defined(__riscv) && __riscv_xlen == 64
    return "riscv64-freebsd";
#else
    return "x86_64-freebsd";
#endif
#elif defined(__ANDROID__)
#if defined(__aarch64__)
    return "aarch64-android";
#elif defined(__x86_64__)
    return "x86_64-android";
#else
    return "armv7-android";
#endif
#elif defined(__linux__)
#if defined(__x86_64__)
    return "x86_64-linux";
#elif defined(__aarch64__)
    return "aarch64-linux-gnu";
#elif defined(__i386__)
    return "i686-linux-gnu";
#elif defined(__arm__)
    return "armv7-linux-gnueabihf";
#elif defined(__riscv) && __riscv_xlen == 64
    return "riscv64-linux-gnu";
#elif defined(__s390x__)
    return "s390x-linux-gnu";
#elif defined(__powerpc64__) && defined(__LITTLE_ENDIAN__)
    return "powerpc64le-linux-gnu";
#elif defined(__loongarch64)
    return "loongarch64-linux-gnu";
#elif defined(__mips64)
    return "mips64el-linux-gnuabi64";
#else
    return NULL;
#endif
#else
    return NULL;
#endif
}

/* Targets SultanC's Native backend can produce a compiler for (the native
 * hosts, docs/en/internals/bootstrap.md, "Hosts"). */
static const char *const native_targets[] = {"x86_64-linux",  "aarch64-linux-gnu",   "arm64-darwin",
                                             "x86_64-darwin", "x86_64-windows-msvc", "aarch64-windows-msvc"};
#define NATIVE_TARGETS \
    "x86_64-linux, aarch64-linux-gnu, arm64-darwin, x86_64-darwin, x86_64-windows-msvc, aarch64-windows-msvc"
static int native_capable(const char *t) {
    size_t i;
    for (i = 0; i < sizeof(native_targets) / sizeof(native_targets[0]); i++)
        if (strcmp(t, native_targets[i]) == 0) return 1;
    return 0;
}

static void build_compiler(const char *compiler, const char *output, const char *for_target) {
    run(fmt("%s compiler/sultanc/src/main.sn -O2 --backend=native --target=%s %s %s -o %s", quote(compiler), for_target, PACKAGES,
            NATIVE_ONLY, quote(output)));
    set_executable(output);
}

/* ---- the packages --------------------------------------------------------------- */

typedef struct {
    char *name, *arabic, *root, *entry, *git, *commit, *needs;
    int used;
} package;

#define MAX_PACKAGES 256

/* What a line `KEY = "..."` of a manifest or a lock file has between its first
 * and last quotes, or NULL for another line. */
static char *quoted_value(const char *line, const char *key) {
    size_t n = strlen(key);
    const char *first, *last;
    if (strncmp(line, key, n) != 0 || strncmp(line + n, " = ", 3) != 0) return NULL;
    first = strchr(line, '"');
    last = strrchr(line, '"');
    if (!first || first == last) return NULL;
    return fmt("%.*s", (int)(last - first - 1), first + 1);
}

/* Whether `names`, names with `", "` between them, has `name`. */
static int has_name(const char *names, const char *name) {
    size_t n = strlen(name);
    const char *p;
    for (p = names; (p = strstr(p, name)) != NULL; p += n)
        if ((p == names || p[-1] == '"') && (!p[n] || p[n] == '"')) return 1;
    return 0;
}

/* The packages of a lock file, in its order. */
static int read_lock(const char *lock, package all[MAX_PACKAGES]) {
    int count = 0, i;
    char line[4096], *value;
    FILE *f = fopen(lock, "rb");
    if (!f) fail("cannot read %s", lock);
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "[[package]]", 11) == 0) {
            if (count == MAX_PACKAGES) fail("%s has too many packages", lock);
            memset(&all[count], 0, sizeof(all[0]));
            all[count++].needs = "";
        } else if (count > 0) {
            package *p = &all[count - 1];
            if ((value = quoted_value(line, "name")) != NULL) p->name = value;
            else if ((value = quoted_value(line, "path")) != NULL) p->root = value;
            else if ((value = quoted_value(line, "git")) != NULL) p->git = value;
            else if ((value = quoted_value(line, "commit")) != NULL) p->commit = value;
            else if ((value = quoted_value(line, "dependencies")) != NULL) p->needs = value;
        }
    }
    fclose(f);
    if (count == 0) fail("%s has no packages", lock);
    for (i = 0; i < count; i++) {
        if (!all[i].name) fail("%s has a package without a name", lock);
        if (all[i].git && !all[i].commit) fail("%s has no commit for %s", lock, all[i].name);
    }
    return count;
}

/* The store of the packages' repositories, a bare one for each address: the one
 * of Supax ($SUPAX_HOME/git/db or ~/.supax/git/db), or one in build/packages/
 * when there is no home directory to write in. */
static const char *package_store(void) {
    static const char *store = NULL;
    const char *home;
#if defined(_WIN32)
    const char *user = getenv("USERPROFILE");
#else
    const char *user = getenv("HOME");
#endif
    if (store) return store;
    if ((home = getenv("SUPAX_HOME")) != NULL && *home) store = fmt("%s/git/db", home);
    else if (user && *user) store = fmt("%s/.supax/git/db", user);
    if (!store || !try_make_dir(store)) {
        store = PACKAGES_DIR "/db";
        make_dir(store);
    }
    return store;
}

/* The repository of an address in the store. Its name is Supax's: the first 16
 * digits of the SHA-256 of the address, with its scheme and host in lowercase
 * and without a last "/" or ".git". */
static char *stored_repository(const char *address) {
    char *name = fmt("%s", address), *p, *host = strstr(name, "://"), hex[65];
    sha256_state s;
    size_t n;
    if (host)
        for (p = name; *p && !(p >= host + 3 && *p == '/'); p++)
            if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
    for (;;) {
        n = strlen(name);
        if (n > 1 && name[n - 1] == '/') name[n - 1] = 0;
        else if (n > 4 && strcmp(name + n - 4, ".git") == 0) name[n - 4] = 0;
        else break;
    }
    sha256_init(&s);
    sha256_update(&s, (const unsigned char *)name, strlen(name));
    sha256_hex(&s, hex);
    free(name);
    return fmt("%s/%.16s", package_store(), hex);
}

/* Holds a repository of the store against another build or Supax, which take the
 * same lock; the lock ends with the handle. A store that cannot be written to
 * is read without one. */
#if defined(_WIN32)
typedef HANDLE store_lock;
static store_lock lock_repository(const char *repository) {
    OVERLAPPED at;
    HANDLE file = CreateFileA(fmt("%s.lock", repository), GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return file;
    memset(&at, 0, sizeof(at));
    if (!LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, MAXDWORD, MAXDWORD, &at)) {
        say("waiting for another process that uses %s", repository);
        memset(&at, 0, sizeof(at));
        LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK, 0, MAXDWORD, MAXDWORD, &at);
    }
    return file;
}
static void unlock_repository(store_lock lock) {
    if (lock != INVALID_HANDLE_VALUE) CloseHandle(lock);
}
#else
typedef int store_lock;
static store_lock lock_repository(const char *repository) {
    int file = open(fmt("%s.lock", repository), O_RDWR | O_CREAT | O_CLOEXEC, 0666);
    if (file >= 0 && flock(file, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK) {
        say("waiting for another process that uses %s", repository);
        while (flock(file, LOCK_EX) != 0 && errno == EINTR) {}
    }
    return file;
}
static void unlock_repository(store_lock lock) {
    if (lock >= 0) close(lock);
}
#endif

/* The sources of a package from outside, at its commit, whose hash git checks
 * them against. A complete copy has the commit in .git/sultanc-ok, written last,
 * and is used as it is; another is made again from the repository of the store,
 * which gets the commit from the network only when it does not have it. */
static void fetch_source(const package *p, const char *directory) {
    const char *ok = fmt("%s/.git/sultanc-ok", directory);
    char *repository, *git;
    store_lock lock;
    FILE *used;
    if (stamp_matches(ok, p->commit)) return;
    repository = stored_repository(p->git);
    git = fmt("git --git-dir=%s", quote(repository));
    lock = lock_repository(repository);
    if (!file_exists(fmt("%s/HEAD", repository))) run(fmt("git init -q --bare %s", quote(repository)));
    if (status_of(fmt("%s cat-file -e %s", git, quote(fmt("%s^{commit}", p->commit)))) != 0) {
        say("fetching %s (%s)", p->name, p->git);
        run(fmt("%s fetch -q --no-tags %s +%s:refs/commit/%s", git, quote(p->git), p->commit, p->commit));
    }
    /* Supax removes the repositories that this file shows are not used. */
    if ((used = fopen(fmt("%s.used", repository), "wb")) != NULL) fclose(used);
    if (file_exists(directory)) remove_dir(directory);
    /* No --local: with it git stops where it cannot link, as between two disks;
       without it, it copies there (git 2.51.0, builtin/clone.c:313-337). */
    run(fmt("git clone -q --no-checkout %s %s", quote(repository), quote(directory)));
    run(fmt("git -C %s -c core.autocrlf=false checkout -q -f --detach %s", quote(directory), p->commit));
    write_stamp(ok, p->commit);
    unlock_repository(lock);
}

/* What the manifest of a package says of its Arabic name and its sources:
 * `path` of [lib] is their directory, or the file its name opens. */
static void read_manifest(package *p, const char *directory) {
    const char *manifest = fmt("%s/Supax.toml", directory);
    char line[4096], *value;
    FILE *f = fopen(manifest, "rb");
    if (!f) fail("cannot read %s", manifest);
    while (fgets(line, sizeof(line), f)) {
        if ((value = quoted_value(line, "ar")) != NULL) p->arabic = value;
        else if ((value = quoted_value(line, "path")) != NULL) {
            size_t n = strlen(value);
            char *slash = strrchr(value, '/');
            if (n > 3 && strcmp(value + n - 3, ".sn") == 0 && slash) {
                value[n - 3] = 0;
                *slash = 0;
                p->entry = slash + 1;
            }
            if (strcmp(value, ".") != 0) p->root = fmt("%s/%s", p->root, value);
        }
    }
    fclose(f);
}

/* Writes the graph of the packages that `root` reaches. */
static void write_graph(const char *path, const char *comment, package *all, int count, const char *root) {
    int i, j, changed = 1, found = 0;
    FILE *graph = fopen(path, "wb");
    if (!graph) fail("cannot write %s", path);
    for (i = 0; i < count; i++) found |= all[i].used = strcmp(all[i].name, root) == 0;
    if (!found) fail("%s: no package %s", path, root);
    while (changed) {
        changed = 0;
        for (i = 0; i < count; i++)
            for (j = 0; j < count; j++)
                if (all[i].used && !all[j].used && has_name(all[i].needs, all[j].name)) all[j].used = changed = 1;
    }
    fprintf(graph, "# %s (bootstrap-wasm/bootstrap.c).\nversion = 1\nroot = \"%s\"\n", comment, root);
    for (i = 0; i < count; i++) {
        if (!all[i].used) continue;
        fprintf(graph, "\n[[package]]\nid = \"%s\"\nsource_root = \"%s\"\nname = \"%s\"\n", all[i].name, all[i].root,
                all[i].name);
        if (all[i].arabic) fprintf(graph, "spellings = { ar = \"%s\" }\n", all[i].arabic);
        else fprintf(graph, "spellings = {}\n");
        if (all[i].entry) fprintf(graph, "entry = \"%s\"\n", all[i].entry);
        for (j = 0; j < count; j++)
            if (has_name(all[i].needs, all[j].name))
                fprintf(graph, "\n[[edge]]\nfrom = \"%s\"\nto = \"%s\"\nname = \"%s\"\n", all[i].name, all[j].name,
                        all[j].name);
    }
    if (fclose(graph) != 0) fail("cannot write %s", path);
}

/* The packages of the library, which the compiler finds in its graph. A
 * package from outside has `alloc` and `core`, which its manifest does not
 * name. */
static void library_packages(void) {
    static package all[MAX_PACKAGES];
    int count = read_lock("library/Supax.lock", all), i;
    for (i = 0; i < count; i++) {
        package *p = &all[i];
        const char *directory = fmt("library/%s", p->root ? p->root : p->name);
        if (p->git) {
            directory = fmt(PACKAGES_DIR "/library/%s", p->name);
            fetch_source(p, directory);
            p->root = fmt("../%s", directory);
            p->needs = *p->needs ? fmt("%s\", \"alloc\", \"core", p->needs) : "alloc\", \"core";
        } else if (!p->root) p->root = p->name;
        read_manifest(p, directory);
    }
    write_graph(LIBRARY_GRAPH, "The packages of the library", all, count, "sysroot");
}

/* The packages of the workspace: those of compiler/, and the programs. Each
 * program has a graph of its own. The place of a package from outside has its
 * commit, so the stamp of a compiler covers what it was built from. */
static void workspace_packages(void) {
    static const char *const programs[4][3] = {{"tests", "tests", PACKAGES_DIR "/tests-graph.toml"},
                                               {"sultanc_build", "tools/build", PACKAGES_DIR "/build-graph.toml"},
                                               {"format_corpus", "tools/tests", PACKAGES_DIR "/format-graph.toml"},
                                               {"sultanc", "compiler/sultanc", PACKAGES_GRAPH}};
    static package all[MAX_PACKAGES];
    int count = read_lock("Supax.lock", all), i, j;
    for (i = 0; i < count; i++) {
        package *p = &all[i];
        const char *directory = fmt("compiler/%s", p->name);
        if (p->git) {
            p->root = fmt("sources/%s/%s", p->name, p->commit);
            directory = fmt(PACKAGES_DIR "/%s", p->root);
            fetch_source(p, directory);
        } else {
            for (j = 0; j < 4; j++)
                if (strcmp(programs[j][0], p->name) == 0) directory = programs[j][1];
            p->root = fmt("../../%s", directory);
        }
        read_manifest(p, directory);
    }
    for (i = 0; i < 4; i++) write_graph(programs[i][2], "The packages of a program", all, count, programs[i][0]);
}

/* Gets the packages the two lock files pin and writes their graphs, unless
 * the ones there are of the same files. */
static void fetch_packages(void) {
    static const char *const inputs[5] = {"Supax.toml", "Supax.lock", "library/Supax.toml", "library/Supax.lock", SELF};
    const char *stamp = PACKAGES_DIR "/packages.stamp", *log = command_log;
    char hex[65];
    stamp_of(inputs, 5, hex);
    if (file_exists(PACKAGES_GRAPH) && file_exists(LIBRARY_GRAPH) && stamp_matches(stamp, hex)) return;
    make_dir(PACKAGES_DIR);
    command_log = PACKAGES_DIR "/command.log";
    remove(stamp);
    workspace_packages();
    library_packages();
    write_stamp(stamp, hex);
    command_log = log;
}

/* ---- main ----------------------------------------------------------------------- */

int main(int argc, char **argv) {
    int verify = 0, check_seed = 0, update_seed = 0, stage1_only = 0, packages_only = 0, no_native = 0, i, runnable, count;
    const char *target = NULL, *host, *output = NULL;
    char *w2c, *gen, *stage1, *stage2, **cmds, **logs, *objs, *srcs;
    size_t objs_len = 0;
    static const char *const seed_inputs[2] = {SEED, SELF};
    char seed_hex[65];

    if (getenv("CC") && *getenv("CC")) cc = getenv("CC");
    if (getenv("CFLAGS") && *getenv("CFLAGS")) cflags = getenv("CFLAGS");
    for (i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--cc=", 5) == 0) cc = argv[i] + 5;
        else if (strncmp(argv[i], "--cflags=", 9) == 0) cflags = argv[i] + 9;
        else if (strncmp(argv[i], "--jobs=", 7) == 0) jobs = atoi(argv[i] + 7);
        else if (strncmp(argv[i], "--out=", 6) == 0) out_dir = argv[i] + 6;
        else if (strncmp(argv[i], "--output=", 9) == 0) output = argv[i] + 9;
        else if (strncmp(argv[i], "--target=", 9) == 0) target = argv[i] + 9;
        else if (strcmp(argv[i], "--stage1-only") == 0) stage1_only = 1;
        else if (strcmp(argv[i], "--packages-only") == 0) packages_only = 1;
        else if (strcmp(argv[i], "--msvc") == 0) msvc = 1;
        else if (strcmp(argv[i], "--verbose") == 0) verbose = 1;
        else if (strcmp(argv[i], "--verify") == 0) verify = 1;
        else if (strcmp(argv[i], "--check-seed") == 0) check_seed = 1;
        else if (strcmp(argv[i], "--update-seed") == 0) update_seed = 1;
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            puts("usage: build-bootstrap [--cc=CC] [--cflags=FLAGS] [--msvc] [--jobs=N] [--output=PATH] [--out=DIR]\n"
                 "                       [--target=TRIPLE] [--verbose] [--packages-only] [--stage1-only]\n"
                 "                       [--verify] [--check-seed] [--update-seed]\n"
                 "Builds the compiler from the committed seed with a C compiler -> build/sultanc" EXE "\n"
                 "(the options are described at the top of bootstrap-wasm/bootstrap.c).");
            return 0;
        } else fail("unknown option %s (try --help)", argv[i]);
    }
    if (jobs < 1) jobs = 1;
    if (output && !*output) fail("--output needs a path");
    if (msvc_name(cc)) msvc = 1;
    if (!cflags) cflags = msvc ? "/nologo /O2" : "-std=c99 -O2";
    if (!file_exists("compiler/sultanc/src/main.sn") || !file_exists(SEED))
        fail("run from the repository root (compiler/sultanc/src/main.sn and %s must exist)", SEED);
    if (packages_only) {
        fetch_packages();
        return 0;
    }
    host = host_target();
    if (!target) target = host;
    if (!stage1_only && (!target || !native_capable(target))) {
        if (verify || check_seed || update_seed)
            fail("--verify, --check-seed and --update-seed need a native backend for %s (" NATIVE_TARGETS ")",
                 target ? target : "this host");
        stage1_only = 1;
        no_native = 1;
    }
    runnable = target && host && strcmp(target, host) == 0;
    if ((verify || check_seed || update_seed) && !runnable)
        fail("--verify, --check-seed and --update-seed run the compiler they build: they need this host's target "
             "(target %s, host %s)",
             target, host ? host : "unknown");

    make_dir(out_dir);
    gen = fmt("%s/gen", out_dir);
    make_dir(gen);
    command_log = fmt("%s/command.log", out_dir);
    if (!stage1_only) fetch_packages();
    /* Until the seed compiler is built again, the stamp describes none. */
    remove(fmt("%s/seed.stamp", out_dir));

    /* 1. Build the translator and translate the seed. */
    say("translating the seed to C (%s)", SEED);
    w2c = fmt("%s/sultanc-wasm2c" EXE, out_dir);
    srcs = fmt("%s", "");
    for (i = 0; i < (int)(sizeof(wasm2c_sources) / sizeof(wasm2c_sources[0])); i++)
        srcs = fmt("%s bootstrap-wasm/wasm2c/%s", srcs, wasm2c_sources[i]);
    if (msvc)
        run(fmt("%s %s /D_CRT_SECURE_NO_WARNINGS /Fe%s%s", cc, cflags, quote(w2c), srcs));
    else
        run(fmt("%s %s -o %s%s", cc, cflags, quote(w2c), srcs));
    run(fmt("%s --units=%d %s %s", quote(w2c), UNITS, SEED, quote(fmt("%s/sultanc", gen))));

    /* 2. Compile the translated C, the runtime and the WASI host; link Stage1. */
    count = UNITS + 3;
    say("compiling C (%d files)", count);
    cmds = (char **)calloc((size_t)count, sizeof(*cmds));
    logs = (char **)calloc((size_t)count, sizeof(*logs));
    objs = (char *)calloc(1, 1);
    if (!cmds || !logs || !objs) fail("out of memory");
    for (i = 0; i < count; i++) {
        char *src, *obj, *q;
        size_t n;
        if (i < UNITS) {
            src = fmt("%s/sultanc-%d.c", gen, i + 1);
            obj = fmt("%s/sultanc-%d.%s", gen, i + 1, msvc ? "obj" : "o");
        } else if (i == UNITS) {
            src = fmt("%s/sultanc-module.c", gen);
            obj = fmt("%s/sultanc-module.%s", gen, msvc ? "obj" : "o");
        } else if (i == UNITS + 1) {
            src = fmt("bootstrap-wasm/runtime/w2c.c");
            obj = fmt("%s/w2c.%s", out_dir, msvc ? "obj" : "o");
        } else {
            src = fmt("bootstrap-wasm/runtime/wasi.c");
            obj = fmt("%s/wasi.%s", out_dir, msvc ? "obj" : "o");
        }
        if (msvc)
            /* The generated units are large and machine-written: no warnings, big objects. */
            cmds[i] = fmt("%s %s%s /D_CRT_SECURE_NO_WARNINGS /Ibootstrap-wasm/runtime /I%s /c %s /Fo%s", cc, cflags,
                          i <= UNITS ? " /w /bigobj" : "", quote(gen), quote(src), quote(obj));
        else
            cmds[i] = fmt("%s %s -Ibootstrap-wasm/runtime -I%s -c %s -o %s", cc, cflags, quote(gen), quote(src),
                          quote(obj));
        logs[i] = fmt("%s.log", obj);
        q = quote(obj);
        n = strlen(q);
        objs = (char *)realloc(objs, objs_len + n + 2);
        if (!objs) fail("out of memory");
        objs[objs_len++] = ' ';
        memcpy(objs + objs_len, q, n + 1);
        objs_len += n;
    }
    run_parallel(cmds, logs, count);
    stage1 = fmt("%s/sultanc-stage1" EXE, out_dir);
    if (msvc)
        run(fmt("%s /nologo /Fe%s%s", cc, quote(stage1), objs));
    else
        run(fmt("%s -o %s%s", cc, quote(stage1), objs));
    stamp_of(seed_inputs, 2, seed_hex);
    write_stamp(fmt("%s/seed.stamp", out_dir), seed_hex);

    if (stage1_only) {
        /* --stage1-only alone leaves build/sultanc as it is (./build.sh runs it
         * so), and so does a --target of another system without a native
         * backend; on a host without one, the seed compiler is the compiler. */
        int for_host = runnable || !target;
        if (!output && !(no_native && for_host)) {
            if (no_native)
                say("no native backend for %s: a compiler for it is generated by an LLVM-enabled compiler "
                    "(docs/en/internals/bootstrap.md, \"Hosts\")",
                    target);
            say("seed compiler: %s", stage1);
            return 0;
        }
        if (!output) output = COMPILER;
        install(stage1, output);
        if (no_native && strcmp(output, COMPILER) == 0) {
            /* ./build.sh refreshes a build/sultanc marked so from the seed. */
            FILE *f = fopen(COMPILER_STAMP, "wb");
            if (!f || fputs("seed compiler\n", f) < 0 || fclose(f) != 0) fail("cannot write %s", COMPILER_STAMP);
        }
        if (no_native)
            say("no native backend for %s; %s is the seed compiler (targets " NATIVE_TARGETS ", wasm32-wasi)",
                for_host ? "this host" : target, output);
        say("compiler: %s", output);
        return 0;
    }

    /* 3. Stage1 (the seed compiler) builds the native compiler. */
    say("building the compiler from compiler/ with the seed compiler");
    stage2 = fmt("%s/sultanc-stage2%s", out_dir, runnable ? EXE : "");
    build_compiler(stage1, stage2, target);

    if (verify) {
        char *stage3 = fmt("%s/sultanc-stage3" EXE, out_dir);
        say("verifying: building the compiler again with itself until two builds are identical");
        build_compiler(stage2, stage3, target);
        if (same_file_contents(stage2, stage3)) {
            say("fixpoint: Stage2 == Stage3");
        } else {
            char *stage4 = fmt("%s/sultanc-stage4" EXE, out_dir);
            say("the seed generates other code than the sources; building the compiler once more with itself");
            build_compiler(stage3, stage4, target);
            if (!same_file_contents(stage3, stage4)) fail("fixpoint failed: %s and %s differ", stage3, stage4);
            say("fixpoint: Stage3 == Stage4");
        }
        stage2 = stage3;
    }
    if (!output) output = runnable ? COMPILER : fmt("build/cross/%s/sultanc", target);
    install(stage2, output);
    say("compiler: %s", output);

    if (check_seed || update_seed) {
        char *seed = fmt("%s/sultanc.wasm", out_dir), *committed = fmt("%s/sultanc.committed.wasm", out_dir);
        int same;
        say("rebuilding the seed from compiler/");
        run(fmt("%s compiler/sultanc/src/main.sn -O2 --backend=native --target=wasm32-wasi %s %s -o %s", quote(stage2), PACKAGES,
                NATIVE_ONLY, quote(seed)));
        /* The committed seed, decompressed by the in-tree decoder. */
        run(fmt("%s --decompress %s %s", quote(w2c), SEED, quote(committed)));
        same = same_file_contents(seed, committed);
        if (same) {
            say("seed check: the committed seed is reproduced exactly");
        } else if (check_seed && !update_seed) {
            printf("build: seed check: the current sources give a different seed\n"
                   "  committed %s (decompressed to %s)\n  rebuilt   %s\n"
                   "  To replace the committed seed: build-bootstrap --update-seed\n",
                   SEED, committed, seed);
            return 3;
        }
        if (update_seed && !same) {
            char *zst = fmt("%s/sultanc.wasm.zst", out_dir), *back = fmt("%s/sultanc.wasm.decoded", out_dir);
            run(fmt("zstd -q -f -19 %s -o %s", quote(seed), quote(zst)));
            /* The in-tree decoder must reproduce the module exactly. */
            run(fmt("%s --decompress %s %s", quote(w2c), quote(zst), quote(back)));
            if (!same_file_contents(back, seed)) fail("the compressed seed does not decode back to the module");
            replace_file(zst, SEED);
            printf("build: seed updated: %s\n"
                   "  Review the change, then run build-bootstrap --verify --check-seed from a clean output directory.\n",
                   SEED);
        }
    }
    return 0;
}
