[العربية](../../ar/book/appendix-04-standard-library.md) | **English**

# D. The Standard Library by Module

The standard library, `std` (Arabic `المكتبة`), is organized in folders of modules. This list is read from
its root files, which declare each module's Arabic spelling. Import a module with either spelling:
`import std.text.number;` or `استورد المكتبة.نصوص.أعداد;`.

[Standard library coverage](../reference/std-coverage.md) in the reference describes what each module
provides, and lists the packages that hold what std leaves out.

## `std.io`, `المكتبة.دخ`

Printing, reading lines, readers and writers.

| Module | Arabic |
| --- | --- |
| `std.io.adapters` | `المكتبة.دخ.محولات` |
| `std.io.buffered_reader` | `المكتبة.دخ.قارئ_مؤقت` |
| `std.io.buffered_writer` | `المكتبة.دخ.كاتب_مؤقت` |
| `std.io.cursor` | `المكتبة.دخ.مؤشر` |
| `std.io.print` | `المكتبة.دخ.اطبع` |
| `std.io.print_failure` | `المكتبة.دخ.اطبع_فشل` |
| `std.io.print_formatted` | `المكتبة.دخ.اطبع_منسقا` |
| `std.io.println` | `المكتبة.دخ.اطبع_سطر` |
| `std.io.read_line` | `المكتبة.دخ.اقرأ_سطر` |
| `std.io.reader` | `المكتبة.دخ.قارئ` |
| `std.io.writer` | `المكتبة.دخ.كاتب` |

## `std.fs`, `المكتبة.ملفات`

Files, folders, paths, permissions, locks.

| Module | Arabic |
| --- | --- |
| `std.fs.attributes` | `المكتبة.ملفات.سمات` |
| `std.fs.canonical` | `المكتبة.ملفات.مسار_قانوني` |
| `std.fs.directory` | `المكتبة.ملفات.مجلد` |
| `std.fs.error` | `المكتبة.ملفات.أخطاء` |
| `std.fs.handle` | `المكتبة.ملفات.مقبض` |
| `std.fs.links` | `المكتبة.ملفات.وصلات` |
| `std.fs.lock` | `المكتبة.ملفات.قفل_ملف` |
| `std.fs.metadata` | `المكتبة.ملفات.بيانات_وصفية` |
| `std.fs.mutation` | `المكتبة.ملفات.تعديل` |
| `std.fs.path` | `المكتبة.ملفات.مسار` |
| `std.fs.permissions` | `المكتبة.ملفات.أذونات` |
| `std.fs.read_file` | `المكتبة.ملفات.قراءة_ملف` |
| `std.fs.write_bytes` | `المكتبة.ملفات.كتابة_بايتات` |
| `std.fs.write_file` | `المكتبة.ملفات.كتابة_ملف` |

## `std.text`, `المكتبة.نصوص`

Joining, searching, splitting, numbers in text, builders.

| Module | Arabic |
| --- | --- |
| `std.text.system_language` | `المكتبة.نصوص.لغة_النظام` |
| `std.text.bidi` | `المكتبة.نصوص.اتجاه` |
| `std.text.builder` | `المكتبة.نصوص.باني` |
| `std.text.float` | `المكتبة.نصوص.عشري` |
| `std.text.format` | `المكتبة.نصوص.تنسيق` |
| `std.text.from_bytes` | `المكتبة.نصوص.من_بايتات` |
| `std.text.language` | `المكتبة.نصوص.لغة` |
| `std.text.number` | `المكتبة.نصوص.أعداد` |
| `std.text.radix` | `المكتبة.نصوص.أساس` |
| `std.text.substring` | `المكتبة.نصوص.مقطع` |
| `std.text.transform` | `المكتبة.نصوص.تحويل` |
| `std.text.compare` | `المكتبة.نصوص.مقارنة` |
| `std.text.range` | `المكتبة.نصوص.نطاق` |
| `std.text.search` | `المكتبة.نصوص.بحث` |

## `std.memory`, `المكتبة.ذاكرة`

Allocation and raw memory.

| Module | Arabic |
| --- | --- |
| `std.memory.system` | `المكتبة.ذاكرة.نظام` |
| `std.memory.allocator` | `المكتبة.ذاكرة.مخصص` |

## `std.net`, `المكتبة.شبكة`

Ip addresses, dns, tcp and udp.

| Module | Arabic |
| --- | --- |
| `std.net.dns` | `المكتبة.شبكة.أسماء_النطاقات` |
| `std.net.ip` | `المكتبة.شبكة.آيبي` |
| `std.net.options` | `المكتبة.شبكة.خيارات` |
| `std.net.socket_address` | `المكتبة.شبكة.عنوان_مقبس` |
| `std.net.socket_names` | `المكتبة.شبكة.أسماء_المقابس` |
| `std.net.tcp` | `المكتبة.شبكة.تي_سي_بي` |
| `std.net.udp` | `المكتبة.شبكة.يو_دي_بي` |
| `std.net.unix` | `المكتبة.شبكة.يونكس` |

## `std.debug`, `المكتبة.تدقيق`

Assertions.

| Module | Arabic |
| --- | --- |
| `std.debug.assert` | `المكتبة.تدقيق.تأكد` |
| `std.debug.location` | `المكتبة.تدقيق.موقع` |

## `std.error`, `المكتبة.أخطاء`

The standard `error` type.

| Module | Arabic |
| --- | --- |
| `std.error.from_command` | `المكتبة.أخطاء.من_أمر` |
| `std.error.from_net` | `المكتبة.أخطاء.من_شبكة` |
| `std.error.from_os` | `المكتبة.أخطاء.من_نظام` |
| `std.error.context` | `المكتبة.أخطاء.سياق` |
| `std.error.failure` | `المكتبة.أخطاء.فشل` |
| `std.error.from_fmt` | `المكتبة.أخطاء.من_تنسيق` |
| `std.error.from_number` | `المكتبة.أخطاء.من_عدد` |

## `std.process`, `المكتبة.عمليات`

Arguments, exit, panic, running other programs.

| Module | Arabic |
| --- | --- |
| `std.process.argument` | `المكتبة.عمليات.وسيطة` |
| `std.process.argument_count` | `المكتبة.عمليات.عدد_الوسائط` |
| `std.process.arguments` | `المكتبة.عمليات.الوسائط` |
| `std.process.child` | `المكتبة.عمليات.عملية_ابن` |
| `std.process.command` | `المكتبة.عمليات.أمر` |
| `std.process.exit` | `المكتبة.عمليات.اخرج` |
| `std.process.failure` | `المكتبة.عمليات.فشل` |
| `std.process.id` | `المكتبة.عمليات.معرف_العملية` |
| `std.process.panic_handler` | `المكتبة.عمليات.معالج_الانهيار` |
| `std.process.failure_text` | `المكتبة.عمليات.نص_الفشل` |
| `std.process.panic` | `المكتبة.عمليات.انهيار` |

## `std.env`, `المكتبة.بيئة`

Environment variables and directories.

| Module | Arabic |
| --- | --- |
| `std.env.environment` | `المكتبة.بيئة.بيئة_العمل` |
| `std.env.executable` | `المكتبة.بيئة.البرنامج_الحالي` |
| `std.env.system` | `المكتبة.بيئة.نظام` |
| `std.env.table` | `المكتبة.بيئة.جدول` |
| `std.env.variables` | `المكتبة.بيئة.متغيرات` |

## `std.time`, `المكتبة.وقت`

Clocks, sleeping, durations.

| Module | Arabic |
| --- | --- |
| `std.time.time` | `المكتبة.وقت.الوقت` |
| `std.time.instant` | `المكتبة.وقت.لحظة` |
| `std.time.system_time` | `المكتبة.وقت.وقت_النظام` |
| `std.time.duration_text` | `المكتبة.وقت.نص_المدة` |
| `std.time.duration` | `المكتبة.وقت.مدة` |
| `std.time.duration_float` | `المكتبة.وقت.مدة_عشرية` |

## `std.testing`, `المكتبة.اختبارات`

Helpers for tests.

| Module | Arabic |
| --- | --- |
| `std.testing.harness` | `المكتبة.اختبارات.مشغل` |

## `std.os`, `المكتبة.نظام_التشغيل`

Operating-system details.

| Module | Arabic |
| --- | --- |
| `std.os.allocation` | `المكتبة.نظام_التشغيل.تخصيص` |
| `std.os.allocation_cache` | `المكتبة.نظام_التشغيل.مخبأ_التخصيص` |
| `std.os.allocator_platform` | `المكتبة.نظام_التشغيل.منصة_المخصص` |
| `std.os.arguments` | `المكتبة.نظام_التشغيل.وسائط` |
| `std.os.buffer` | `المكتبة.نظام_التشغيل.مخزن` |
| `std.os.capability` | `المكتبة.نظام_التشغيل.مرافق` |
| `std.os.child_stdio` | `المكتبة.نظام_التشغيل.قنوات_العملية_الابن` |
| `std.os.clock` | `المكتبة.نظام_التشغيل.ساعة` |
| `std.os.directory` | `المكتبة.نظام_التشغيل.مجلد` |
| `std.os.entropy` | `المكتبة.نظام_التشغيل.عشوائية` |
| `std.os.environment` | `المكتبة.نظام_التشغيل.بيئة` |
| `std.os.environment_list` | `المكتبة.نظام_التشغيل.قائمة_البيئة` |
| `std.os.environment_validation` | `المكتبة.نظام_التشغيل.تحقق_البيئة` |
| `std.os.error` | `المكتبة.نظام_التشغيل.أخطاء` |
| `std.os.error_translation` | `المكتبة.نظام_التشغيل.ترجمة_الأخطاء` |
| `std.os.executable` | `المكتبة.نظام_التشغيل.البرنامج` |
| `std.os.file` | `المكتبة.نظام_التشغيل.ملف` |
| `std.os.file_attributes` | `المكتبة.نظام_التشغيل.سمات_الملف` |
| `std.os.file_lock` | `المكتبة.نظام_التشغيل.قفل_الملف` |
| `std.os.io` | `المكتبة.نظام_التشغيل.دخل_خرج` |
| `std.os.path` | `المكتبة.نظام_التشغيل.مسار` |
| `std.os.poll` | `المكتبة.نظام_التشغيل.استطلاع` |
| `std.os.process` | `المكتبة.نظام_التشغيل.عملية` |
| `std.os.process_info` | `المكتبة.نظام_التشغيل.معلومات_العملية` |
| `std.os.socket` | `المكتبة.نظام_التشغيل.مقبس` |
| `std.os.socket_names` | `المكتبة.نظام_التشغيل.أسماء_المقابس` |
| `std.os.stack_limit` | `المكتبة.نظام_التشغيل.حد_المكدس` |
| `std.os.terminal` | `المكتبة.نظام_التشغيل.طرفية` |
| `std.os.threads` | `المكتبة.نظام_التشغيل.خيوط` |
| `std.os.unix_socket` | `المكتبة.نظام_التشغيل.مقبس_يونكس` |
| `std.os.virtual_memory` | `المكتبة.نظام_التشغيل.ذاكرة_افتراضية` |
| `std.os.wait_address` | `المكتبة.نظام_التشغيل.انتظار_العنوان` |
| `std.os.platform` | `المكتبة.نظام_التشغيل.منصات` |

## `std.sync`, `المكتبة.مزامنة`

Arc, mutex, channels, atomics, locks.

| Module | Arabic |
| --- | --- |
| `std.sync.arc` | `المكتبة.مزامنة.مشترك` |
| `std.sync.channel` | `المكتبة.مزامنة.قناة` |
| `std.sync.condvar` | `المكتبة.مزامنة.شرط_انتظار` |
| `std.sync.mutex` | `المكتبة.مزامنة.قفل` |
| `std.sync.once` | `المكتبة.مزامنة.مرة` |
| `std.sync.rwlock` | `المكتبة.مزامنة.قفل_قراءة_كتابة` |
| `std.sync.atomic` | `المكتبة.مزامنة.ذري` |

## `std.thread`, `المكتبة.خيوط`

Starting and joining threads.

| Module | Arabic |
| --- | --- |
| `std.thread.thread` | `المكتبة.خيوط.خيط` |

## `std.intrinsics`, `المكتبة.مضمنات`

Bit counts, byte swaps, rotations, the spin hint, fences and the cycle counter, in place of inline
assembly ([Intrinsics](../reference/intrinsics.md)).

| Module | Arabic |
| --- | --- |
| `std.intrinsics.intrinsics` | `المكتبة.مضمنات.مضمنات` |

## `std.bytes`, `المكتبة.بايتات`

Byte buffers.

| Module | Arabic |
| --- | --- |
| `std.bytes.builder` | `المكتبة.بايتات.باني` |
| `std.bytes.cursor` | `المكتبة.بايتات.مؤشر` |
| `std.bytes.range` | `المكتبة.بايتات.نطاق` |
| `std.bytes.compare` | `المكتبة.بايتات.مقارنة` |

## `std.collections`, `المكتبة.مجموعات`

Maps, sets, queues, sorting.

| Module | Arabic |
| --- | --- |
| `std.collections.btree_map` | `المكتبة.مجموعات.خريطة_شجرية` |
| `std.collections.btree_set` | `المكتبة.مجموعات.مجموعة_شجرية` |
| `std.collections.hashed` | `المكتبة.مجموعات.مجزأة` |
| `std.collections.map` | `المكتبة.مجموعات.خريطة` |
| `std.collections.set` | `المكتبة.مجموعات.مجموعة` |
| `std.collections.sort` | `المكتبة.مجموعات.ترتيب` |
| `std.collections.deque` | `المكتبة.مجموعات.رتل_مزدوج` |
| `std.collections.heap` | `المكتبة.مجموعات.كومة` |
| `std.collections.vector` | `المكتبة.مجموعات.متجهات` |

## `std.encoding`, `المكتبة.ترميز`

UTF-8, UTF-16, binary integers.

| Module | Arabic |
| --- | --- |
| `std.encoding.binary` | `المكتبة.ترميز.ثنائي` |
| `std.encoding.positions` | `المكتبة.ترميز.مواضع` |
| `std.encoding.utf16` | `المكتبة.ترميز.يوتيف16` |
| `std.encoding.utf8` | `المكتبة.ترميز.يوتيف8` |

## `std.fmt`, `المكتبة.تنسيق`

Format strings.

| Module | Arabic |
| --- | --- |
| `std.fmt.fmt` | `المكتبة.تنسيق.تنسيق` |

## `std.math`, `المكتبة.رياضيات`

Math functions, wrapping and checked arithmetic.

| Module | Arabic |
| --- | --- |
| `std.math.trigonometry` | `المكتبة.رياضيات.مثلثات` |
| `std.math.carrying` | `المكتبة.رياضيات.حمل` |
| `std.math.complex` | `المكتبة.رياضيات.مركب` |
| `std.math.float` | `المكتبة.رياضيات.عشري` |
| `std.math.integer` | `المكتبة.رياضيات.صحيح` |
| `std.math.wrapping` | `المكتبة.رياضيات.التفاف` |

## `std.unicode`, `المكتبة.يونيكود`

Unicode properties and case.

| Module | Arabic |
| --- | --- |
| `std.unicode.case_mapping` | `المكتبة.يونيكود.تحويل_الحالة` |
| `std.unicode.case_folding` | `المكتبة.يونيكود.طي_الحالة` |
| `std.unicode.properties` | `المكتبة.يونيكود.خصائص` |
| `std.unicode.unicode` | `المكتبة.يونيكود.يونيكود` |
| `std.unicode.algorithms` | `المكتبة.يونيكود.خوارزميات` |
| `std.unicode.data` | `المكتبة.يونيكود.بيانات` |
| `std.unicode.scalar` | `المكتبة.يونيكود.قيم_قياسية` |
| `std.unicode.version` | `المكتبة.يونيكود.إصدار` |

## `std.chars`, `المكتبة.حروف`

Characters and ascii.

| Module | Arabic |
| --- | --- |
| `std.chars.ascii` | `المكتبة.حروف.أسكي` |

## `std.hash`, `المكتبة.تجزئة`

Hash functions for collections.

| Module | Arabic |
| --- | --- |
| `std.hash.hasher` | `المكتبة.تجزئة.المجزئ` |
| `std.hash.random_state` | `المكتبة.تجزئة.حالة_عشوائية` |
| `std.hash.sip` | `المكتبة.تجزئة.سيب` |

## `std.random`, `المكتبة.عشوائية`

Drawing random values.

| Module | Arabic |
| --- | --- |
| `std.random.distribution` | `المكتبة.عشوائية.توزيع` |
| `std.random.system` | `المكتبة.عشوائية.النظام` |

## `std.future`, `المكتبة.مستقبل`

Values that come later.

| Module | Arabic |
| --- | --- |
| `std.future.future` | `المكتبة.مستقبل.مستقبل` |
| `std.future.pending` | `المكتبة.مستقبل.معلق` |
| `std.future.poll_fn` | `المكتبة.مستقبل.من_دالة` |
| `std.future.ready` | `المكتبة.مستقبل.جاهز` |

## `std.task`, `المكتبة.مهام`

Polling and waking tasks.

| Module | Arabic |
| --- | --- |
| `std.task.poll` | `المكتبة.مهام.استطلاع` |
| `std.task.waker` | `المكتبة.مهام.موقظ` |
| `std.task.wake` | `المكتبة.مهام.إيقاظ` |

## `std.meta`, `المكتبة.انعكاس`

Reflection.

| Module | Arabic |
| --- | --- |
| `std.meta.reflect` | `المكتبة.انعكاس.انعكاس_الأنواع` |
