<div dir="rtl">

<div align="center">

<img src="https://raw.githubusercontent.com/sultan-language/sultanc-vscode/main/icons/sultanc-logo.svg" alt="SultanC" width="110">

# السلطان

**لغة برمجة أنظمة تُكتب بالعربية، ومترجمها مكتوب بها.**

[![CI](https://github.com/sultan-language/sultanc/actions/workflows/ci.yml/badge.svg)](https://github.com/sultan-language/sultanc/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/sultan-language/sultanc?include_prereleases&label=release)](https://github.com/sultan-language/sultanc/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

[الكتاب](https://sultan-language.github.io/sultanc/ar/book/title-page.html) ·
[التوثيق](https://sultan-language.github.io/sultanc/ar/index.html) ·
[الملعب](https://sultan-language.github.io/playground/) ·
[الإصدارات](https://github.com/sultan-language/sultanc/releases) ·
[المساهمة](docs/ar/contributing/README.md)

**العربية** · [English](docs/en/README.md)

</div>

---

هذا هو المستودع الرئيسي لشيفرة السلطان المصدرية، وفيه المترجم والمكتبة القياسية والتوثيق.

السلطان لغة تُترجَم إلى شيفرة آلة أصلية، وتفرض أمان الذاكرة بفحص الملكية والاستعارة في وقت الترجمة. كلماتها المفتاحية
متاحة بالعربية والإنجليزية صياغتين كاملتين متكافئتين للغة واحدة، وكل رسالة تشخيص متاحة باللغتين. والمترجم مكتوب
بالسلطان ويترجم نفسه، ويُفحص كل بناء بالنقطة الثابتة للاستضافة الذاتية المتطابقة بايتًا ببايت (S2 == S3).

## الميزات

- فحص الملكية والاستعارة والنقل قبل توليد الشيفرة
- أنواع البيانات الجبرية ومطابقة الأنماط مع التحقق من تغطية جميع الحالات
- الأنواع العامة والتقييم في وقت الترجمة
- الأخطاء قيمٌ عادية، وتُمرَّر إلى المستدعي بالعامل `؟`
- الخيوط والعمليات الذرية وأدوات المزامنة، مع فحص في وقت الترجمة لما يلتقطه الخيط
- تمثيل وسيط مُتحقَّق منه (MSIR) مبني على نموذج LLVM IR
- خلفيتان أصليتان لمعماريتي x86-64 وARM64، وخلفية LLVM لبقية الأهداف
- برامج ربط مدمجة لصيغ ELF وMach-O وPE/COFF وWebAssembly، دون حاجة إلى libc على Linux وFreeBSD
- مفسر يشغّل التمثيل الوسيط نفسه والمكتبة القياسية نفسها التي تستخدمها الشيفرة المترجمة

## البدء

تُنشر أرشيفات جاهزة لأنظمة Linux وmacOS وWindows في [صفحة الإصدارات](https://github.com/sultan-language/sultanc/releases)،
وفي كل أرشيف `sultanc` ومدير الحزم `supax` وخادم اللغة `sultanc-analyzer` والمكتبة القياسية. ويشرح
[فصل التثبيت](docs/ar/book/ch01-01-installation.md) في الكتاب طريقة التثبيت على كل منصة.

## البناء من المصدر

لا يحتاج البناء إلا مترجم C، فهو يبدأ من بذرة WebAssembly المحفوظة في هذا المستودع، ولا يحتاج إلى مترجم سلطان سابق.

<div dir="ltr">

```sh
git clone https://github.com/sultan-language/sultanc.git
cd sultanc
./build.sh
```

</div>

يُكتب المترجم في `build/sultanc`. ويفحص `./build.sh verify` النقطة الثابتة للاستضافة الذاتية، ويضمّن
`./build.sh --enable-llvm` خلفية LLVM (من الإصدار 19 إلى 23). وتصف صفحة [الإقلاع الذاتي](docs/ar/internals/bootstrap.md)
البذرة ومراحل البناء والأنظمة التي لا خلفية أصلية لها.

## المنصات المدعومة

| نظام التشغيل | المعماريات |
|---|---|
| Linux | x86_64، aarch64، riscv64، loongarch64، ppc64le، s390x، mips64el، sparcv9، i686، armv7 |
| macOS | arm64، x86_64 |
| Windows | x64، arm64 |
| FreeBSD | x86_64، aarch64، riscv64 |
| Android | x86_64، aarch64، armv7 |
| WebAssembly | WASI (wasm32)، وwasm32 وwasm64 دون نظام تشغيل |

تخدم الخلفيتان الأصليتان x86_64 وarm64، وتُبنى بقية الأهداف عبر LLVM. انظر [الأهداف](docs/ar/reference/targets.md).

## التوثيق

التوثيق منشور على [sultan-language.github.io/sultanc](https://sultan-language.github.io/sultanc/)، ويُبنى من المجلد
[`docs/`](docs).

- [كتاب السلطان](docs/ar/book/SUMMARY.md): اللغة من التثبيت إلى البرامج الكاملة
- [المرجع](docs/ar/index.md): نظام الأنواع، والملكية، والسمات، والأخطاء، والتزامن، والمكتبة القياسية
- [البنية الداخلية](docs/ar/index.md): بنية المترجم، وMSIR، وتحليل الأمان، والإقلاع الذاتي
- [الأمر `sultanc`](docs/ar/reference/command-line.md): كل خيارات سطر الأوامر

## المساهمة

المساهمات مرحب بها. انظر [دليل المساهمين](docs/ar/contributing/README.md) لبنية المستودع، والبناء أثناء التطوير،
ومجموعة الاختبارات، وأعراف التوثيق. وأبلغ عن الأخطاء واطلب الميزات في [متتبع المشكلات](https://github.com/sultan-language/sultanc/issues).

## الترخيص

السلطان موزع بموجب شروط [ترخيص MIT](LICENSE).

</div>
