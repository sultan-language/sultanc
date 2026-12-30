[العربية](../../ar/reference/std-coverage.md) | **English**

# Standard Library Coverage

This page lists what SultanC's standard library (`library/std/**`) provides, module by module, and
how fully each area is covered. It is a reference for programmers deciding whether std covers a
need and for contributors looking for gaps. What std leaves to packages is listed under
[Packages](#packages).

A row's status has one of three values. **Present** means the common uses of the facility are
covered by std. **Partial** means some are covered and the gaps are named.
**Missing** means std has nothing. Names are given in their English spelling; the Arabic name of
each is listed in [Arabic terminology](arabic-terminology.md).

Platform notes name what a platform lacks. The supported platforms are Linux and Android (raw
kernel calls; 64-bit, i686 and armv7), FreeBSD (the same direct-kernel provider), macOS
(libSystem), Windows (kernel32, ws2_32) and WASI preview 1. See [Targets](targets.md) and
[Platform dependencies](platform-dependencies.md).

## Module index

| Module path | Provides |
|---|---|
| `std.process.*` | spawn, wait, exit status, command builder, streaming children, arguments, `exit`, `panic` |
| `std.env.*` | environment variables, working directory, home and temp directories |
| `std.fs.*` | files, directories, metadata, permissions, links, locks, paths |
| `std.io.*` | print and read functions, readers, writers, buffering, adapters, vectored I/O |
| `std.fmt.fmt` | format strings and the format-spec mini-language |
| `std.net.*` | TCP, UDP (with multicast), Unix sockets (with socket pairs and descriptor passing), IP and socket addresses, DNS |
| `std.time.*` | clocks, instants, system times, durations |
| `std.str.*` | search, transform, builders, number and float text, language tags, bidi |
| `std.char.*` | character properties, conversions, simple case mapping |
| `std.collections.*` | maps, sets, B-trees, deque, heap, singly linked list, sorting, vector utilities |
| `std.num.*` | integer and float math, wrapping arithmetic, arithmetic with a carry, trigonometry, complex numbers |
| `std.random.*` | drawing random values from the operating system or any generator |
| `std.future.*`, `std.task.*` | futures, polling and wakers |
| `std.intrinsics` | bit counts, byte swaps, rotations, spin hint, fences, cycle counter ([Intrinsics](intrinsics.md)) |
| `std.gpu` | the threads, groups, barrier and shared memory of a graphics card ([Targets](targets.md#threads-and-groups)) |
| `std.sys.random` | OS entropy |
| `std.string.*` | UTF-8, UTF-16 and fixed-width binary integers |
| `std.hash.*` | the Hash and Hasher traits, SipHash-1-3 and RandomState |
| `std.sync.*`, `std.thread`, `std.sys.sync` | threads, scoped threads, atomics, locks, channels, barriers |
| `std.error.*` | the common error value and converters |
| `std.slice.*`, `std.num.ascii` | byte buffers, cursors, comparison; ASCII classification |
| `std.panicking`, `std.mem.type_info` | assertions, type reflection |
| `std.sys.*` | the platform layer under the modules above |

## Summary

| Area | Status | Main gaps |
|---|---|---|
| process | present | hooks that run in the child before exec |
| env | present | |
| fs | present | byte-range locks |
| path | present | |
| io | present | stdin locking |
| net | present | peer credentials |
| time | present | |
| text and strings | present | named format arguments |
| unicode | present | |
| collections | present | a doubly linked list |
| math | present | |
| encoding | present | |
| sync and threads | present | see [Concurrency](concurrency.md) |
| error | present | |

## process

| Facility | SultanC | Status |
|---|---|---|
| Spawn, wait, exit status | `std.process.child` (`spawn`, `wait`, `exit_status`) | present |
| try_wait, kill, wait with timeout | `std.process.child` (`try_wait`, `kill_child`, `wait_timeout`) on Unix; `std.process.command` children (`child_try_wait`, `child_kill`) on every OS with processes, Windows included | present |
| Builder: args, env set/remove/clear, current dir | `std.process.command` | present (WASI: no processes) |
| Child stdio inherit/null/piped, output capture | `std.process.command` (`command_output_of`, `command_status`, `stdio`); input is written through the child's stdin pipe (`child_stdin`, `child_write_stdin`), from another thread when the output is read too | present |
| Streaming pipes to a live child | `std.process.command` (`command_spawn`, `command_child`, `child_stdin` and `child_stdout` in the `std.io` reader and writer shapes, `child_write_stdin`, `child_read_stdout`, `child_close_stdin`, `child_close_streams`, `child_wait`, `child_try_wait`, `child_kill`, `child_wait_with_output`) | present. Each stream is inherit, null or piped. With no destructors, closing the input and the leftover pipes is explicit, and `wait` closes the input first. A write to a child that closed its input is EPIPE, not SIGPIPE. WASI: unsupported. |
| Process groups | `std.process.command` (`command_process_group`: a new group or an existing one, set in the child before exec) | present on Linux, Android, FreeBSD and macOS (posix_spawn with POSIX_SPAWN_SETPGROUP); Windows and WASI: unsupported |
| Signals beyond kill | `std.process.command` (`child_send_signal`, given a signal number); signals by name, process groups by id and shutdown signals are the `signal` package's | present on Linux, Android, FreeBSD and macOS; Windows: terminate for KILL (9) and TERM (15) only; WASI: unsupported |
| Arguments, exit, panic | `std.env.arguments`, `exit`, `panic` | present |

## env

| Facility | SultanC | Status |
|---|---|---|
| Read one variable | `std.env.environment` (`get_environment_variable`) | present |
| All variables | `std.env.variables` (`environment_variables`) | present |
| Set and unset own variables | `std.env.variables` (`set_environment_variable`, `remove_environment_variable`) over `std.sys.env.common`, inherited by `std.process.command` | present. One process-wide lock once a thread exists. |
| Current directory get and set | `current_directory`, `set_current_directory` | present (WASI: no chdir) |
| Home and temp dirs | `home_directory`, `temporary_directory` | present |

## fs and path

| Facility | SultanC | Status |
|---|---|---|
| Read and write whole files, copy | `std.fs.read_file`, `write_file`, `write_bytes` | present |
| Handles: open, read, write, seek, sync, close | `std.fs.handle` | present |
| Truncate, set length | `std.fs.attributes` (`truncate_file`, `file_handle_set_len`) | present |
| Metadata: type, size, mtime, exists | `std.fs.metadata`, `directory` | present |
| Set file times | `set_file_times` | present |
| Permissions read and chmod | `std.fs.permissions` | present (Windows: read-only bit; WASI: none) |
| Symlink create and read, hard link | `std.fs.links` | present |
| Canonicalize, absolute | `std.fs.canonical` | present |
| create_dir_all, remove_dir_all | `std.fs.mutation` (`create_dir_all`, `remove_tree`) | present |
| Rename, remove, mkdir, list directory | `std.fs.mutation`, `directory` | present |
| Whole-file locks | `std.fs.lock` (`file_lock`, `file_lock_shared`, `file_try_lock`, `file_try_lock_shared`, `file_unlock`; `try_lock_error.would_block` reports a lock held elsewhere) | present (flock on Linux, Android, FreeBSD and macOS; `LockFileEx` on Windows; WASI: unsupported) |
| chown, lchown, fchown | `std.fs.attributes` (`chown`, `lchown`, `fchown`; `none` keeps an id) | present on Linux, Android, FreeBSD and macOS; Windows and WASI: unsupported |
| Join, parent, file name, extension, components, normalize | `std.path` (POSIX and Windows flavors) | present |

## io

| Facility | SultanC | Status |
|---|---|---|
| print, eprint, stdin lines | `std.io.stdio.print`, `println`, `read_line` | present |
| Standard streams as reader and writer | `std.io.stdio.read_line` (`stdin`, `stdin_read`), `std.io.stdio.print` (`stdout`, `stderr`, `standard_stream_write`) | present |
| Buffered reader, BufRead | `std.io.buf_read` (`buffered_reader` over any reader; the trait `BufRead`: `fill_buf`, `buffer`, `consume`, `has_data_left`, `read_until`, `skip_until`, `read_line`, `lines`, `split`, `bytes`) | present |
| Buffered writer, line writer | `std.io.buffered.bufwriter` (`buffered_writer` and `line_writer` over any writer: `write`, `write_all`, `flush`, `into_inner`, `into_parts`; both flush when destroyed) | present |
| Cursor over bytes in memory | `std.io.cursor` (`cursor_read`, `cursor_write`, `cursor_seek`; std.io.cursor's `byte_cursor` is a `BufRead`) | present |
| Reader and Writer, copy | `std.io.read`, `writer` (`copy`, `copy_reader_to_writer`) | present |
| Adapters: take, chain, tee | `std.io.util` (`take`, `chain`, `tee_writer`, `tee_reader`) over the `std.io` reader and writer shapes; each is itself in the shape, so they nest (a buffered reader over a take of a chain) | present |
| Empty, repeat, sink | `std.io.util` (`empty`, `repeat`, `sink`, in the reader and writer shapes) | present |
| Vectored I/O | `std.io.util` (`read_vectored`, `write_all_vectored`: one buffer after another through any reader or writer) | present. No readv or writev system call yet. |

## fmt

| Facility | SultanC | Status |
|---|---|---|
| Format strings, `Display` and `Debug`, the format-spec mini-language | `std.fmt.fmt` (`format`, `format_into`, `write_fmt`, `println_fmt` and the other print forms, `fmt_arg` with a custom closure case, `formatter`) | partial. A literal format string is checked at compile time against a vector-literal argument list (count, positions, types, counts); a format string built at run time is checked at run time. No named arguments. Custom closures capture plain values only. See [Formatting](formatting.md). |

## net

| Facility | SultanC | Status |
|---|---|---|
| TCP connect, listen, accept, read, write, shutdown, options | `std.net.tcp`, `options` | present (WASI: preopened sockets only) |
| UDP bind, connect, send and receive | `std.net.udp` | present |
| UDP unconnected send_to and recv_from | `std.net.socket_names` | present |
| Local and peer addresses | `std.net.socket_names` | present |
| IP and socket addresses, DNS | `std.net.ip_addr` (parsing, text, bits and segments; private, link-local, multicast, documentation and other kinds; mapping between IPv4 and IPv6), `socket_address`, `dns`. The addresses need no operating system: they are core's, `core.net` | present. A socket address holds no IPv6 scope or flow label. |
| Timeouts | `std.net.options` (`receive_timeout_ms` and `send_timeout_ms` socket options); `std.net.tcp` (`tcp_connect_timeout`: a non-blocking connect waited on with a duration) | present |
| Non-blocking sockets, raw descriptors, pending errors | `tcp_stream_set_nonblocking`, `udp_set_nonblocking`, `unix_stream_set_nonblocking` and the listener and datagram forms; `..._raw_descriptor`; `..._take_error` (SO_ERROR) | present (WASI: unsupported) |
| Unix domain sockets: stream listener and streams, datagrams, pathname and abstract addresses | `std.os.unix.net` (`unix_listener`, `unix_stream`, `unix_datagram`, `unix_socket_addr`) over `std.os.unix.net.addr` | present on Linux, Android, FreeBSD and macOS; abstract names on Linux and Android; Windows 10 1803+: streams only; WASI: unsupported. No peer credentials. |
| Socket pairs and descriptor passing | `std.os.unix.net` (`unix_stream_pair`, `unix_datagram_pair`, `unix_send_with_fds`, `unix_recv_with_fds`, `unix_datagram_send_with_fds`, `unix_datagram_recv_with_fds`: SCM_RIGHTS, received descriptors close-on-exec, truncation reported) | present on Linux, Android, FreeBSD and macOS; Windows and WASI: unsupported |
| Polling many sockets | `poll.poller` (`poller`, `poller_register`, `poller_rearm`, `poller_wait`: one-shot readiness, reading, writing or both, over epoll on Linux and Android, kqueue on FreeBSD and macOS and `WSAPoll` on Windows) | present. WASI: unsupported. |
| UDP multicast | `std.net.udp` (`udp_join_multicast_v4`, `udp_leave_multicast_v4`, `udp_join_multicast_v6`, `udp_leave_multicast_v6`); `std.net.options` (`ipv4_multicast_ttl`, `ipv4_multicast_loop`, `ipv6_multicast_hops`, `ipv6_multicast_loop`) | present on Linux, Android, FreeBSD, macOS and Windows; WASI: unsupported |

## time

| Facility | SultanC | Status |
|---|---|---|
| Monotonic and system clock, sleep | `std.time.time` | present |
| A moment of the monotonic clock, and of the system clock | `std.time.instant` (`instant`: `now`, `elapsed`, `duration_since`, `checked_add`, `+` and `-` with a duration), `std.time.system_time` (`system_time`: the same, `unix_epoch`, and `system_time_error` where the clock went back) | present |
| Durations: arithmetic, compare | `std.time.duration`, with checked abs and divide | present |
| Float seconds | `std.time.duration_float` (`duration_seconds_f64`, `duration_from_seconds_f64`, and the `f32` forms) | present |

## text and unicode

| Facility | SultanC | Status |
|---|---|---|
| find, rfind, contains, starts and ends with | `std.str` | present |
| trim, split, join, replace, lines, repeat | `std.str.transform` | present |
| split_whitespace, splitn, replacen, strip_prefix and suffix, ASCII case | `std.str.transform` | present |
| count, char count, eq_ignore_ascii_case | `std.str` | present |
| Builder, numbers, radix, compare | `std.string.builder`, `number`, `radix`, `compare` | present |
| Float formatting and parsing | `std.num.imp.flt2dec`: `f64_to_string` (shortest round trip, with a Grisu3 fast path), `parse_f64` (exact), and `f64_digits` (digits for formatters: the shortest, all of them, or rounded, by `digits_mode`); the `f32` forms too | present |
| Locales, bidi isolation | `std.env.language`, `bidi` | present |
| Properties and case mapping | `std.char`, `std.str.case_mapping` (Unicode tables generated) | present |
| Case folding | `std.str.case_folding` (`unicode_case_fold`, `unicode_case_fold_text`, `unicode_eq_ignore_case`: full default folding, without normalization) | present |
| UTF-8 and UTF-16 | `std.string.utf8` (with an incremental decoder, `utf8_decoder`, that completes a code point cut between reads, strict or lossy with U+FFFD per maximal subpart; `utf8_lossy_text`), `utf16` | present |

## collections

| Facility | SultanC | Status |
|---|---|---|
| Hash map and set, B-tree map and set | `std.collections.hash.map`, `set`, `btree_map`, `btree_set` | present |
| Deque, binary heap | `deque`, `heap` | present |
| Sort, binary search | `std.slice` | present |
| Vector reverse, search, min and max position, rotate | `std.vec` | present |
| Removing from a vector: pop, truncate, retain, dedup, remove, swap_remove, insert, clear | the `pop` and `truncate` primitives; `std.vec` (`retain`, `dedup_by`, `remove_at`, `swap_remove`, `insert_at`, `clear_vector`) | present |
| Vector capacity: capacity, reserve, reserve_exact, with_capacity, shrink_to_fit | the `capacity` and `reserve_exact` primitives; `std.vec` (`with_capacity`, `reserve`, `shrink_to_fit`) | present. Truncate, pop to empty and clear keep the buffer. |
| Linked list | `std.collections.linked_list` (`linked_list`: singly linked, push and pop at the front, push at the back, append, reverse, search, iteration, conversion to and from vectors) | partial. No doubly linked list: it needs raw pointers. Drop a very long list with `linked_list_clear`, which runs in a loop; the plain drop recurses per node. |

## math

| Facility | SultanC | Status |
|---|---|---|
| Integer: checked and saturating ops, gcd, powers, bits | `std.num.uint_macros` | present |
| Wrapping, checked and saturating ops for every width | `std.num.int_macros` | present |
| Leading and trailing zeros, one bits, byte swap and rotations for every width, as machine instructions | `std.intrinsics` | present |
| Float bit patterns | `std.num.f64` (`f64_to_bits`, `f64_from_bits`) | present |
| Float: sqrt, exp, ln, pow, rounding, hyperbolic, inverse trigonometry | `std.num.f64`. sqrt, abs, min, max, copysign and, where the target has them, floor, ceil, trunc, round_ties_even and mul_add are single instructions (compiler float primitives). | present |
| Float: copysign, round_ties_even, mul_add | `std.num.f64` (`copysign_f64`, `round_ties_even_f64`, `mul_add_f64`, and the `f32` forms) | present |
| sin, cos, tan | `std.num.f32` (binary64 and binary32) | present |
| Adding, subtracting and multiplying with a carry, for every width | `std.num.int_macros` (`carrying_add_u64`, `borrowing_sub_u64`, `carrying_mul_u64`, `carrying_mul_add_u64` and the other types) | present |
| Complex numbers | `std.num.complex` (`complex<T>`: `+`, `-`, the negation and the conjugate for any number type, `*` and `/` for `f32` and `f64`); exp, ln, sqrt and powers are the `complex` package's | present |
| Random values | `std.random.system` (`random(..)`, `random(1..=6)`, `system_rng`) and `std.random.distribution` (the traits `Rng` and `Distribution`; ranges are drawn without bias); seeded generators are the `prng` package's | present. A target with no random source does not compile a program that draws from it. |
| OS entropy | `std.sys.random` | present |

## encoding

| Facility | SultanC | Status |
|---|---|---|
| Fixed-width integers in little- and big-endian order, read and written at an offset | `std.num.uint_macros` | present |

## hashing

| Facility | SultanC | Status |
|---|---|---|
| The Hash and Hasher traits, hashing with a builder | `std.hash.hasher` (`Hash`, `Hasher`, `BuildHasher`, `hash_with`, `hash_one`) | present |
| SipHash-1-3, the default hasher | `std.hash.sip` (`SipHasher13`) | present |
| Per-map random keys | `std.hash.random` (`RandomState`, used by the hashed maps and sets) | present |

## sync and threads

| Facility | SultanC | Status |
|---|---|---|
| Atomic integers (load, store, swap, CAS, fetch_add/and/or/xor, orderings, fence) | `std.sync.atomic`, lowered to atomic instructions on x86_64, arm64, wasm32 and LLVM and run as host atomic operations by the interpreter; English ordering constructors (`memory_ordering.seq_cst`, …) | present (multi-threaded on Linux: `sync_atomic_register_pressure`) |
| OS threads: spawn, join, join with a value, sleep, yield, current id, available parallelism | `std.thread` (`spawn`, `join`, `spawn_value`, `join_value`, `sleep`, `yield_now`, `current_id`, `join_handle_id`, `join_handle_is_finished`, `value_join_handle_is_finished`, `available_parallelism`) over `os.threads`. A finished thread drops its closure and what it captured; join releases the rest. Raw `clone` and futex on Linux and Android (every architecture), `pthread_create` and `pthread_join` there in a program linked with the C library; `thr_new` and `_umtx_op` on FreeBSD; `pthread_create` and `pthread_join` on macOS; `CreateThread` and `WaitForSingleObject` on Windows. | present; the interpreter runs each thread on a host thread. WASI: unsupported, with a clear error. |
| Waiting on an address | `std.sys.sync`: futex (Linux, Android), `_umtx_op` (FreeBSD), `__ulock_wait2` and `__ulock_wake` (macOS), `WaitOnAddress` (Windows), a single-threaded fallback (WASI) | present |
| Shared ownership | `std.sync.arc` (`arc`): the atomic count and the single drop of a closure environment that owns the boxed value | present |
| Mutual exclusion | `std.sync.nonpoison.mutex` (`mutex`: three-state futex mutex, `with_lock`, `try_lock`, `mutex_get_mut`, no poisoning because a panic aborts) and `std.sync.nonpoison.rwlock` (`rwlock`: `with_read`, `with_write`, `try_read`, `try_write`, `rwlock_get_mut`, no writer preference) | present |
| Condition variables | `std.sync.nonpoison.condvar` (`condvar`: `wait`, `wait_timeout`, `wait_while`, `wait_timeout_while`, `notify_one`, `notify_all`) | present |
| One-time and lazy initialization | `std.sync.once_lock` (`once`, `once_lock` with `get`, `get_or_init`, `set`, `get_mut`, `take`, `into_inner`; `lazy_lock` with `lazy_lock_force`, `lazy_lock_get`) | present |
| Channels | `std.sync.mpmc.list`: unbounded and bounded, `send`, `try_send`, `recv`, `try_recv`, `recv_timeout`, disconnection errors both ways; a bound of 0 holds one value (no rendezvous) | present |
| Data-race freedom | the auto traits `Send`, `Sync` and `Detached` ([Traits](traits.md#send-sync-and-detached)): a sent closure captures only `Send` values and holds no borrow; writable module variables are reached only inside `unsafe` | complete |
| Scoped threads | `std.thread` (`scope`, `thread_scope`, `scoped_handle` with `join` and `is_finished`): threads that may borrow from the caller and are joined before the scope returns | present |
| Barriers | `std.sync.barrier` (`barrier`, `barrier_wait`, `barrier_is_leader`) | present |
| Thread-locals | `@@thread_local` and `std.thread.local` (`local_key`: `with_value`, `with_borrow`, `with_borrow_mut`, `try_with_value`, `set`, `replace`, `take`, `get`) and thread-local variables, destroyed when a spawned thread ends | present |

## futures and tasks

| Facility | SultanC | Status |
|---|---|---|
| A value that comes later | `std.future.future` (the traits `Future`, with `poll`, and `IntoFuture`), `std.future.ready`, `pending`, `poll_fn` | present |
| The answer of a poll | `std.task.poll` (`poll.ready`, `poll.pending`, `map`, `map_ok`, `map_err`) | present |
| Waking a task | `std.task.wake` (`waker`, `context`, `raw_waker` and its table), `std.task.wake` (`Wake`, `waker_from_arc`, `waker_fn`) | present |
| Running futures | none: an executor is a package's. The `async` package's tasks have stacks of their own and do not poll futures | missing |

## error

| Facility | SultanC | Status |
|---|---|---|
| Common error value, cause chains, context, propagation | `std.error` (`Error`, `?`, `with_context`, `panic`), with converters for typed std errors including `command_error` and `fmt_error` | present |

## Supporting modules

| Module | Provides |
|---|---|
| `std.vec`, `cursor`, `range`, `compare` | a growable byte buffer, a reading cursor with fixed-width integer reads, checked ranges and copies, equality, ordering, prefix and suffix tests and search |
| `std.num.ascii` | ASCII digit, hex, letter and separator classification |
| `std.panicking` | `assert` and `assert_with_message`: assertions that stay active in every build mode and stop the program like `panic` |
| `std.backtrace.*` | the backtrace under a panic's report, chosen by `SULTANC_BACKTRACE`: `capture_backtrace`, `backtrace_frame`, `backtrace_style` ([Errors](errors.md#backtraces)) |
| `std.mem.type_info` | size, alignment, field count and constructor count of a type, and a compile-time failure |
| `std.sys.*` | the platform layer: allocation, files, sockets, clocks, entropy, threads, wait-address, virtual memory |

## Packages

std holds what the language's own standard library holds. The rest is published as packages in
the Supax index, each at version 0.1.2, and a program names the ones it uses under
`[dependencies]` in its `Supax.toml` ([Dependencies](../book/ch14-01-dependencies.md)). A package
is imported by its own name: `import json.parse;` (Arabic: `استورد جسون.تحليل;`).

| Package | Arabic name | Provides | Depends on |
|---|---|---|---|
| `arabic` | `عربي` | Arabic text: letters, diacritics and normalization |  |
| `archive` | `أرشيف` | tar, zip and ar archives | `checksum`, `compression` |
| `async` | `غير_متزامن` | An asynchronous runtime with network I/O | `poll` |
| `bigint` | `أعداد_كبيرة` | Arbitrary-precision integers |  |
| `bitset` | `مجموعة_بتات` | A fixed-size set of bits |  |
| `cancellation` | `إلغاء` | Cancellation tokens and deadlines |  |
| `checksum` | `مجاميع_تحقق` | CRC-32, Adler-32 and other checksums |  |
| `cli` | `سطر_الأوامر` | Command-line argument parsing |  |
| `complex` | `مركب` | The elementary functions of std's complex numbers |  |
| `compression` | `ضغط` | DEFLATE, gzip, bzip2, LZ4, LZMA, XZ and Zstandard | `checksum`, `crypto`, `data_encoding`, `xxhash` |
| `crypto` | `تشفير` | Hashes, ciphers, signatures and key exchange | `bigint`, `data_encoding` |
| `csv` | `سي_اس_في` | CSV reading and writing |  |
| `data_encoding` | `ترميز_البيانات` | Base32, base64, hex, PEM, DER, CBOR, MessagePack and varints, and stream codecs | `datetime` |
| `datetime` | `تاريخ_ووقت` | Calendar dates, time zones and duration text |  |
| `decimal` | `أعداد_عشرية` | Arbitrary-precision decimal numbers | `bigint` |
| `fnv` | `فنڤ` | The FNV-1a hash and a text-keyed index map |  |
| `fuzz` | `فز` | Structured fuzzing input |  |
| `hashbrown` | `جداول_التجزئة` | The hash tables behind `std.collections.hash` |  |
| `http` | `ويب` | HTTP/1.1 and HTTP/2 clients and servers, and WebSocket | `async`, `cancellation`, `crypto`, `data_encoding`, `datetime`, `json`, `poll`, `signal`, `tls`, `uri` |
| `json` | `جسون` | JSON values, parsing and writing | `fnv` |
| `log` | `سجلات` | Structured logs, tracing and metrics | `datetime`, `json` |
| `memory_map` | `ربط_الذاكرة` | Memory pages mapped from the operating system |  |
| `messages` | `رسائل` | Translated message catalogs |  |
| `mime` | `أنواع_وسائط` | Media types |  |
| `notify` | `مراقبة_الملفات` | File system change notification | `fnv`, `walkdir` |
| `num_integer` | `أعداد_صحيحة` | Divisors, factorials and modular arithmetic of integers |  |
| `poll` | `استطلاع` | I/O readiness polling |  |
| `prng` | `مولد_عشوائي` | Seeded pseudo-random number generators |  |
| `proptest` | `اختبار_الخصائص` | Property-based testing | `prng` |
| `regex` | `تعبيرات_نمطية` | Regular expressions matched in linear time |  |
| `semver` | `إصدار_دلالي` | Semantic versions and version requirements |  |
| `signal` | `إشارات` | Process signals by name, process groups and shutdown signals |  |
| `statistics` | `إحصاء` | Mean, variance and other statistics of samples |  |
| `tee` | `تفريع` | Copying what is read or written to a second place |  |
| `tempfile` | `ملفات_مؤقتة` | Temporary files and directories |  |
| `tls` | `تي_إل_إس` | TLS 1.3 clients and servers, and X.509 | `crypto`, `data_encoding` |
| `toml` | `تومل` | TOML parsing and writing |  |
| `unicode_bidi` | `ثنائية_اتجاه_يونيكود` | The Unicode Bidirectional Algorithm |  |
| `unicode_ident` | `معرفات_يونيكود` | The characters of identifiers in programming languages |  |
| `unicode_linebreak` | `فصل_أسطر_يونيكود` | Where a line of text may end |  |
| `unicode_normalization` | `تطبيع_يونيكود` | The Unicode normalization forms |  |
| `unicode_properties` | `خصائص_يونيكود` | General category, script, joining and mirroring of characters |  |
| `unicode_segmentation` | `تقطيع_يونيكود` | The boundaries of characters, words and sentences |  |
| `uri` | `عنوان_موحد` | URI parsing and percent-encoding |  |
| `uuid` | `معرف_فريد` | UUIDs |  |
| `wait_group` | `مجموعة_انتظار` | Waiting for a group of threads |  |
| `walkdir` | `تجوال_المجلدات` | Recursive directory walking |  |
| `xml` | `إكس_إم_إل` | XML reading and documents |  |
| `xxhash` | `إكس_إكس_إتش` | The XXH32 and XXH64 hashes |  |
| `yaml` | `يامل` | YAML parsing and writing |  |

## Language features std relies on

Several std modules build on language features with their own rules.

- Numeric conversion: `as` converts between floats and integers, saturating out-of-range values
  ([Type system](type-system.md), "Numeric casts"). The bit patterns are `std.num.f64`'s
  `f64_to_bits` and `f64_from_bits`, on which float text and float seconds are built.
- Wrapping arithmetic: non-trapping intrinsics on every backend and `std.num.int_macros`.
- Process-wide state: a writable global that is not a scalar is usable in an unsafe scope.
  `std.sys.env.common` uses it.
- Vector removal and capacity: the `pop`, `truncate`, `capacity`
  and `reserve_exact` primitives ([Ownership](ownership.md), "Pop and truncate" and
  "Capacity"), on which `std.vec` builds retain, dedup, remove, swap_remove, insert,
  clear, with_capacity, reserve and shrink_to_fit. An emptied vector keeps its buffer.

## Limitations

- Closures capture plain values only, so a custom `std.fmt` formatter cannot borrow a value that
  owns text or vectors. Implement `Display` for the type of such a value.
- The modules that the compiler itself imports (`std.num.uint_macros`, `std.time.duration`,
  `std.sys.env`, …) are built by the C Stage0 bootstrap compiler. Their companions
  (`std.time.duration_float`, `std.sys.env.common`, `std.vec`) are separate modules for
  that reason.
- std does not have these yet:
  - methods of `option` and `result` (`map`, `and_then`, `unwrap_or` and the rest: `match` and `?` take
    their place);
  - conversion traits (from, into and their fallible forms, a view as another type), the compound
    assignment traits and `Deref`;
  - single-threaded shared ownership, weak references, and cells that change through a shared reference;
  - a borrowed-or-owned value, a value of any type with its type's identity, uninitialized storage and
    values that are never destroyed;
  - integer types that wrap, saturate or exclude zero;
  - the iterator adapters beyond `map`, `filter`, `enumerate`, `zip`, `take` and `rev` (chain, skip,
    take while, flat map, peekable, step by, scan, cycle, …) and collecting into anything but a vector;
  - chunks and windows of slices; entries, iterators and ranges of maps and sets;
  - `Read`, `Write` and `Seek` as traits, open options, a directory builder, C strings and operating
    system strings;
  - parking a thread, thread names, and catching a panic (a panic ends the program).
- The gaps in the status tables above (byte-range locks, a doubly linked list, named format
  arguments and the rest) are not implemented.

## See also

- [Concurrency](concurrency.md): the `std.sync` and `std.thread` design.
- [Formatting](formatting.md): `std.fmt`.
- [Errors](errors.md): `std.error`.
- [Targets](targets.md) and [Platform dependencies](platform-dependencies.md): per-platform support.
