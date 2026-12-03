<div dir="rtl">

**العربية** | [English](../../en/contributing/releases.md)

# الإصدارات

إصدار السلطان مجموعة أرشيفات مبنية مسبقًا، واحد لكل مضيف، يبنيها التكامل المستمر من التزام موسوم واحد على
`master`. تقول هذه الصفحة ما في الإصدار، وكيف يُحدَّد رقمه، وكيف يُصنع.

## ما في الإصدار

| الأرشيف | المضيف |
| --- | --- |
| `sultanc-VERSION-x86_64-linux.tar.gz` | Linux ‏x86_64 |
| `sultanc-VERSION-aarch64-linux-gnu.tar.gz` | Linux ‏arm64 |
| `sultanc-VERSION-arm64-darwin.tar.gz` | macOS على Apple silicon |
| `sultanc-VERSION-x86_64-darwin.tar.gz` | macOS على Intel |
| `sultanc-VERSION-x86_64-windows-msvc.zip` | Windows ‏x64 |

ويُفك كل أرشيف إلى مجلد واحد هو `sultanc-VERSION-TARGET/`:

<div dir="ltr">

```text
bin/sultanc            المترجم
bin/supax              مدير الحزم
bin/sultanc-analyzer   خادم اللغة (LSP)
library/               المكتبة القياسية، ويجدها المترجم بجوار bin/
LICENSE  README.md  INSTALL.txt
```

</div>

وعلى Windows تنتهي البرامج بـ`.exe`. وعلى المضيفات التي لا خلفية أصلية لها (Linux ‏arm64، وmacOS على Intel،
وWindows) يُبنى المترجم على Linux ‏x86_64 بمترجم ذي خلفية LLVM من البذرة (ترجمة متقاطعة بلا Stage0 المكتوب بلغة C)،
وفيه الخلفية الأصلية وحدها، فلا يحمل الأرشيف مكتبة LLVM؛ ثم يبني ذلك المترجمُ Supax وsultanc-analyzer على المضيف نفسه.
وبجوار الأرشيفات في الإصدار ملف `.sha256` لكل أرشيف، و`SHA256SUMS.txt` الذي يجمعها،
وشهادة لمصدر بناء (build provenance) كل أرشيف.

ولتثبيت أحدها: تحقق منه بالملف `SHA256SUMS.txt`، وفكّه، وأضف مجلده `bin/` إلى `PATH`
([README](../../../README.md#التثبيت)). ويتحقق `gh attestation verify ARCHIVE --repo sultan-language/sultanc` من أن
التكامل المستمر بناه من الالتزام الموسوم.

### أسماء تعتمد عليها نصوص التثبيت

تبني نصوص التثبيت وبيانات الحزم رابط التنزيل
`https://github.com/sultan-language/sultanc/releases/latest/download/sultanc-VERSION-TARGET.tar.gz` (و`.zip` على
Windows) من النظام والمعمارية، فتبقى هذه ثابتة، وتغيير أحدها يحتاج التغيير نفسه فيها:

- أسماء `TARGET` الخمسة في الجدول أعلاه: `x86_64-linux` و`aarch64-linux-gnu` و`arm64-darwin` و`x86_64-darwin`
  و`x86_64-windows-msvc`؛
- ملفا `.sha256` و`.requires` بجوار كل أرشيف؛
- المجلد الأعلى `sultanc-VERSION-TARGET/`.

ولا يشير `/releases/latest` أبدًا إلى مسودة ولا إلى إصدار تجريبي، فلا يصل وسم `-rc.` إلى النصوص.

### ما يحتاجه الأرشيف

يقرؤه `release.py package` من برامج الأرشيف نفسها، ويكتبه في `INSTALL.txt` («Requires») وفي `ARCHIVE.requires`
بجوار الأرشيف (`sultanc-VERSION-TARGET.tar.gz.requires`)، سطرًا `key=value` لكل حاجة، ليتحقق منه النص قبل التنزيل:

| المفتاح | الأرشيف | المعنى |
| --- | --- | --- |
| `glibc` | Linux | أحدث إصدار رموز `GLIBC_` يحتاجه برنامج أو مكتبة فيه: أقدم glibc يعمل عليه |
| `glibcxx` | Linux مع libLLVM | أحدث إصدار `GLIBCXX_` تحتاجه libLLVM المرفقة من libstdc++ |
| `macos` | macOS | أحدث `minos` في ملفات Mach-O فيه: أقدم macOS يعمل عليه |
| `msvc-runtime` | Windows | دائمًا `none`: تفشل خطوة الحزم إن استورد برنامج أو DLL بيئة تشغيل MSVC للغة C |

لا يربط سلطان بيئة تشغيل C على Windows، فلا يحتاج الأرشيف Visual C++ Redistributable: برامجه لا تستورد إلا
ملفات DLL الخاصة بـWindows. (والأرشيف الذي يرفق `LLVM-C.dll` يبنيها ببيئة التشغيل الساكنة،
`CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`، أي `/MT`، للسبب نفسه.)

### إيجاد المكتبة القياسية بعد التثبيت

يجد المترجم `library/` بجوار ملفه هو، بعد حل كل الوصلات: `<bin>/library` أو `<bin>/../library` أو
`<bin>/../lib/sultanc/library` ([سطر الأوامر](../reference/command-line.md)). فالبرنامج المبلوغ عبر وصلة
(`/opt/homebrew/bin/sultanc` في Homebrew ← `../Cellar/sultanc/VERSION/bin/sultanc`) يجد مكتبة الأرشيف الذي جاء منه،
ولا يُحسب مجلد `library/` الخاص بمشروع ما مكتبةً قياسية. ويجد سوباكس وsultanc-analyzer المترجم والمكتبة بالطريقة
نفسها (`std.env.executable`).

## الأرقام

رقم واحد يغطي سلسلة الأدوات: `sultanc` وسوباكس وsultanc-analyzer في الإصدار لها الرقم نفسه. ويُكتب رقم المترجم
مرة واحدة، في `version` من `Supax.toml` (الحزمة `sultanc`) ومن `compiler/Supax.toml` (حزمة المكتبة `compiler`)،
ويجب أن يساوي كلاهما الوسم: فالوسم `0.1.2` والمرشح `0.1.2-rc.1` يحتاجان كلاهما `0.1.2`. ولا تحمل الوسوم `v` (كوسوم Rust)، ويُسمّى الإصدار `SultanC 0.1.2`. ويختم بناء الإصدار
الرقمَ بخيار مشغّل البناء `--release-version` ([الإقلاع الذاتي](../internals/bootstrap.md#buildsh))، فيطبع
`sultanc --version` رقم الوسم، وأول 12 خانة ست عشرية من الالتزام، والخلفيات:

<div dir="ltr">

```text
$ sultanc --version
السلطان 0.1.2+<أول 12 خانة من الالتزام>
الخلفيات: native
```

</div>

ويقول بناء التطوير «إصدار تطويري» بدل الرقم. ويُبنى سوباكس وsultanc-analyzer من الالتزامين اللذين يثبّتهما
`.github/ci/components.toml`، واحد لكل مستودع، ويملؤهما المالك لكل إصدار.

## كيف يُصنع الإصدار

1. يضبط التزام الإصدار الرقمَ والمكونات المثبَّتة، ويُرقّى إلى `master` كأي التزام، فيكون
   مؤهلًا.
2. يَسِمه المالك `X.Y.Z-rc.N` ثم `X.Y.Z` (بلا `v`). ويبدأ الوسم `.github/workflows/release.yml`: يفحص الوسم، ويبني كل
   أرشيف من الالتزام الموسوم، ويثبّت كل أرشيف على مشغّل جديد لنظامه ويشغّل منه المترجم وSupax وsultanc-analyzer من
   صدفة جديدة (`install-check`: الأرشيفات نفسها، لا `/releases/latest` أبدًا)، وينتظر موافقة المالك، ثم ينشئ إصدارًا **مسودة** ملاحظاته خطوات التثبيت ثم الملاحظات التي يولّدها GitHub من التغييرات منذ الإصدار السابق، ويحررها المالك في المسودة (ومسودة
   إصدار تجريبي لوسوم `-rc.`).
3. يراجع المالك المسودة وينشرها. ولا ينشر التكامل المستمر إصدارًا أبدًا، ولا يدفع وسمًا ولا ينقله.

## انظر أيضًا

- [الإقلاع الذاتي](../internals/bootstrap.md): كيف يُبنى مترجم كل مضيف
- [دليل المساهمين](README.md)

</div>
