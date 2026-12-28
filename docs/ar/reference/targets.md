<div dir="rtl">

**العربية** | [English](../../en/reference/targets.md)

# الأهداف

يسرد `sultanc targets` أهداف الترجمة المسجلة، وعددها 40. وتسجل هذه الصفحة لكل هدف منها الخلفيةَ التي تولّد شيفرته،
ودعمَ المكتبة القياسية المتوفر له، وطريقةَ ربط ملفه التنفيذي، وطريقةَ التحقق منه. وتصف أيضًا مواضع الشيفرة الخاصة
بالأهداف في المستودع، للمساهمين الذين يضيفون هدفًا أو ينقلون اللغة إلى هدف جديد.

## الخلفيات

للسلطان خلفيتان لتوليد الشيفرة، تُختاران بـ`--backend=native` أو `--backend=llvm`.

الخلفية الأصلية هي مولّد الشيفرة الخاص بالسلطان، ولا تحتاج، مع برامج الربط المدمجة، إلى أي سلسلة أدوات خارجية.
وهي متاحة لأربعة أهداف: `x86_64-linux` و`arm64-darwin` و`wasm32-wasi` و`wasm32-browser`. وطلبها لأي هدف آخر
يُبلَّغ عنه بـ`SULTANC-BACKEND-UNAVAILABLE`.

خلفية LLVM متاحة لكل الأهداف، وتتطلب مترجمًا بُني مع LLVM (`./build.sh --enable-llvm`). وهي تنتج ملفات الكائنات لكل
الأهداف. أما الأهداف التي ليست لها صيغة لملفات الكائنات (NVPTX، XCore) فتُترجم بـ`--emit=asm`، الذي يعمل مع كل الأهداف.

**مسابر المكدس.** ينتهي كل مكدس على أهداف أنظمة التشغيل بصفحة حراسة، فيُحدث الوصول إلى ما بعد نهايته عطلًا بدل أن
يبلغ ذاكرة أخرى. والدالة التي يبلغ إطارها صفحة أو أكثر تسبر مكدسها في مقدمتها، صفحة صفحة، قبل أن تحجز الإطار: فيقع
أول وصول بعد نهاية المكدس في صفحة الحراسة، أيًّا كان حجم الإطار، ولا يتجاوزها أبدًا. ويحتاج Windows إلى ذلك ليثبّت
مكدسه صفحة بعد صفحة؛ ويحتاج إليه Linux وAndroid وFreeBSD وmacOS كي لا يتخطى إطار كبير صفحة الحراسة (ثم تبلّغ المكتبة
القياسية عن العطل بأنه فيض في المكدس، انظر [فحوص وقت التشغيل](errors.md#فحوص-وقت-التشغيل)). تُنزل الخلفية الأصلية لـx86-64
السجل RSP بمقدار 4096 بايتًا في كل خطوة وتقرأ القمة الجديدة، ثم تعيد RSP قبل أن تحجز المقدمة الإطار
(`ألحق_مسبار_مكدس_سيستم_في_إكس`؛ ويبقي Windows حلقته على طريقة `__chkstk`، `ألحق_مسبار_مكدس_ويندوز_إكس`). وتحرّك
الخلفية الأصلية لـAArch64 السجل SP بما لا يزيد على 4080 بايتًا في كل خطوة وتخزّن في كل قمة جديدة
(`ألحق_طرح_مكدس_بمسبار_ذراع`). وتَسِم خلفية LLVM كل دالة تعرّفها لهدف نظام تشغيل غير Windows، الذي يستدعي مولّد
شيفرته `__chkstk` أصلًا، بـ`"probe-stack"="inline-asm"` و`"stack-probe-size"="4096"`
(`compiler/sultanc_codegen_llvm/src/back/optimization.sn`)؛ والمعمارية التي ليس لمولد شيفرتها في LLVM مسبار مضمن تبقى
إطاراتها بلا سبر. ولا صفحات حراسة ولا مسابر لأهداف WebAssembly والأهداف المستقلة. والإطار الأصغر من صفحة لا يحتاج
إلى سبر، إذ لا يستطيع تخطي حراسة بحجم صفحة أو أكثر. ويتحقق المشغّل من المسبار في كائن
`tests/{en,ar}/object/source/large_frame.sn` (`tests/runner/suites/objects.sn`).

يحمل عمود `الدعم` في مخرجات `sultanc targets` إحدى ثلاث قيم: `مضيف ذاتي` (`arm64-darwin` و`x86_64-linux`)،
و`ترجمة متقاطعة` (كل الأهداف الأخرى)، و`تجريبي` (ولا هدف بهذه القيمة اليوم).

## مصفوفة الأهداف

### أهداف أنظمة التشغيل

لهذه الأهداف المكتبة القياسية كاملة، بما فيها الملفات والعمليات والمقابس والخيوط (إلا حيث يُذكر غير ذلك). وكلها
تستعمل استدعاءات النواة الخام أو واجهة النظام في المنصة، ولا تربط أي libc؛ وتسرد صفحة
[اعتماديات المنصات](platform-dependencies.md) كل ما يُستورد.

| الهدف | المعمارية | الخلفية | الملف التنفيذي | التشغيل المتحقق منه |
|---|---|---|---|---|
| `x86_64-linux` | x86_64 | الأصلية، LLVM | رابط ELF مدمج | أصلي |
| `aarch64-linux-gnu` | aarch64 | LLVM | رابط ELF مدمج | qemu |
| `riscv64-linux-gnu` | riscv64 | LLVM | رابط ELF مدمج | qemu: 12 مثالا مطابقا لـx86_64 |
| `loongarch64-linux-gnu` | loongarch64 | LLVM | رابط ELF مدمج | qemu: الأمثلة الاثنا عشر نفسها |
| `powerpc64le-linux-gnu` | powerpc64le | LLVM | رابط ELF مدمج | qemu: الأمثلة الاثنا عشر نفسها |
| `s390x-linux-gnu` | s390x | LLVM | رابط ELF مدمج | qemu: الأمثلة الاثنا عشر نفسها |
| `mips64el-linux-gnuabi64` | mips64el (n64) | LLVM | رابط ELF مدمج | qemu: الأمثلة الاثنا عشر نفسها |
| `sparcv9-linux-gnu` | sparcv9 | LLVM | رابط ELF مدمج | qemu: الأمثلة الاثنا عشر نفسها |
| `i686-linux-gnu` | x86 | LLVM | رابط ELF مدمج | qemu-i386: كل مثال مطابق لـx86_64 |
| `armv7-linux-gnueabihf` | arm | LLVM | رابط ELF مدمج | qemu-arm: كل مثال مطابق لـx86_64 |
| `x86_64-android` | x86_64 | LLVM | رابط ELF مدمج | qemu-user |
| `aarch64-android` | aarch64 | LLVM | رابط ELF مدمج | qemu-user |
| `armv7-android` | arm | LLVM | رابط ELF مدمج | qemu-arm |
| `arm64-darwin` | aarch64 | الأصلية، LLVM | رابط Mach-O مدمج | أصليًا على arm64 (الخلفية الأصلية) |
| `x86_64-darwin` | x86_64 | LLVM | رابط Mach-O مدمج | بُني |
| `x86_64-windows-msvc` | x86_64 | LLVM | رابط COFF مدمج | Wine |
| `aarch64-windows-msvc` | aarch64 | LLVM | رابط COFF مدمج | بُني |
| `x86_64-windows-gnu` | x86_64 | الأصلية، LLVM | رابط COFF مدمج | Wine |
| `aarch64-windows-gnu` | aarch64 | الأصلية، LLVM | رابط COFF مدمج | بُني |
| `x86_64-freebsd` | x86_64 | LLVM | رابط ELF مدمج | آلة افتراضية بنظام FreeBSD 14.2 amd64 |
| `aarch64-freebsd` | aarch64 | LLVM | رابط ELF مدمج | آلة افتراضية بنظام FreeBSD 14.5 تحت qemu |
| `riscv64-freebsd` | riscv64 | LLVM | رابط ELF مدمج | آلة افتراضية بنظام FreeBSD 14.5 تحت qemu |

ويحتاج البرنامج المربوط بمكتبة سي إلى محمل النظام الديناميكي. ويصنع رابط ELF المدمج هذه الصور لـx86_64 وaarch64؛ وعلى
المعماريات الأخرى يربطها `ld.lld`، وعلى `sparcv9-linux-gnu` رابط النظام نفسه `sparc64-linux-gnu-ld`. ويسمي
`$SULTANC_LINKER` رابطا آخر.

تستعمل أهداف Linux وAndroid الواجهةَ الثنائية لنواة Linux مباشرةً. وتستعمل الأهداف ذات 32 بت (`i686-linux-gnu`،
`armv7-linux-gnueabihf`، `armv7-android`) استدعاءات النظام الخاصة بـtime64 وبالملفات الكبيرة. وعلى هذه الأهداف،
وعلى كل هدف آخر يفتقر إلى تعليمة قسمة أو إلى قسمة عريضة، تُوسِّع الخلفية القسمةَ في التمثيل الوسيط (IR) فلا يُربط
compiler-rt (انظر [ما الذي يقع أين](#ما-الذي-يقع-أين)).

وهدفا `-windows-gnu` هما ويندوز بترويسات MinGW-w64 وبيئة تشغيل سي الخاصة به، وهي في الحزمة `c_windows`، فتُستورد سي وتُربط
لهما على أي مضيف بلا تثبيت شيء. والبرنامج الذي لا سي فيه واحد في بيئتي ويندوز. أما مع سي فنوع `long double` على
`x86_64-windows-gnu` هو ذو 80 بتا، والبدء وأجزاء بيئة التشغيل التي يحملها البرنامج نفسه تترجم فيه من مصادرها، ويأتي الباقي
من مكتبات ويندوز (`api-ms-win-crt-*.dll`، بيئة تشغيل سي العامة). ويجد `-l NAME` مكتبة DLL النظام في ملفات التعريف التي في الحزمة،
وإلا فملف `libNAME.a` أو `NAME.lib` كما في الأنظمة الأخرى.

أهداف أندرويد لمستوى الواجهة 29. ويحتاج البرنامج الذي فيه سي إلى ترويسات حزمة أندرويد ومكتباتها وكائنات بدئها (مجلد
`sysroot` في NDK، ويسمى بـ`$SULTANC_C_SYSROOT`)، ويكون عندئذ مستقلا عن الموضع كما يطلب محمل النظام؛ ولا يحتاج البرنامج
الذي بلا سي إلى حزمة.

تستعمل أهداف FreeBSD استدعاءات النظام الخام بلا libc. وتتطلب FreeBSD 13 أو أحدث (من أجل `close_range`)، وتُبنى
على ترويسات الإصدار 14.2. والملف التنفيذي ساكن (static)، ويحمل `ELFOSABI_FREEBSD` وملاحظة الواجهة الثنائية
`.note.tag`.

### WebAssembly

| الهدف | الخلفية | الملف التنفيذي | ملاحظات |
|---|---|---|---|
| `wasm32-wasi` | الأصلية، LLVM | رابط wasm مدمج | المكتبة القياسية كاملة فوق WASI preview 1؛ والمقابس مقصورة على المفتوحة مسبقًا؛ ولا عمليات ولا خيوط ولا أقفال ملفات. وتربط شيفرة سي بمكتبة سي الخاصة بـWASI مترجمة من مصادرها في السلطان. يعمل تحت مشغّل متوافق مع wasmtime. |
| `wasm32-browser` | الأصلية، LLVM | رابط wasm مدمج | مستقل عن نظام التشغيل (freestanding): نواة اللغة فقط. توسع الكومة الذاكرة الخطية للوحدة، ولا تستورد الوحدة شيئا، وفشل فحص وقت التشغيل يوقفها قسريا (trap). |
| `wasm64-unknown-unknown` | LLVM | ملفات كائنات | مستقل عن نظام التشغيل: نواة اللغة فقط |

### الأهداف المستقلة وأهداف المسرعات

ليست لهذه الأهداف طبقة نظام تشغيل؛ فالبرامج تستعمل نواة اللغة ووحدات `std` التي لا تعتمد على نظام تشغيل.

| الهدف | المعمارية | المخرجات |
|---|---|---|
| `riscv32-unknown-elf` | riscv32 | ملفات كائنات، شيفرة تجميع |
| `avr-unknown-unknown` | avr | ملفات كائنات، شيفرة تجميع |
| `msp430-unknown-elf` | msp430 | ملفات كائنات، شيفرة تجميع |
| `thumbv6m-none-eabi` | arm (Cortex-M0/M0+) | ملفات كائنات بمدخل Cortex-M، شيفرة تجميع |
| `thumbv7m-none-eabi` | arm (Cortex-M3) | ملفات كائنات بمدخل Cortex-M، شيفرة تجميع |
| `thumbv7em-none-eabi` | arm (Cortex-M4/M7، استدعاءات بفاصلة عائمة برمجية) | ملفات كائنات بمدخل Cortex-M، شيفرة تجميع |
| `thumbv7em-none-eabihf` | arm (Cortex-M4F/M7F، استدعاءات بفاصلة عائمة عتادية) | ملفات كائنات بمدخل Cortex-M، شيفرة تجميع |
| `hexagon-unknown-elf` | hexagon | ملفات كائنات، شيفرة تجميع |
| `lanai-unknown-unknown` | lanai | ملفات كائنات، شيفرة تجميع |
| `bpfel-unknown-none` | bpf | ملفات كائنات، شيفرة تجميع |
| `amdgcn-amd-amdhsa` | amdgpu | ملفات كائنات، شيفرة تجميع |
| `spirv64-unknown-unknown` | spirv64 | ملفات كائنات SPIR-V، شيفرة تجميع |
| `nvptx64-nvidia-cuda` | nvptx64 | شيفرة تجميع فقط |
| `xcore-unknown-unknown` | xcore | شيفرة تجميع فقط |

لا يستطيع السلطان ربط هذه الأهداف في ملف تنفيذي: فطلب `exe` يُبلَّغ عنه بـ`SULTANC-LINK-OUTPUT-UNSUPPORTED`.
استعمل `-c` أو `--emit=obj` لملفات الكائنات، و`--emit=asm` لشيفرة التجميع.

وليس لهذه الأهداف مخصص ذاكرة. فالبرنامج الذي يحتاج إلى ذاكرة وقت التشغيل (`ألحق`، أو متجه حرفي) يعرف
الدوال الموسومة بـ`@@تخصيص_عام` و`@@إعادة_تخصيص_عام` و`@@تحرير_عام`، وإلا رفض عند تلك العبارة برمز
`SULTANC-TARGET-FEATURE-UNSUPPORTED`. ولا تترجم إلى ملف الكائن دوال المكتبة التي لا يبلغها البرنامج، فلا تحتاج إلى
مخصص.

وتستعمل أهداف Cortex-M ‏(`thumbv*-none-eabi[hf]`) خلفية LLVM وحدها. ويحمل ملف الكائن لكل برنامج له مدخل جدولَ
المتجهات ومعالج إعادة التشغيل (`compiler/sultanc_codegen_llvm/src/back/cortex_m_entry.sn`)، ويربط خارج المترجم بسكربت
الربط `library/std/src/sys/pal/none/arm/cortex_m/cortex_m.ld`.

### ما لم يُدعم بعد: ve-linux-gnu

يُترجم `ve-linux-gnu` (NEC Vector Engine) إلى ملفات كائنات وشيفرة تجميع، لكن ليست له طبقة نظام تشغيل في المكتبة
القياسية. فلا توجد في VE مصيدة للنواة: استدعاء النظام طلب يُرسَل إلى خدمة VEOS. يُخزَّن الرقم والوسائط في منطقة ذاكرة
مشتركة خاصة بكل خيط، يضع بدءُ التشغيل في VEOS وglibc عنوانَها في كتلة التحكم بالخيط (`tcbhead_t.shm_offset`،
glibc-ve `sysdeps/unix/sysv/linux/ve/sysdep.h`)، ثم تُنفَّذ `monc`. ويحتاج النقل إلى بروتوكول بدء التشغيل ذاك، وإلى
عتاد VE أو محاكٍ للتحقق منه.

## ما الذي يقع أين

| الطبقة | المالك | ملاحظات |
|---|---|---|
| الواجهة الثنائية للنواة (أرقام استدعاءات النظام، والرايات، وتخطيطات السجلات، وترتيب البايتات) | المكتبة القياسية: `library/std/src/sys/pal/**` | تُولَّد جداول Linux من ترويسات UAPI لنواة كل معمارية (`tools/generate/generate_linux_syscalls.py`، `generate_linux_uapi.py`). وتأخذ الواجهات الثنائية ذات 32 بت صفوف `ilp32:` من `tools/generate/registry/linux_syscalls.def` (clock_gettime64، ppoll_time64، mmap2، _llseek، fcntl64). وتُولَّد جداول FreeBSD من ترويساته (releng/14.2) في `sys/pal/unix/freebsd`: جدول واحد لاستدعاءات النظام لكل المعماريات (`generate_freebsd_syscalls.py`، `registry/freebsd_syscalls.def`، ولكل صف نموذج الدالة (prototype) الخاص به من `syscalls.master`)، وقيم الرايات وإزاحات `struct stat` وتصنيف errno (`generate_freebsd_uapi.py`، وتُقرأ بمعالج سي مسبق للهدف (`-E -dM`) و`offsetof`). |
| مزودات نظام التشغيل (الملفات، والعمليات، والمقابس، والذاكرة، والساعات) | المكتبة القياسية | فرع واحد محروس لكل نظام تشغيل في `library/std/src/sys/*.sn`. ويخدم مزود النواة المباشر في `sys/pal/unix/linux` نظامَ FreeBSD أيضًا: فهو يأخذ أرقامه من الجدول المختار (`syscalls/selection.sn`) وثوابته من قيم النواة المختارة (`linux/uapi.sn` أو `freebsd/uapi.sn`، بأسماء الدوال نفسها). وحيث يختلف استدعاء FreeBSD، تتولاه كتلة خاصة بـFreeBSD: `fstatat` بدلًا من `statx`، وسجلات `getdirentries`، و`__getcwd`، و`wait4` بدلًا من `waitid`، و`fork` بدلًا من `clone`، و`getrlimit`/`setrlimit` بدلًا من `prlimit64`، و`hw.pagesize` عبر `__sysctl` بدلًا من auxv في procfs. |
| تعليمة الدخول إلى النواة، و`_start`، وتوحيد راية الخطأ | الخلفية (`compiler/sultanc_codegen_llvm/{lowering,entry}.sn`) | الشيفرة الوحيدة الخاصة بكل معمارية خارج المكتبة القياسية. في i386 يمرر الرقم والوسيط السادس عبر كتلة في المكدس حتى يمكن حفظ EBP. ويشير FreeBSD إلى الأخطاء براية الحمل (amd64، arm64) أو بـt0 (riscv) مع errno موجب، وتحوله سلسلة التعليمات إلى -errno. وتأخذ `_start` فيه كتلة الوسائط من rdi أو x0 أو a0، ويحمل الملف التنفيذي ملاحظة الواجهة الثنائية `.note.tag` (osrel 1402000) إلى جانب `ELFOSABI_FREEBSD`. |
| العمليات الحسابية التي يفتقر إليها الهدف | الخلفية (`compiler/sultanc_codegen_llvm/src/lowering/wide_division.sn`؛ والضرب مع التحقق من الفيض في `lowering.sn`) | توسع في التمثيل الوسيط فلا يربط compiler-rt. توسع قسمة الأعداد ذات 64 بت في الأهداف ذات 32 و16 بت، وكذلك القسمة بكل عرض في الأهداف التي لا تعليمة قسمة فيها (ARMv7-A، الذي لا يضمن SDIV/UDIV؛ وAVR؛ وMSP430؛ وHexagon؛ وLanai)، بدالة واحدة لكل عرض تعتمد القسمة بالإزاحة والطرح مع الاستعادة (`sultanc.udivmodN`). وفي الأهداف التي لا ضرب فيها بناتج عرضه 128 بت، يحسب فيض الضرب المتحقق منه بعرض 64 بت من نصفي كل معامل بعرض 32 بت، بدالة لذي الإشارة وأخرى لغيره (`sultanc.umulov64`، `sultanc.smulov64`). ويقسم SPARC V9 المعاملات ذات 8 و16 و32 بت بعرض 64 بت (`SDIVX`/`UDIVX`) بدلا من `SDIV`/`UDIV` المهملتين اللتين تعتمدان على السجل Y، لأن `sdiv` في QEMU 8.2 يقسم أيضا على المقسوم عليه الممدد بالأصفار، ويعطي حواصل قسمة خاطئة للمعاملات الضيقة ذات الإشارة. |
| الربط | برامج الربط المدمجة (ELF وMach-O وCOFF وwasm)؛ ورابط خارجي لبرامج ELF المربوطة بمكتبة سي على معماريات غير x86_64 وaarch64 (`compiler/sultanc_interface/src/output/external_linker.sn`، `$SULTANC_LINKER`) | ملفات تنفيذية ساكنة، بلا libc، ما لم يربط البرنامج سي. |

لا تحتاج الخلفية الأصلية لمعمارية جديدة إلا إلى الدخول إلى النواة و`_start`؛ أما طبقة المكتبة القياسية فمشتركة مع خلفية LLVM.

## التحقق

يُتحقق من كل هدف بأقوى مستوى تسمح به بيئته.

| المستوى | الأهداف | المعنى |
|---|---|---|
| التشغيل الأصلي | `x86_64-linux`؛ و`arm64-darwin` على جهاز Mac بمعالج arm64 | يعمل الملف التنفيذي المبني على المضيف |
| qemu-user | aarch64 وriscv64 وloongarch64 وpowerpc64le وs390x وmips64el وsparcv9 وi686 وarmv7 على Linux؛ وأهداف Android | تعمل الأمثلة تحت `qemu-<arch>` وتُقارن مخرجاتها بمخرجات x86_64؛ والبرنامج الذي يستورد سي يستعمل مكتبة سي لهدفه من حزم أوبونتو `libc6-<arch>-cross` |
| Wine | `x86_64-windows-msvc` و`x86_64-windows-gnu` | يعمل الملف التنفيذي بصيغة PE تحت Wine |
| آلة FreeBSD الافتراضية | `x86_64-freebsd`؛ و`aarch64-freebsd` و`riscv64-freebsd` تحت محاكاة النظام في qemu | تعمل الأمثلة في نظام FreeBSD ضيف |
| مشغّل WASI | `wasm32-wasi` | مشغّل متوافق مع wasmtime |
| مشغل CI | `x86_64-darwin` (`macos-15-intel`)، و`x86_64-windows-msvc` (`windows-2025`)، و`aarch64-windows-msvc` (`windows-11-arm`) | يعمل المترجم الذي يبنيه المضيف لنفسه عليه في طبقة CI الكاملة (`.github/workflows/host.yml`؛ وهذه المشغلات أول تشغيل له على تلك الأنظمة): يبني برنامجا ويشغله، ويفسر برنامجا، ويشغل كل وحدات الاختبار؛ ويتحقق `tools/audit/macos_imports_audit.py` أيضا من استيرادات Mach-O بمقارنتها بـSDK |
| ملفات الكائنات وشيفرة التجميع | الأهداف المستقلة وأهداف المسرعات | ينتج المترجم ملفات كائنات أو شيفرة تجميع |

في مقارنة الأمثلة الاثني عشر تحت qemu لكل من riscv64 وloongarch64 وpowerpc64le وs390x وmips64el وsparcv9، تكون
المخرجات مطابقة لمخرجات x86_64. وينجح i686 وarmv7 في كل مثال. وعلى FreeBSD x86_64، يطابق كل مثال قابل للبناء نظيرَه
على x86_64 Linux، وتُفحص استدعاءات النظام فيه بـ`truss`. وعلى الآلتين الافتراضيتين aarch64 وriscv64، يعطي كل مثال
قابل للبناء (87 مثالًا، مبنية بخلفية LLVM) المخرجات نفسها وحالة الخروج نفسها كما على x86_64 Linux. ويُظهر
`io/logging` الخرج القياسي (stdout) والخطأ القياسي (stderr) متداخلين بترتيب مختلف عبر ssh، مع تطابق كل تدفق منهما على
حدة. ويشغّل `tools/tests/freebsd_examples.sh` أمثلة x86_64 على مضيف Linux عبر أداة تحويل لاستدعاءات النظام تعتمد على
ptrace (`tools/tests/freebsd_abi_emulator.c`).

### التحقق المتقاطع من هدف Linux

<div dir="ltr">

```sh
./build/sultanc --backend=llvm --target=riscv64-linux-gnu examples/ar/fs/files.sn -o files
qemu-riscv64 ./files
```

</div>

### إعادة توليد جداول FreeBSD

لا تقرأ المولدات إلا ترويسات `sys/` و`include/` من شجرة مصدر FreeBSD.

<div dir="ltr">

```sh
git clone --depth 1 -b releng/14.2 https://github.com/freebsd/freebsd-src
python3 tools/generate/generate_freebsd_syscalls.py --src freebsd-src
python3 tools/generate/generate_freebsd_uapi.py --src freebsd-src
```

</div>

### تشغيل FreeBSD على aarch64 وriscv64 تحت qemu

تعمل صور الآلات الافتراضية الرسمية تحت محاكاة النظام في qemu (TCG؛ ولا حاجة إلى KVM). والحزم المطلوبة على Ubuntu
24.04 هي `qemu-system-arm qemu-system-misc qemu-efi-aarch64 u-boot-qemu opensbi`. والصور موجودة في
`https://download.freebsd.org/releases/VM-IMAGES/14.5-RELEASE/{aarch64,riscv64}/Latest/`:
`FreeBSD-14.5-RELEASE-arm64-aarch64-ufs.qcow2.xz`
و`FreeBSD-14.5-RELEASE-riscv-riscv64-ufs.qcow2.xz`. تحقق من سلامتها بمقارنتها بـ`CHECKSUM.SHA256`. ولم يعد
الإصدار 14.2 موجودًا على المرآة؛ والإصدار 14.5 يشغّل الملفات التنفيذية المبنية على ترويسات 14.2. وتحويل الصورة
بـ`qemu-img convert -c -O qcow2` يخفض حجمها إلى النصف.

<div dir="ltr">

```sh
# aarch64: برنامج UEFI الثابت، وأجهزة virtio PCI، وSSH على المنفذ 2223 في المضيف
qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 2048 -display none \
  -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd \
  -drive file=arm64-aarch64.qcow2,if=none,id=hd0,format=qcow2 -device virtio-blk-pci,drive=hd0 \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2223-:22 -device virtio-net-pci,netdev=n0 \
  -serial unix:ser-aarch64.sock,server,nowait -monitor none

# riscv64: يبدأ OpenSBI، ثم U-Boot (في النمط S)، الذي يُقلع محمّل EFI في الصورة؛ وSSH على المنفذ 2224
qemu-system-riscv64 -M virt -smp 4 -m 2048 -display none \
  -bios /usr/lib/riscv64-linux-gnu/opensbi/generic/fw_jump.bin \
  -kernel /usr/lib/u-boot/qemu-riscv64_smode/u-boot.bin \
  -drive file=riscv-riscv64.qcow2,if=none,id=hd0,format=qcow2 -device virtio-blk-device,drive=hd0 \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2224-:22 -device virtio-net-device,netdev=n0 \
  -serial unix:ser-riscv64.sock,server,nowait -monitor none
```

</div>

تسجّل الصورُ دخولَ المستخدم `root` في وحدة التحكم التسلسلية بلا كلمة مرور. ومن خلال مقبس وحدة التحكم، ثبّت مفتاحًا في
`/root/.ssh/authorized_keys`، وأضف `PermitRootLogin prohibit-password` إلى `/etc/ssh/sshd_config`، ثم شغّل
`sysrc sshd_enable=YES; service sshd keygen; service sshd start` (فـsshd معطل في الصور، وتوليد مفاتيح المضيف
يستغرق عدة دقائق على riscv64 تحت TCG). انسخ البرنامج بـ`scp -P 2223` (أو 2224) وشغّله عبر `ssh`. وتحت TCG على
مضيف رباعي النوى، تُقلع الآلة الافتراضية aarch64 في نحو 3 دقائق، والآلة riscv64 في نحو 10 دقائق، وتعمل برامج
riscv64 أبطأ من برامج aarch64 بنحو عشر مرات.

## القيود

- تغطي الخلفية الأصلية أربعة أهداف؛ وكل هدف آخر يحتاج إلى خلفية LLVM.
- ليست لـ`ve-linux-gnu` طبقة نظام تشغيل في المكتبة القياسية.
- لا تنتج الأهداف المستقلة وأهداف المسرعات إلا ملفات كائنات أو شيفرة تجميع.
- على `x86_64-darwin` ومضيفي Windows لا يُنفَّذ اختبار التشغيل إلا إذا سمّت `// أهداف:` ذلك المضيف؛ والاختبار الذي لا
  يسمي إلا `arm64-darwin` و`x86_64-linux` يُترجم هناك ولا يُشغَّل.
- ليس في `wasm32-wasi` عمليات ولا خيوط ولا أقفال ملفات، ومقابسه مقصورة على المفتوحة مسبقًا.

## انظر أيضًا

- [اعتماديات المنصات](platform-dependencies.md): كل واجهة نظام تستوردها المكتبة القياسية، لكل منصة.
- [التزامن](concurrency.md#خيوط-نظام-التشغيل): دعم الخيوط في كل نظام تشغيل.
- [MSIR وتوليد الشيفرة](../internals/msir-and-codegen.md): كيف تتكامل الخلفيات وبرامج الربط.
- [الإقلاع الذاتي](../internals/bootstrap.md): بناء المترجم مع LLVM أو بدونه.

</div>
