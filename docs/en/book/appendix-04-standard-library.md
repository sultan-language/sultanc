[العربية](../../ar/book/appendix-04-standard-library.md) | **English**

# D. The Standard Library by Module

The standard library, `std` (Arabic `المكتبة`), is organized in folders of modules. This list is read from
its root files, which declare each module's Arabic spelling. Importing a folder gives
what its modules pass on. Import a module with either spelling: `import std.num;` or `استورد المكتبة.أعداد;`.

[Standard library coverage](../reference/std-coverage.md) in the reference describes what each module
provides, and lists the packages that hold what std leaves out.

## `std.io`, `المكتبة.دخ`

Printing, reading lines, readers and writers.

| Module | Arabic |
| --- | --- |
| `std.io.stdio` | `المكتبة.دخ.دخ_قياسي` |
| `std.io.stdio.print` | `المكتبة.دخ.دخ_قياسي.طباعة` |
| `std.io.stdio.print_formatted` | `المكتبة.دخ.دخ_قياسي.اطبع_منسقا` |
| `std.io.stdio.println` | `المكتبة.دخ.دخ_قياسي.اطبع_سطر` |
| `std.io.stdio.read_line` | `المكتبة.دخ.دخ_قياسي.اقرأ_سطر` |
| `std.io.stdio.terminal` | `المكتبة.دخ.دخ_قياسي.طرفية` |
| `std.io.buf_read` | `المكتبة.دخ.قراءة_مخزنة` |
| `std.io.buffered` | `المكتبة.دخ.مخزن_مؤقت` |
| `std.io.buffered.bufreader` | `المكتبة.دخ.مخزن_مؤقت.قارئ_مؤقت` |
| `std.io.buffered.bufwriter` | `المكتبة.دخ.مخزن_مؤقت.كاتب_مؤقت` |
| `std.io.buffered.linewriter` | `المكتبة.دخ.مخزن_مؤقت.كاتب_أسطر` |
| `std.io.copy` | `المكتبة.دخ.نسخ` |
| `std.io.cursor` | `المكتبة.دخ.مؤشر` |
| `std.io.read` | `المكتبة.دخ.قراءة` |
| `std.io.util` | `المكتبة.دخ.أدوات` |
| `std.io.error` | `المكتبة.دخ.أخطاء` |
| `std.io.io_slice` | `المكتبة.دخ.شريحة_دخ` |
| `std.io.seek` | `المكتبة.دخ.انتقال` |
| `std.io.write` | `المكتبة.دخ.كتابة` |

## `std.fs`, `المكتبة.ملفات`

Files, folders, links, permissions and locks.

| Module | Arabic |
| --- | --- |
| `std.fs.attributes` | `المكتبة.ملفات.سمات` |
| `std.fs.canonical` | `المكتبة.ملفات.مسار_قانوني` |
| `std.fs.directory` | `المكتبة.ملفات.مجلد` |
| `std.fs.handle` | `المكتبة.ملفات.مقبض` |
| `std.fs.links` | `المكتبة.ملفات.وصلات` |
| `std.fs.lock` | `المكتبة.ملفات.قفل_ملف` |
| `std.fs.metadata` | `المكتبة.ملفات.بيانات_وصفية` |
| `std.fs.mutation` | `المكتبة.ملفات.تعديل` |
| `std.fs.permissions` | `المكتبة.ملفات.أذونات` |
| `std.fs.read_file` | `المكتبة.ملفات.قراءة_ملف` |
| `std.fs.write_bytes` | `المكتبة.ملفات.كتابة_بايتات` |
| `std.fs.write_file` | `المكتبة.ملفات.كتابة_ملف` |

## `std.path`, `المكتبة.مسار`

Joining, splitting and normalizing paths.

## `std.net`, `المكتبة.شبكة`

IP addresses, name lookup, TCP and UDP.

| Module | Arabic |
| --- | --- |
| `std.net.ip_addr` | `المكتبة.شبكة.عنوان_آيبي` |
| `std.net.options` | `المكتبة.شبكة.خيارات` |
| `std.net.socket_addr` | `المكتبة.شبكة.عنوان_مقبس` |
| `std.net.socket_names` | `المكتبة.شبكة.أسماء_المقابس` |
| `std.net.tcp` | `المكتبة.شبكة.تي_سي_بي` |
| `std.net.udp` | `المكتبة.شبكة.يو_دي_بي` |
| `std.net.display_buffer` | `المكتبة.شبكة.مخزن_عرض` |
| `std.net.parser` | `المكتبة.شبكة.محلل` |

## `std.process`, `المكتبة.عمليات`

Running other programs, ending this one.

| Module | Arabic |
| --- | --- |
| `std.process.child` | `المكتبة.عمليات.عملية_ابن` |
| `std.process.command` | `المكتبة.عمليات.أمر` |
| `std.process.exit` | `المكتبة.عمليات.خروج` |
| `std.process.id` | `المكتبة.عمليات.معرف_العملية` |

## `std.env`, `المكتبة.بيئة`

Arguments, environment variables and directories.

| Module | Arabic |
| --- | --- |
| `std.env.argument` | `المكتبة.بيئة.وسيطة` |
| `std.env.argument_count` | `المكتبة.بيئة.عدد_الوسائط` |
| `std.env.arguments` | `المكتبة.بيئة.وسائط` |
| `std.env.environment` | `المكتبة.بيئة.بيئة_العمل` |
| `std.env.executable` | `المكتبة.بيئة.البرنامج_الحالي` |
| `std.env.language` | `المكتبة.بيئة.لغة` |
| `std.env.system_language` | `المكتبة.بيئة.لغة_النظام` |
| `std.env.variables` | `المكتبة.بيئة.متغيرات` |

## `std.time`, `المكتبة.وقت`

Clocks and durations.

| Module | Arabic |
| --- | --- |
| `std.time.instant` | `المكتبة.وقت.لحظة` |
| `std.time.system_time` | `المكتبة.وقت.وقت_النظام` |

## `std.thread`, `المكتبة.خيوط`

Starting and joining threads, thread-local values.

| Module | Arabic |
| --- | --- |
| `std.thread.current` | `المكتبة.خيوط.حالي` |
| `std.thread.functions` | `المكتبة.خيوط.دوال` |
| `std.thread.join_handle` | `المكتبة.خيوط.مقبض_انضمام` |
| `std.thread.lifecycle` | `المكتبة.خيوط.دورة_الحياة` |
| `std.thread.local` | `المكتبة.خيوط.محلي` |
| `std.thread.scoped` | `المكتبة.خيوط.محدود_النطاق` |

## `std.sync`, `المكتبة.مزامنة`

Shared ownership, locks, channels, atomics and barriers.

| Module | Arabic |
| --- | --- |
| `std.sync.barrier` | `المكتبة.مزامنة.حاجز` |
| `std.sync.lazy_lock` | `المكتبة.مزامنة.قفل_كسول` |
| `std.sync.mpmc` | `المكتبة.مزامنة.متعدد_المنتجين_والمستهلكين` |
| `std.sync.mpmc.error` | `المكتبة.مزامنة.متعدد_المنتجين_والمستهلكين.أخطاء` |
| `std.sync.mpmc.list` | `المكتبة.مزامنة.متعدد_المنتجين_والمستهلكين.قائمة` |
| `std.sync.nonpoison` | `المكتبة.مزامنة.بلا_تسميم` |
| `std.sync.nonpoison.condvar` | `المكتبة.مزامنة.بلا_تسميم.شرط_انتظار` |
| `std.sync.nonpoison.mutex` | `المكتبة.مزامنة.بلا_تسميم.قفل` |
| `std.sync.nonpoison.rwlock` | `المكتبة.مزامنة.بلا_تسميم.قفل_قراءة_كتابة` |
| `std.sync.once` | `المكتبة.مزامنة.مرة` |
| `std.sync.once_lock` | `المكتبة.مزامنة.قفل_مرة` |
| `std.sync.atomic` | `المكتبة.مزامنة.ذري` |

## `std.collections`, `المكتبة.مجموعات`

Maps, sets, queues and trees.

| Module | Arabic |
| --- | --- |
| `std.collections.hash` | `المكتبة.مجموعات.تجزئة` |
| `std.collections.hash.map` | `المكتبة.مجموعات.تجزئة.خريطة` |
| `std.collections.hash.set` | `المكتبة.مجموعات.تجزئة.مجموعة` |
| `std.collections.binary_heap` | `المكتبة.مجموعات.كومة_ثنائية` |
| `std.collections.btree` | `المكتبة.مجموعات.شجرة_بي` |
| `std.collections.btree.map` | `المكتبة.مجموعات.شجرة_بي.خريطة` |
| `std.collections.btree.node` | `المكتبة.مجموعات.شجرة_بي.عقدة` |
| `std.collections.btree.remove` | `المكتبة.مجموعات.شجرة_بي.حذف` |
| `std.collections.btree.search` | `المكتبة.مجموعات.شجرة_بي.بحث` |
| `std.collections.btree.set` | `المكتبة.مجموعات.شجرة_بي.مجموعة` |
| `std.collections.linked_list` | `المكتبة.مجموعات.قائمة_مترابطة` |
| `std.collections.vec_deque` | `المكتبة.مجموعات.طابور` |

## `std.string`, `المكتبة.نصوص`

Owned text: building it, numbers in text, UTF-8 and UTF-16.

| Module | Arabic |
| --- | --- |
| `std.string.builder` | `المكتبة.نصوص.باني` |
| `std.string.float` | `المكتبة.نصوص.عشري` |
| `std.string.format` | `المكتبة.نصوص.صياغة` |
| `std.string.from_bytes` | `المكتبة.نصوص.من_بايتات` |
| `std.string.number` | `المكتبة.نصوص.أعداد` |
| `std.string.radix` | `المكتبة.نصوص.أساس` |
| `std.string.to_string` | `المكتبة.نصوص.إلى_نص` |
| `std.string.utf16` | `المكتبة.نصوص.يوتيف16` |
| `std.string.utf8` | `المكتبة.نصوص.يوتيف8` |

## `std.str`, `المكتبة.شرائح_نصية`

Borrowed text: comparing, searching, splitting, case.

| Module | Arabic |
| --- | --- |
| `std.str.case_folding` | `المكتبة.شرائح_نصية.طي_الحالة` |
| `std.str.case_mapping` | `المكتبة.شرائح_نصية.تحويل_الحالة` |
| `std.str.positions` | `المكتبة.شرائح_نصية.مواضع` |
| `std.str.substring` | `المكتبة.شرائح_نصية.مقطع` |
| `std.str.transform` | `المكتبة.شرائح_نصية.تحويل` |
| `std.str.converts` | `المكتبة.شرائح_نصية.تحويلات` |
| `std.str.count` | `المكتبة.شرائح_نصية.عد` |
| `std.str.iter` | `المكتبة.شرائح_نصية.تكرار` |
| `std.str.pattern` | `المكتبة.شرائح_نصية.نمط` |
| `std.str.traits` | `المكتبة.شرائح_نصية.سمات` |
| `std.str.validations` | `المكتبة.شرائح_نصية.تحقق` |

## `std.char`, `المكتبة.حروف`

Characters and their properties.

| Module | Arabic |
| --- | --- |
| `std.char.case` | `المكتبة.حروف.حالة_الأحرف` |
| `std.char.convert` | `المكتبة.حروف.تحويل` |
| `std.char.methods` | `المكتبة.حروف.توابع` |

## `std.vec`, `المكتبة.متجهات`

Growing vectors.

| Module | Arabic |
| --- | --- |
| `std.vec.into_iter` | `المكتبة.متجهات.إلى_مكرر` |

## `std.slice`, `المكتبة.شرائح`

Runs of values: comparing, searching, sorting, joining.

| Module | Arabic |
| --- | --- |
| `std.slice.join` | `المكتبة.شرائح.وصل` |
| `std.slice.cmp` | `المكتبة.شرائح.مقارنة` |
| `std.slice.index` | `المكتبة.شرائح.فهارس` |
| `std.slice.iter` | `المكتبة.شرائح.تكرار` |
| `std.slice.rotate` | `المكتبة.شرائح.تدوير` |
| `std.slice.sort` | `المكتبة.شرائح.ترتيب` |
| `std.slice.sort.unstable` | `المكتبة.شرائح.ترتيب.غير_مستقر` |
| `std.slice.sort.unstable.heapsort` | `المكتبة.شرائح.ترتيب.غير_مستقر.ترتيب_بالكومة` |

## `std.num`, `المكتبة.أعداد`

Integers and floats: mathematics, checked and wrapping arithmetic, bytes.

| Module | Arabic |
| --- | --- |
| `std.num.f32` | `المكتبة.أعداد.عائم32` |
| `std.num.f64` | `المكتبة.أعداد.عائم64` |
| `std.num.ascii` | `المكتبة.أعداد.أسكي` |
| `std.num.complex` | `المكتبة.أعداد.مركب` |
| `std.num.error` | `المكتبة.أعداد.أخطاء` |
| `std.num.float_parse` | `المكتبة.أعداد.تحليل_العائم` |
| `std.num.imp` | `المكتبة.أعداد.تنفيذ` |
| `std.num.imp.bignum` | `المكتبة.أعداد.تنفيذ.عدد_كبير` |
| `std.num.imp.dec2flt` | `المكتبة.أعداد.تنفيذ.عشري_إلى_عائم` |
| `std.num.imp.dec2flt.parse` | `المكتبة.أعداد.تنفيذ.عشري_إلى_عائم.تحليل` |
| `std.num.imp.dec2flt.slow` | `المكتبة.أعداد.تنفيذ.عشري_إلى_عائم.بطيء` |
| `std.num.imp.flt2dec` | `المكتبة.أعداد.تنفيذ.عائم_إلى_عشري` |
| `std.num.imp.flt2dec.estimator` | `المكتبة.أعداد.تنفيذ.عائم_إلى_عشري.تقدير` |
| `std.num.imp.flt2dec.strategy` | `المكتبة.أعداد.تنفيذ.عائم_إلى_عشري.استراتيجية` |
| `std.num.imp.flt2dec.strategy.dragon` | `المكتبة.أعداد.تنفيذ.عائم_إلى_عشري.استراتيجية.دراجون` |
| `std.num.imp.flt2dec.strategy.grisu` | `المكتبة.أعداد.تنفيذ.عائم_إلى_عشري.استراتيجية.جريسو` |
| `std.num.imp.fmt` | `المكتبة.أعداد.تنفيذ.تنسيق` |
| `std.num.imp.int_sqrt` | `المكتبة.أعداد.تنفيذ.جذر_صحيح` |
| `std.num.int_macros` | `المكتبة.أعداد.أعداد_بإشارة` |
| `std.num.uint_macros` | `المكتبة.أعداد.أعداد_بلا_إشارة` |

## `std.fmt`, `المكتبة.تنسيق`

Format strings and the traits behind them.

| Module | Arabic |
| --- | --- |
| `std.fmt.builders` | `المكتبة.تنسيق.بناة` |
| `std.fmt.float` | `المكتبة.تنسيق.عشري` |
| `std.fmt.num` | `المكتبة.تنسيق.أعداد` |
| `std.fmt.num_buffer` | `المكتبة.تنسيق.مخزن_أعداد` |
| `std.fmt.rt` | `المكتبة.تنسيق.وقت_التنفيذ` |

## `std.error`, `المكتبة.أخطاء`

The common error value and its conversions.

| Module | Arabic |
| --- | --- |
| `std.error.bidi` | `المكتبة.أخطاء.اتجاه` |
| `std.error.compile_time` | `المكتبة.أخطاء.وقت_الترجمة` |
| `std.error.context` | `المكتبة.أخطاء.سياق` |
| `std.error.failure` | `المكتبة.أخطاء.فشل` |
| `std.error.from_command` | `المكتبة.أخطاء.من_أمر` |
| `std.error.from_fmt` | `المكتبة.أخطاء.من_تنسيق` |
| `std.error.from_net` | `المكتبة.أخطاء.من_شبكة` |
| `std.error.from_number` | `المكتبة.أخطاء.من_عدد` |
| `std.error.from_os` | `المكتبة.أخطاء.من_نظام` |
| `std.error.print` | `المكتبة.أخطاء.طباعة` |

## `std.panic`, `المكتبة.انهيار`

What a panic handler learns, and source places.

| Module | Arabic |
| --- | --- |
| `std.panic.location` | `المكتبة.انهيار.موقع` |
| `std.panic.panic_info` | `المكتبة.انهيار.معلومات_الانهيار` |

## `std.panicking`, `المكتبة.إطلاق_الانهيار`

`panic` and `assert`, and the report they print.

| Module | Arabic |
| --- | --- |
| `std.panicking.failure` | `المكتبة.إطلاق_الانهيار.فشل` |
| `std.panicking.messages` | `المكتبة.إطلاق_الانهيار.رسائل` |
| `std.panicking.runtime_check` | `المكتبة.إطلاق_الانهيار.فحص_التشغيل` |

## `std.backtrace`, `المكتبة.أثر_المكدس`

The call stack under a panic.

| Module | Arabic |
| --- | --- |
| `std.backtrace.capture` | `المكتبة.أثر_المكدس.التقاط` |

## `std.hash`, `المكتبة.تجزئة`

Hashing traits and hashers.

| Module | Arabic |
| --- | --- |
| `std.hash.random` | `المكتبة.تجزئة.عشوائية` |
| `std.hash.sip` | `المكتبة.تجزئة.سيب` |

## `std.random`, `المكتبة.عشوائية`

Random values.

## `std.iter`, `المكتبة.تكرار`

Iterators.

| Module | Arabic |
| --- | --- |
| `std.iter.adapters` | `المكتبة.تكرار.محولات` |
| `std.iter.adapters.enumerate` | `المكتبة.تكرار.محولات.ترقيم` |
| `std.iter.adapters.filter` | `المكتبة.تكرار.محولات.ترشيح` |
| `std.iter.adapters.map` | `المكتبة.تكرار.محولات.خريطة` |
| `std.iter.adapters.rev` | `المكتبة.تكرار.محولات.عكس` |
| `std.iter.adapters.take` | `المكتبة.تكرار.محولات.أخذ` |
| `std.iter.adapters.zip` | `المكتبة.تكرار.محولات.اقتران` |
| `std.iter.range` | `المكتبة.تكرار.نطاق` |
| `std.iter.traits` | `المكتبة.تكرار.سمات` |
| `std.iter.traits.accum` | `المكتبة.تكرار.سمات.تراكم` |
| `std.iter.traits.collect` | `المكتبة.تكرار.سمات.جمع` |
| `std.iter.traits.double_ended` | `المكتبة.تكرار.سمات.مزدوج_النهاية` |
| `std.iter.traits.iterator` | `المكتبة.تكرار.سمات.مكررات` |

## `std.ops`, `المكتبة.عوامل`

Operator traits, ranges and the drop trait.

| Module | Arabic |
| --- | --- |
| `std.ops.arith` | `المكتبة.عوامل.حساب` |
| `std.ops.bit` | `المكتبة.عوامل.بتات` |
| `std.ops.drop` | `المكتبة.عوامل.إسقاط` |
| `std.ops.function` | `المكتبة.عوامل.دوال` |
| `std.ops.index` | `المكتبة.عوامل.فهارس` |
| `std.ops.range` | `المكتبة.عوامل.نطاق` |

## `std.cmp`, `المكتبة.مقارنة`

Equality and ordering.

## `std.clone`, `المكتبة.استنساخ`

Copying a value on request.

## `std.default`, `المكتبة.افتراضي`

Default values.

## `std.marker`, `المكتبة.علامات`

Traits that mark types for the compiler.

## `std.mem`, `المكتبة.ذاكرة`

Sizes, layouts and reflection.

| Module | Arabic |
| --- | --- |
| `std.mem.type_info` | `المكتبة.ذاكرة.معلومات_النوع` |

## `std.alloc`, `المكتبة.تخصيص`

The allocator.

| Module | Arabic |
| --- | --- |
| `std.alloc.layout` | `المكتبة.تخصيص.تخطيط` |

## `std.future`, `المكتبة.مستقبل`

Values that come later.

| Module | Arabic |
| --- | --- |
| `std.future.into_future` | `المكتبة.مستقبل.إلى_مستقبل` |
| `std.future.pending` | `المكتبة.مستقبل.معلق` |
| `std.future.poll_fn` | `المكتبة.مستقبل.من_دالة` |
| `std.future.ready` | `المكتبة.مستقبل.جاهز` |

## `std.task`, `المكتبة.مهام`

Polling and waking tasks.

| Module | Arabic |
| --- | --- |
| `std.task.poll` | `المكتبة.مهام.استطلاع` |
| `std.task.wake` | `المكتبة.مهام.إيقاظ` |

## `std.simd`, `المكتبة.حزم`

Vectors that fill a register.

## `std.intrinsics`, `المكتبة.مضمنات`

Bit counts, byte swaps, rotations, fences and the cycle counter.

## `std.gpu`, `المكتبة.بطاقة_الرسوميات`

What a thread of a graphics card's kernel asks the card ([Threads and groups](../reference/targets.md#threads-and-groups)).

## `std.ffi`, `المكتبة.واجهة_سي`

C text and types.

| Module | Arabic |
| --- | --- |
| `std.ffi.c_str` | `المكتبة.واجهة_سي.نص_سي` |

## `std.os`, `المكتبة.نظام_التشغيل`

What only some operating systems have.

| Module | Arabic |
| --- | --- |
| `std.os.unix` | `المكتبة.نظام_التشغيل.يونكس` |
| `std.os.unix.net` | `المكتبة.نظام_التشغيل.يونكس.شبكة` |
| `std.os.unix.net.addr` | `المكتبة.نظام_التشغيل.يونكس.شبكة.عنوان` |
| `std.os.unix.net.datagram` | `المكتبة.نظام_التشغيل.يونكس.شبكة.رزمة` |
| `std.os.unix.net.listener` | `المكتبة.نظام_التشغيل.يونكس.شبكة.مستمع` |
| `std.os.unix.net.stream` | `المكتبة.نظام_التشغيل.يونكس.شبكة.مجرى` |
| `std.os.unix.net.ucred` | `المكتبة.نظام_التشغيل.يونكس.شبكة.بيانات_مرافقة` |

## `test`, `الاختبار`

Helpers for tests ([Testing](ch11-00-testing.md)).

## `proc_macro`, `المولدات`

The syntax interface of generators ([Macros](../reference/macros.md)).

| Module | Arabic |
| --- | --- |
| `proc_macro.bridge` | `المولدات.جسر` |
| `proc_macro.diagnostic` | `المولدات.تشخيص` |
| `proc_macro.quote` | `المولدات.اقتباس` |
| `proc_macro.to_tokens` | `المولدات.إلى_رموز` |
