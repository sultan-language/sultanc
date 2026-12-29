[العربية](../../ar/reference/concurrency.md) | **English**

# Concurrency

SultanC provides OS threads, atomics, shared ownership, locks and channels in `std.thread`,
`std.sync` and `std.thread`, over a thin OS layer (thread start and an address-based wait and wake).
The design follows SultanC's ownership system and its auto traits (`Send`, `Sync`, `Detached`), and runs no user destructors.
This page describes each primitive, the OS layer
underneath, the compile-time check on what a thread may capture, and the current limits. It is
written for programmers who share data between threads and for those who work on `std.sync`.

## Modules

| Module | Contents |
|---|---|
| `std.sync.atomic` | atomic integers and memory orderings |
| `std.thread.functions` | `spawn`, `join`, values from threads, sleep, yield |
| `std.sys.sync` | sleep while a 32-bit cell holds a value; wake one or all |
| `std.sync.arc` | shared ownership with an atomic count |
| `std.sync.nonpoison.mutex` | three-state futex mutex, closure-scoped |
| `std.sync.nonpoison.rwlock` | readers or one writer |
| `std.sync.nonpoison.condvar` | wait and notify on a sequence word |
| `std.sync.once_lock` | one-time initialization |
| `std.sync.mpmc.list` | unbounded and bounded channels |
| `poll.poller` (package `poll`) | one-shot readiness polling of many non-blocking descriptors |

## A first program

A counter behind a mutex, shared through an `Arc`, incremented by four threads. Each thread owns
a clone of the `Arc`; the lock is held only inside the closure given to `with_lock`.

```sultan
import std.sync;
import std.sync.nonpoison.mutex;
import std.thread.join_handle;
import std.thread.functions;
import std.fmt.rt;
import std.fmt;

def bump(v: &mutable i64): unit { *v := *v + 1; }
def read(v: &mutable i64): i64 { return *v; }

def add_thousand(m: &arc<mutex<i64>>): unit {
    let i: mutable i64 = 0;
    while (i < 1000) {
        with_lock(arc_get(m), fn(v: &mutable i64): unit -> bump(v));
        i := i + 1;
    }
}

def main(): i32 {
    let counter: arc<mutex<i64>> = arc_new(mutex_new(0 as i64));
    let handles: mutable vector join_handle = [];
    let t: mutable i32 = 0;
    while (t < 4) {
        let mine: arc<mutex<i64>> = arc_clone(&counter);
        match spawn(fn(): unit -> add_thousand(&mine)) with
        | result.ok(h) -> { append(handles, h); }
        | result.err(_) -> { return 1; };
        t := t + 1;
    }
    let j: mutable uint = 0;
    while (j < (length(handles) as uint)) {
        join(&mutable handles[j]);
        j := j + 1;
    }
    let total: i64 = with_lock(arc_get(&counter), fn(v: &mutable i64): i64 -> read(v));
    let r: result uint, fmt_error = println_fmt("total = {}", [fmt_arg.i64(total)]);
    return 0;
}
```

The program prints the total, 4000.

## Atomics

`std.sync.atomic` provides atomic integers (`atomic_u64`, `atomic_u32`,
`atomic_usize`) with load, store, swap, compare-exchange, fetch-add and a memory
fence. `atomic_u64` also has fetch-and and fetch-or, and has pointer forms that take a `*mutable`
cell. The memory orderings are:

| English | Arabic |
|---|---|
| `memory_ordering.relaxed` | `ترتيب_ذاكرة.مسترخ` |
| `memory_ordering.release` | `ترتيب_ذاكرة.إطلاق` |
| `memory_ordering.acquire` | `ترتيب_ذاكرة.اكتساب` |
| `memory_ordering.acq_rel` | `ترتيب_ذاكرة.اكتساب_وإطلاق` |
| `memory_ordering.seq_cst` | `ترتيب_ذاكرة.تسلسلي` |

The operations are compiler intrinsics: `بدائي_ذري_حمل`, `بدائي_ذري_خزن`, `بدائي_ذري_تبديل`,
`بدائي_ذري_قارن_وبدل`, `بدائي_ذري_جلب_جمع`, the bitwise `بدائي_ذري_جلب_و`, `بدائي_ذري_جلب_أو` and
`بدائي_ذري_جلب_أو_حصري` (fetch-xor), and `بدائي_سياج_ذاكرة` (fence). Unlike every other operation,
they read and write the integer that a shared reference refers to. This is the one sound point of
interior mutability. The frontend accepts a shared `&` to a
32-bit, 64-bit or pointer-sized integer as the first operand.

Each intrinsic takes its memory ordering as a constant operand, as an LLVM atomic instruction carries
its ordering (LangRef, "Atomic Memory Ordering Constraints"). The orderings are LLVM's: `relaxed` is
LLVM's `monotonic`, then `acquire`, `release`, `acq_rel` and `seq_cst`. The `std.sync.atomic`
functions take a `memory_ordering` value and choose the intrinsic call for it, so every call reaches
the backend with a constant ordering. An operand that is not a constant is given `seq_cst`, which is
always sound (`compiler/sultanc_codegen_ssa/src/selection/atomic_ordering.sn`).

Not every operation takes every ordering:

| Operation | Allowed orderings |
|---|---|
| load | `relaxed`, `acquire`, `seq_cst` |
| store | `relaxed`, `release`, `seq_cst` |
| swap, fetch-add, fetch-and, fetch-or, fetch-xor | all five |
| compare-exchange, success | all five |
| compare-exchange, failure | `relaxed`, `acquire`, `seq_cst`, and no stronger than the success ordering's load part (`release` gives `relaxed`, `acq_rel` gives `acquire`) |
| fence | `acquire`, `release`, `acq_rel`, `seq_cst` |

The compare-exchange functions come in two forms: `atomic_u64_compare_exchange_with(cell, expected,
new, success, failure)` (`قارن_وبدّل_بترتيبين_ط64`), with the two orderings apart, and
`atomic_u64_compare_exchange(cell, expected, new, ordering)`, whose failure ordering is the strongest
the success ordering allows (`strongest_failure_ordering`, `أقوى_ترتيب_فشل`). The same pair exists for
`atomic_u32` and `atomic_usize`. Every compare-exchange returns the old value.

A `std.sync.atomic` function given an ordering its operation cannot have panics, since the ordering is
a run-time value: "there is no such thing as a release load", an acquire store, a relaxed fence, a
release failure ordering, or "a failure ordering cannot be stronger than its success ordering". A
constant ordering an intrinsic cannot have is a compile-time error in the standard library, the only
code that calls the intrinsics: `SULTANC-TYPE-MISMATCH` with the reason `type.invalid-atomic-ordering`
(`compiler/sultanc_runtime/src/policies/atomic_ordering.sn`, checked in `compiler/sultanc_typeck/src/semantic_pipeline.sn`).

Each backend emits what the ordering needs, as LLVM's code generators do:

| Backend | Lowering |
|---|---|
| x86-64 (native) | every load is a plain `MOV` (x86 loads are already acquire); a `relaxed` or `release` store is a plain `MOV`, a `seq_cst` store `XCHG`; read-modify-writes are `LOCK XADD`, `XCHG` or a `LOCK CMPXCHG` loop (and/or/xor), and compare-exchange `LOCK CMPXCHG`, whatever the ordering; a `seq_cst` fence is `MFENCE`, and the other fences emit nothing |
| ARM64 (native) | a `relaxed` load or store is `LDR` / `STR`, a stronger one `LDAR` / `STLR`; read-modify-writes and compare-exchange take the acquire and release halves their ordering has: on Darwin the ARMv8.1 LSE forms (`LDADD`, `LDADDA`, `LDADDL`, `LDADDAL`, and the same for `SWP`, `LDCLR`, `LDSET`, `LDEOR` and `CAS`), elsewhere an exclusive pair (`LDXR` or `LDAXR` with `STXR` or `STLXR`); a compare-exchange uses its success ordering merged with its failure ordering; an `acquire` fence is `DMB ISHLD`, the others `DMB ISH` |
| wasm32 | plain linear-memory loads and stores: a wasm32 module runs one thread (WASI threads are not used); `fence` is a no-op |
| LLVM | `load atomic`, `store atomic`, `atomicrmw`, `cmpxchg` (with its success and failure orderings) and `fence`, each with the requested ordering |
| interpreter | the host's atomic operations, sequentially consistent, which is the strongest ordering and so correct for every requested one (`compiler/sultanc_interpreter/src/memory/host.sn`) |

Tests: `library/coretests/tests/{en,ar}/sync/atomic_orderings.sn` (every operation at every allowed ordering),
`atomic_release_acquire_threads.sn` (message passing between threads with a release store and an
acquire load) and `atomic_release_load_panics.sn`.

## OS threads

`std.thread` provides:

| English | Arabic | Meaning |
|---|---|---|
| `spawn` | `أطلق` | move a closure to a new thread, return a join handle |
| `join` | `انضم` | wait for the thread to finish |
| `spawn_value`, `join_value` | `أطلق_بقيمة`, `انضم_بقيمة` | a thread whose closure returns a value, which `join_value` answers as an `option` |
| `sleep` | `نم` | sleep the current thread (seconds and nanoseconds) |
| `yield_now` | `تنازل` | give up the rest of the time slice |
| `current_id`, `join_handle_id` | `معرف_الخيط_الحالي`, `معرف_المقبض` | the OS thread id |
| `join_handle_is_finished`, `value_join_handle_is_finished` | `هل_انتهى_خيط_المقبض`, `هل_انتهى_خيط_المقبض_بقيمة` | whether the thread's closure has returned, so a join will not wait for it |
| `available_parallelism` | `عدد_المعالجات_المتاحة` | the number of processors the program may use |

`spawn` returns a `result` whose error is the platform's failure to start a thread. Its closure is
`fn(): unit + Send + Detached + FnOnce` (`دالة(): فراغ + إرسال + مستقل + قابل_للاستدعاء_مرة`), and
`spawn_value<T: Send + Detached>`'s `fn(): T + Send + Detached + FnOnce`: what it captures may move to
another thread and holds no borrow ([Data-race freedom](#data-race-freedom-send-sync-and-detached)), and
the thread calls it once, so any closure fits ([Closures](../book/ch10-03-closures.md#fn-fnmut-and-fnonce)).
A closure written there takes its captures by value.

Every handle shares a finished flag with its thread (an atomic behind an `Arc`). The thread sets it
with release order once its closure has returned and been dropped, so a handle that reads it set
(acquire order) also sees what the closure wrote; the thread may still be ending, and it is still
joined to reclaim its stack.

### Platform support

`std.sys.thread` has one guarded branch per OS. Each OS starts a thread with the mechanism its own
runtime uses.

| OS | Start | Join |
|---|---|---|
| Linux, Android (every architecture) | `clone` onto a stack std maps, on raw system calls with no libc | futex wait on the tid cell the kernel clears at exit |
| Linux, Android, a program linked with the C library | `pthread_create` onto the same stack | `pthread_join` |
| FreeBSD | `thr_new` onto a stack std maps | `_umtx_op` wait on `thr_exit`'s state word |
| macOS | `pthread_create` | `pthread_join` |
| Windows | `CreateThread` | `WaitForSingleObject`, `GetExitCodeThread`, `CloseHandle` |
| WASI, freestanding | not supported: `spawn` returns an error | |

### The Linux thread layer

The Linux layer (`library/std/src/sys/thread/unix/linux.sn`) starts a thread the way musl's
thread start does. A thread gets a 2 MiB `mmap`'d stack with a `PROT_NONE` guard page, and a
`clone` with `CLONE_VM|FS|FILES|SIGHAND|THREAD|SYSVSEM|PARENT_SETTID|CHILD_CLEARTID`. The clone is
the compiler intrinsic `بدائي_استنسخ_خيط_نواة`: its child runs the closure on the new stack and
exits the thread. `join` waits on the tid cell that the kernel clears when the thread exits.

Two details differ between architectures. The tid cell goes into both of clone's last two argument
slots, because they are (child_tid, tls) on x86_64 and (tls, child_tid) on the asm-generic
architectures (aarch64, riscv64, loongarch64); the tls slot is ignored without `CLONE_SETTLS`.
`join` tests the whole word, because on big-endian machines (s390x, sparc64) the kernel's 32-bit
tid sits in the high half.

The stack mapping is shared with the FreeBSD layer: `mmap`, `mprotect` and `munmap` take the same
arguments there, and the flags come from the selected kernel's UAPI.

### Threads and the C library

C code keeps state for each thread: `errno`, the locale of the number conversions, `_Thread_local` objects of its
libraries. The C library makes that state for the threads it starts itself, and `clone` alone does not. So where a
program (or a shared library) is linked with the C library on Linux and Android, because it imports a `.c` file, names
`link "c"` or is built with `-l c`, `std.thread` starts its threads with `pthread_create`
(`library/std/src/sys/thread/unix/c_library.sn`). The stack is the one std maps, so the thread keeps its allocation
cache. std names no C symbol: the compiler turns five of its functions into calls of the C library's
(`compiler/sultanc_msir_transform/src/lowering/c_threads.sn`). An interpreted program's threads are the interpreter's.

A thread C code starts may call back a function defined `@@c_abi`, which may allocate. A program that defines one starts
with the allocator's lock on; other programs turn it on at their first `spawn`.

On FreeBSD threads are always `thr_new`'s, without the C library's own state.

### Ownership of the closure

A thread owns its closure: the closure is moved into the thread and runs once. It goes into a heap
cell that the thread's entry closure owns. The entry swaps the closure out, runs it and drops it
when it returns, so whatever the closure captured (an `Arc` clone, a channel's sender) is released
when the thread finishes, not when or whether it is joined. `join` returns the entry closure's last
reference, rebuilt from its address with `بدائي_دالة_من_عنوان`, which frees the entry and its cell.
A detached thread leaks only the entry (two small blocks).

### Results and panics

A closure given to `spawn` returns no value through `join`; `spawn_value` and `join_value` hand
a value back through shared state. A `panic` in any thread ends the whole process
(panic=abort), so `join` never observes a thread error and no lock can be poisoned.

## Waiting and waking

`std.sys.sync` is the one blocking primitive that every `std.sync` type is built on.

| Call | Meaning |
|---|---|
| `wait_on_address(&atomic_u32, expected, timeout)` | sleep while the cell holds `expected`; answers `false` only when the relative timeout (nanoseconds, or none) passed |
| `wake_by_address_single`, `wake_by_address_all` | wake one or every sleeper on the cell |
| `wait_on_cell`, `wake_one_on_cell` | the same on a bare 32-bit cell, such as a scalar module variable used as a lock word |
| `wait_on_address_supported` | whether the target has a blocking wait |

The check of the value and the sleep are one kernel step, so a wake between a caller's load and
its wait is never lost. A wait may return spuriously, so callers loop on their condition.

| OS | Wait | Wake | Notes |
|---|---|---|---|
| Linux, Android | `futex(FUTEX_WAIT_PRIVATE)` | `futex(FUTEX_WAKE_PRIVATE)` | timed waits use `futex_time64` on i686 and armv7 (`مستقبل_بمهلة`), so the timespec is 64-bit everywhere; ETIMEDOUT is 110 (mips 145, sparc 60) |
| FreeBSD | `_umtx_op(UMTX_OP_WAIT_UINT_PRIVATE)` | `_umtx_op(UMTX_OP_WAKE_PRIVATE)` | the timeout is a relative `struct timespec` in `uaddr2` (`مستقبل_بمهلة_بي_إس_دي`) |
| macOS | `__ulock_wait2(UL_COMPARE_AND_WAIT \| ULF_NO_ERRNO)` | `__ulock_wake` (`ULF_WAKE_ALL`) | the private ulock calls, because `os_sync_wait_on_address` (macOS 14.4+) is not in the 11.3 SDK. Imported from libSystem and checked by `tools/audit/macos_imports_audit.py` |
| Windows | `WaitOnAddress` | `WakeByAddressSingle` / `WakeByAddressAll` | `api-ms-win-core-synch-l1-2-0.dll`, the synchronization API set; ERROR_TIMEOUT is the timeout |
| WASI, freestanding | returns at once (a timed wait reports the timeout) | nothing | one thread: nobody could change the cell |

The kernel calls carry memory contracts (`توقيع_عملية_نواة_لينكس`: the 4-byte cell, the 16-byte
timespec), as does every std kernel call that takes a pointer.

## Shared ownership: Arc

`arc<T>` is one heap value, any number of handles, an atomic
reference count, and the value dropped exactly once with the last handle.

SultanC runs no user destructors, so the count and the drop belong to a closure environment. A
handle holds one closure whose environment owns the boxed value (a move capture). The
environment's reference count is the strong count: closures count atomically (`LOCK XADD`,
`LDADDAL`, LLVM `atomicrmw`), copying a handle adds a reference, dropping one removes it, and the
environment's destructor drops the box with the last reference. The closure answers the boxed
value's address.

| English | Arabic | Meaning |
|---|---|---|
| `arc_new` | `أنشئ_مشترك` | box a value behind a new handle |
| `arc_clone` | `استنسخ_مشترك` | another handle to the same value; copying a handle is the same clone, as closures are copyable values |
| `arc_get` | `اقرأ_مشترك` | a shared reference to the value |
| `arc_strong_count` | `عدد_مراجع_مشترك` | the number of handles; reads the environment's count slot |
| `arc_ptr_eq` | `هل_المشترك_نفسه` | whether two handles share one value |
| `arc_as_ptr` | `مؤشر_مشترك` | the value's address |

The value is reached only through a shared reference. Mutation across threads goes through a
mutex, an rwlock or an atomic inside the `Arc`. The interpreter counts no closure references, so
an `Arc` there is never freed and `arc_strong_count` is unavailable (the closure-address
intrinsics are refused).

## Mutex

`mutex<T>` is a futex mutex (after Ulrich Drepper's "Futexes Are Tricky"). The state is 0 unlocked, 1 locked, or 2 locked with waiters. An uncontended
lock is one compare-exchange and an uncontended unlock one swap, with no system call. A contended
lock spins 100 rounds, marks the state 2 and sleeps; an unlock that finds 2 wakes one sleeper.

The value is reached only inside a closure that runs with the lock held:
`with_lock(&m, fn(&mutable T): R + FnOnce): R`, or `try_lock`, which answers
`none` when another thread holds the lock. The closure is called once, so it may change what it
captures and move it out; the same holds for the closures given to an `rwlock`, a `once`, a
`once_lock` and a thread-local value, and a condition a condition variable waits on is `FnMut`. The lock is scoped to a call because
SultanC runs nothing at scope exit: the unlock cannot be forgotten and no reference to the value
outlives the lock. `mutex_is_locked` reports the state. `mutex_get_mut(&mutable m)` lends the value
through a mutable borrow of the mutex itself, without locking: while the mutex is borrowed so, no other
thread can reach it.

There is no poisoning, because a panic ends the process. A mutex moves but is never copied (a
never-allocated vector marker makes it an owned value), and it is shared through an `Arc`
(`arc<mutex<T>>`).

## RwLock

`rwlock<T>` is one futex word: 0 when free, n for n readers, or `0xFFFFFFFF`
for a writer. Access is through `with_read` and `with_write`, or `try_read` and `try_write`, which
answer `none` instead of waiting when a writer (for `try_read`) or anyone (for `try_write`) holds the
lock. `rwlock_get_mut` lends the value through a mutable borrow of the lock, as `mutex_get_mut` does.
There is no writer preference, so a steady stream of readers can delay a writer.

## Condvar

`condvar` is a futex condition variable: a 32-bit sequence number. `condvar_wait(&c, &m)`
reads the number, releases the mutex, sleeps while the number is unchanged and
takes the mutex again. A notify increments the number and wakes one sleeper (`condvar_notify_one`) or all
(`condvar_notify_all`).

A wait is called with the mutex held, inside the closure of `with_lock` on the same mutex. The
closure's reference to the value stays valid, because the lock is held again when the wait
returns. `condvar_wait_timeout` answers whether the wait timed out;
`condvar_wait_while` loops on a condition over the guarded value, and
`condvar_wait_timeout_while` does so for at most a duration in all, measured on the monotonic clock so
that a spurious wake does not restart it; it answers `true` when the time ran out with the condition
still holding.

## Once and OnceLock

`once` is a futex state word: 0 incomplete, 1 running, 2 running with sleepers, 3
complete. `call_once` runs its closure exactly once however many threads race, and the
others sleep until it completes. A completed `Once` costs one acquire load.

`once_lock<T>` stores its value in a vector of at most one element behind an
`Arc`. An element is a place, so `once_lock_get` and
`once_lock_get_or_init` lend it in place, and the vector never grows after the one append, so its
address stays put. `once_lock_set` refuses a second value. Through a mutable borrow of the cell,
`once_lock_get_mut` lends the value and `once_lock_take` takes it out and leaves the cell empty, to be
set again; `once_lock_into_inner` consumes the cell and answers its value.

`lazy_lock<T>` is a value made on first use: a `once_lock<T>` and the `fn(): T + Send` that makes the
value. `lazy_lock_force` answers the value, running the maker under the cell's `Once` the first time;
racing threads wait for that one value, and every later read is one acquire load. `lazy_lock_get`
answers the value only if it has been made.

## Channels

`channel<T>()` and `sync_channel<T>(bound)` return both ends
(`channel_ends`), which a pattern takes apart:
`| { المرسل: tx, المستلم: rx } -> …` (the two fields keep their Arabic names). English code borrows them by
name with `channel_ends_sender(&ends)` and `channel_ends_receiver(&ends)` (`مرسل_الطرفين`, `مستلم_الطرفين`), as
`send(channel_ends_sender(&ends), x)`: a record field has one name, and these accessors stand for the English one.
`channel_receiver` and `sender_for` make the ends one at a time, owned. A channel has many senders (`sender_clone`) and one
receiver, and delivers in FIFO order per sender.

| Operation | English | Arabic |
|---|---|---|
| Send, waiting for room in a bounded channel | `send` | `أرسل` |
| Send without waiting | `try_send` | `حاول_الإرسال` |
| Receive, waiting | `recv` | `استقبل` |
| Receive without waiting | `try_recv` | `حاول_الاستقبال` |
| Receive with a timeout | `recv_timeout` | `استقبل_بمهلة` |
| Drop an end explicitly | `drop_sender`, `drop_receiver` | `أسقط_مرسل`, `أسقط_مستلم` |

`send` hands the value back as the error once the receiver is gone. `try_send` reports `full` or
`disconnected`, with the value. `recv` fails once every sender is gone and nothing
is queued. `try_recv` and `recv_timeout` report empty, timeout or disconnected, using the error
types `try_recv_error`, `recv_timeout_error`, `recv_error` and
`try_send_error`.

### Implementation

The shared state sits behind an `Arc`. It is a queue of two vectors: values are appended to an
inbox and popped from an outbox that is refilled from the inbox, so every value is moved and never
copied. The queue is guarded by the three-state lock and accompanied by two futex sequence words,
"a value is available" and "a slot is free".

### Disconnection without destructors

The channel counts its ends with two shared tokens (`Arc`s). Each token is held by the shared
state and by every sender (or the receiver), so the number of live senders is the sender token's
strong count minus the state's own. An end passed to `drop_sender` or `drop_receiver` is dropped there
and the other side is woken at once. An end dropped implicitly, by a thread that finishes or a
scope that ends, is noticed by a waiting thread within a few milliseconds, because the waiter
re-checks the counts between bounded sleeps (1 ms doubling to 32 ms). Ends are not copyable, so a
spawned closure moves the end it captures.

A bound of 0 holds one value: a rendezvous channel, where a send waits for a receive, is not implemented.

## Data-race freedom: Send, Sync and Detached

Three auto traits of core say what a value may do across threads ([Traits](traits.md#send-sync-and-detached)):
`Send` (`إرسال`), a value may move to another thread; `Sync` (`تزامن`), it may be read through shared
references from several threads at once; `Detached` (`مستقل`), it holds no borrow. A type holds each
through its structure: numbers and text hold all three, a raw pointer only `Detached`, `&T` and `[] T`
are `Send` and `Sync` when `T` is `Sync`, aggregates when every member is, and a function type holds
what it names (`fn(): unit + Send`). A spawned closure is `Send` and `Detached`, so it captures no raw
pointer (`SULTANC-THREAD-NOT-SEND`), no shared reference to a type that is not `Sync`
(`SULTANC-THREAD-NOT-SYNC`) and no reference or view (`SULTANC-THREAD-BORROW-CAPTURE`). A closure
literal converts where `+ Send` is expected when every value it captures holds the trait, a named
function always; any other function value holds only what its type names, so a closure passed through
a variable is checked through its type, and so is a closure it captures.

A type that holds a raw pointer is neither `Send` nor `Sync` until its author vouches for it:

```sultan
struct raw_buffer { data: *mutable u8, size: uint }
unsafe impl Send for raw_buffer { }
```

std does so for `arc<T>` (`Send` and `Sync` when `T: Send + Sync`), `mutex<T>`, `rwlock<T>`,
`once_lock<T>` and the channel ends. The `unsafe` exception at a spawn of the old spawn capture check is
replaced by such an impl, which states the promise once, where the type is declared. The closure-address
intrinsics (`بدائي_عنوان_دالة`, `بدائي_مدخل_سي_لدالة`, `بدائي_دالة_من_عنوان`), through which std hands a
closure to the OS, forget its type and are unsafe operations: std's thread code calls them inside `unsafe`
and states `Send` and `Detached` in its public signatures. A boxed `dyn` value is `Detached`, and
`box dyn Job + Send` is `Send`.

Everything the old check rejected is still rejected, and its gaps are closed. The old check is removed:
a writable module variable used in a spawned closure's body is rejected as any other use of one
(`SULTANC-SAFETY-MUTABLE-GLOBAL`, below).

### Writable module variables

Any thread may reach a writable module variable (`let x: mutable T` at module level) through any call.
A read or write of one outside `unsafe` (`خطر`) is reported where it is written, also when a spawned
closure reaches it through a call, as the error `SULTANC-SAFETY-MUTABLE-GLOBAL`. Its machine-applicable
fix wraps the statement in `unsafe { ... }`. A read in a `let` initializer is moved into a block:
`let x: mutable T = 0; unsafe { x := global; }`. The check covers every package, the standard library
and the compiler included.

The thread intrinsics themselves stay behind `unsafe`: `بدائي_استنسخ_خيط_نواة` runs code on a
caller-supplied stack and `بدائي_دالة_من_عنوان` rebuilds a closure from an address. Leaking a box
(`بدائي_سرب_قيمة`) is also an unsafe intrinsic.

## Scoped threads

```sultan
import std.thread.scoped;

def sum(v: [] int): int { ... }

def halves(s: &mutable thread_scope, low: [] int, high: [] int): int {
    let a: mutable scoped_handle<int> = s.spawn(fn(): int -> sum(low));
    let b: mutable scoped_handle<int> = s.spawn(fn(): int -> sum(high));
    return a.join() + b.join();
}

def main(): int {
    let data: vector int = [1, 2, 3, 4, 5, 6];
    let low: [] int = data[0..3];
    let high: [] int = data[3..6];
    return scope(fn(s: &mutable thread_scope): int -> halves(s, low, high));
}
```

| English | Arabic | Meaning |
|---|---|---|
| `scope(f)` | `بنطاق_خيوط(د)` | runs f (a `fn(&mutable thread_scope): T + FnOnce`) on the calling thread with a scope handle, then joins every thread spawned through it that f did not join, and answers f's result |
| `thread_scope` | `نطاق_خيوط` | the scope handle f receives as `&mutable thread_scope` |
| `s.spawn(f)` | `ن.أطلق(د)` | starts f, a `fn(): T + Send + FnOnce`, on a thread of the scope |
| `scoped_handle<T>` | `مقبض_محدود<ق>` | the handle `spawn` answers; `h.join()` (`م.انضم()`) waits for the thread and answers its result, and `h.is_finished()` (`م.هل_انتهى()`) tells whether its closure has returned |

A thread spawned through a scope may borrow what lives outside the `scope` call: its closure is `Send`
and need not be `Detached`. The ownership analysis holds every borrow such a closure captures until the
end of the function that spawns it, joined or not, as a use of its own: an exclusive borrow is exclusive
to that thread, so two scoped threads cannot write through one reference and nothing writes what a
scoped thread may still read (`SULTANC-BORROW-CONFLICT`). What the closure borrows through a parameter
does not reach the function's result, so the signature's lifetimes do not limit it (a
`def store(s: &mutable thread_scope, r: &mutable int): unit` may spawn a thread that writes through `r`).
The threads end before `scope` returns, so
neither the scope handle nor a scoped handle may be its result (`SULTANC-THREAD-SCOPE-ESCAPE`). A
spawned closure that captures a value that is not `Send` is `SULTANC-THREAD-NOT-SEND`. On a target
without threads (WASI) `spawn` runs its closure at once, with the same result.
`std.thread.functions` marks its spawn `@@scoped_spawn`, which tells the ownership analysis to hold the
borrows its closure parameters capture.

The std.sync values are `Sync`, so scoped threads share them by reference, with no `Arc`: a barrier, a
mutex and an rwlock that live in the caller's frame can coordinate the scope's threads, and once
`scope` has returned the caller reaches the values without locking, through `mutex_get_mut` and
`rwlock_get_mut` (`library/std/tests/en/thread/scoped_sync.sn`).

## Thread-local values

```sultan
import std.thread.local;

@@thread_local
let counter: int = 0;

def bump(value: &mutable int): unit { *value := *value + 1; }

def count(): int {
    counter.with_borrow_mut(bump);
    return counter.get();
}
```

`@@thread_local` (`@@محلي_الخيط`) on a module-level `let` with a type and an initializer gives every
thread its own value. The declaration may be `public`; it may not be external or carry another
annotation (`SULTANC-THREAD-LOCAL-INVALID`). A `mutable` declaration is a thread-local variable
(below). The name is a key, a constant whose type implements
`local_key<T>` (`مفتاح_محلي<ق>`) from `std.thread.local`, which the program imports to call its methods.

| English | Arabic | Meaning |
|---|---|---|
| `k.with_value(f)` | `م.مع_القيمة(د)` | calls `f: fn(&T): R` with this thread's value and answers its result |
| `k.with_borrow(f)` | `م.مع_الاستعارة(د)` | the same |
| `k.with_borrow_mut(f)` | `م.مع_الاستعارة_للكتابة(د)` | calls `f: fn(&mutable T): R` |
| `k.try_with_value(f)` | `م.حاول_مع_القيمة(د)` | `result R, access_error`: `access_error.destroyed` (`خطأ_وصول_محلي.مدمر`) once the value was destroyed |
| `k.set(v)` | `م.اضبط(ق)` | replaces the value; on a thread that has none yet the initializer does not run |
| `k.replace(v)` | `م.استبدل(ق)` | replaces the value and answers the old one |
| `k.take()` | `م.خذ()` | answers the value and leaves `T.default()` in its place, where `T: Default` (`افتراضي`) |
| `k.get()` | `م.اقرأ()` | a copy of the value, where `T: Copy` |

- The initializer runs the first time a thread reaches the key, once per thread; reaching the key from
  its own initializer stops the program.
- `R` is bound `Detached`: the reference to the value cannot leave `f`.
- The key tracks borrows at run time: any number of shared borrows or one writable borrow. A
  conflicting borrow stops the program.
- A spawned thread's values are dropped when the thread ends, after its closure returned, the last one
  made first. A destructor that reaches a key whose value was dropped gets `access_error.destroyed` from
  `try_with_value`. The main thread's values are not dropped.
- Targets: Linux and Android on every architecture std starts threads on, x86-64, ARM64 and RISC-V 64
  FreeBSD, ARM64 and x86-64 macOS, x86-64 and ARM64 Windows, and the interpreter. On wasm32 (one
  thread) the value is an ordinary module value. Any other target rejects the annotation with
  `SULTANC-TARGET-FEATURE-UNSUPPORTED`. The configuration option `target_thread_local` is set on exactly
  the targets that accept it ([Conditional compilation](conditional-compilation.md#options)).

### Thread-local variables

```sultan
@@thread_local
let hits: mutable int = 5;

def bump(): int {
    unsafe { hits := hits + 1; return hits; }
}
```

`@@thread_local` on a `mutable` module-level `let` gives every thread its own copy of a raw variable.
Each copy starts from the initializer, which must be a static constant (a number, a boolean, a float
or null; otherwise `SULTANC-COMPTIME-NON-CONSTANT`). The variable is read and written inside `unsafe`,
like any writable module variable, and has no lazy initializer, no borrow tracking and no destructor.
The targets are those of keys.

[Thread-local storage](../internals/thread-local-storage.md) describes the storage layout on each
target.

The tests are in `library/std/tests/{ar,en}/thread_local/`.

## Process-wide state

Two process-wide tables are made safe for threads.

- The allocator (`library/std/src/sys/alloc/alloc.sn`) serves every thread. A flag set by the first
  spawn turns on its locks; a program that never spawns pays one branch. `هل_بدأت_خيوط` exposes the
  flag. A block of up to 4 KiB comes from the running thread's own cache and goes back to it, with no
  lock. What the cache lacks comes from the thread's arena (`library/std/src/sys/alloc/arenas.sn`): a
  part of the heap with its own lock and free lists, so threads that allocate at once do not wait for
  each other. There are up to 64 arenas besides the main thread's; more threads share them, and the
  arena of a thread that ended serves the next one. Any thread may free or grow any block: its
  address tells its arena. An arena takes 512 MiB at most, and what it has no room for comes from the
  main one. 32-bit systems have one arena and no caches. A lock is the Mutex's three-state futex
  protocol on a 32-bit word: one compare-exchange when free, at most 100 spins when held, then a
  sleep in the kernel (`sys.sync.futex`, the untimed calls, which allocate nothing), so a waiting
  thread uses no CPU.
- The environment table (`std.sys.env.common`) takes one
  process-wide lock for every read and write once a thread exists, using the three-state protocol
  on a scalar module variable (`wait_on_cell`). Before the first thread, no lock is taken.

## Readiness polling

`poll.poller`, a module of the `poll` package (`supax add poll`), lets one thread serve many non-blocking
sockets: epoll on Linux and Android, kqueue on FreeBSD (system calls) and macOS (libSystem), and
`WSAPoll` on Windows. The other targets report `poll_supported` false. `WSAPoll` has no kernel
object to register with, so on Windows the poller keeps its own registration table (the poller is its
address) and a wait polls the armed sockets in slices of at most 50 ms, so a registration made
during a wait is seen within one slice.

| Call | Meaning; epoll / kqueue / Windows |
|---|---|
| `poller_new` | a new poller; `epoll_create1(EPOLL_CLOEXEC)`, `kqueue()`, a reserved table |
| `poller_register` | add a descriptor; `EPOLL_CTL_ADD`, `EV_ADD`, a table entry |
| `poller_rearm` | re-arm a descriptor; `EPOLL_CTL_MOD`, `EV_ADD`, the entry armed again |
| `poller_deregister` | remove a descriptor; `EPOLL_CTL_DEL`, `EV_DELETE`, the entry removed |
| `poller_wait` | wait for events; `epoll_pwait`, `kevent`, `WSAPoll` |
| `poll_event_at` | one event: token, readable, writable, hang-up or error |

Registrations are one-shot (`EPOLLONESHOT`, `EV_ONESHOT`; on Windows the table entry is disarmed
under the table's lock): an event disarms its descriptor until it is re-armed, so several threads can
wait on one poller and each descriptor reaches one of them at a time. Interest is reading, writing or
both (`poll_interest.both`). epoll, io_uring and Windows report both directions in one event; kqueue
arms two filters, which fire as two events, possibly on two threads, so a pool of threads sharing a
poller arms one direction at a time. Each waiting thread owns its event buffer (`poll_events_new`),
so a wait does not allocate (on Windows the buffer grows to the number of registrations once).
`is_would_block` recognizes the would-block error of the target.

The package's root module, `poll`, is a registry over it for one thread's event loop: `socket_poll_register` watches any
socket (or raw descriptor) under the caller's `event_token`, `socket_poll_wait` waits at most an
optional duration and fills `socket_events`, and each `socket_event` gives the token back with
readable, writable and hang-up. Readiness there is level-triggered: the registry re-arms every source
it reported when the next wait starts, so a source still ready is reported again, and a loop that
reads or writes until the socket would block sees one event per change. Sockets go non-blocking with
`tcp_stream_set_nonblocking`, `udp_set_nonblocking`, `unix_stream_set_nonblocking` and their
listener and datagram forms; `tcp_connect_timeout` connects within a duration, and `…_take_error`
reads (and clears) a socket's pending error.

The `http` package's `http.server` has `run_http_server_evented`, built on it: worker
threads (default: the available parallelism) share one poller, an event hands a connection to one
worker, which reads until the socket would block, runs the handler for each complete HTTP/1
request, writes without blocking (unsent output waits for writability), and re-arms the
connection. Idle connections hold no thread. The state is shared as `arc<S>`. An h2c connection
leaves the poller for the blocking HTTP/2 server on its worker; HTTPS uses `run_https_server`.
Without a poller the function runs `run_http_server`.

## Slow clients and the HTTP servers

Every server of the `http` package bounds how long a client may make it wait, and how many connections it holds
open. The limits are fields of `http_server_config` (`إعداد_خادم_ويب`), set by
`default_http_server_config` and changed with the setters below; all are on by default, and 0 turns
one off.

| Setter (English / Arabic) | Field | Default | Bounds |
|---|---|---|---|
| `http_server_config_set_header_timeout_ms` / `اضبط_مهلة_رأس_خادم_ويب` | `مهلة_الرأس_بالمللي` | 10 000 ms | from accepting a connection (on a keep-alive connection, from the first byte of the next request) to the end of the request head; also each read of a TLS handshake |
| `http_server_config_set_body_timeout_ms` / `اضبط_مهلة_جسم_خادم_ويب` | `مهلة_الجسم_بالمللي` | 30 000 ms | each pause while a request body arrives, and while the client takes the response; every read and write of an HTTP/2 connection |
| `http_server_config_set_keep_alive_timeout_ms` / `اضبط_مهلة_خمول_خادم_ويب` | `مهلة_الخمول_بالمللي` | 5 000 ms | how long a keep-alive connection may wait for its next request |
| `http_server_config_set_max_connections` / `اضبط_أقصى_اتصالات_خادم_ويب` | `أقصى_الاتصالات` | 1 024 | open connections at once |

A connection past a deadline is closed: with `408 Request Timeout` when part of a request was read,
silently when it was idle. A connection over the limit is accepted, answered `503` without waiting,
and closed, so the server never runs out of descriptors. Where each server enforces them:

- `run_http_server` never lets one client hold up the others. Where tasks switch (x86_64 and
  arm64, with a poller) it is `http_serve_async`: one task per connection on the calling thread, each
  read waiting in the task poller with the connection's deadline. Elsewhere (Windows, the other
  architectures) every connection gets a thread whose socket waits through `SO_RCVTIMEO` and
  `SO_SNDTIMEO`; the handlers still run one at a time (one lock), because the state is borrowed. Where
  no thread can start (the interpreter) a connection is served in place, its waits bounded by the same
  deadlines.
- `run_https_server` serves every connection on a thread of its own the same way.
- `run_http_server_evented` keeps each connection's deadline in its worker's table; every worker
  sweeps its table every 100 ms and closes the connections past their deadline, freeing their
  descriptors. Each worker holds at most its share of the connection limit.
- An HTTP/2 connection (h2c or ALPN `h2`) reads its preface under the header timeout, then every read
  and write waits at most the body timeout.
- An idle connection also ends soon after a shutdown request (`http.shutdown`), and every
  connection once the shutdown grace period is over. A connection task waits for its deadline with a
  single timer (it costs nothing until then); the async server wakes its waiting tasks
  (`wake_task`) when a shutdown starts and when the grace period ends. A connection thread waits in
  slices of at most 200 ms.
- `default_http_server_config` asks for a listen backlog of 1 024 (the kernel caps it at its own
  limit), so a burst of connections waits in the kernel rather than losing its SYNs.

`serve_http_connection` and `serve_https_connection`, which serve one connection without a
configuration, use the default deadlines.

The task scheduler of the `async` package (`async.runtime`) keeps its timers in a binary heap and the descriptors it
watches in a table indexed by descriptor, so setting a timer, waiting on a socket and forgetting one
cost the same with thousands of connections; a timer wakes a task only during the wait it was set
for. After every 64 tasks it runs, it also checks the poller and the timers without sleeping, so a
long run of ready tasks (many connections timing out at once) does not hold back the listener or
other sockets.

## The interpreter

`sultanc run` runs each thread of the program on a host thread of its own, in parallel
([Interpreter](../internals/interpreter.md), "Threads and tasks"): on Linux and Android the host
thread is the program's own `clone`, and on macOS and Windows libpthread or kernel32 start it from the
program's C entry. Atomics are host atomic operations, so spawning, joining, scoped threads, the
std.sync types, `arc_strong_count` and channels behave as in native code.
`library/std/tests/*/sync/single_thread.sn` is a differential pair over the single-thread
behavior of mutex, rwlock, condvar (notify), once, once-lock and `Arc` reads.

## Verification

| Where | What runs |
|---|---|
| x86_64 Linux, native backend | every test below, Arabic and English |
| aarch64, riscv64, s390x Linux (LLVM, qemu-user) | the same tests |
| i686 and armv7 Linux (LLVM, qemu-user) | spawn, join and a mutex counter across threads |
| Windows x86_64 (Wine) | `sync/wait_address_single`, `sync/single_thread` (`WaitOnAddress`, including the timed wait), and a spawned mutex counter |
| macOS arm64 and x86_64 | built; `macos_imports_audit.py` reports no missing import (`__ulock_wait2`, `__ulock_wake`) |
| FreeBSD x86_64, aarch64, riscv64 | built; not run |

The tests are in `library/std/tests/{ar,en}/`, but `atomic_register_pressure`, which is in
`library/coretests/tests/{ar,en}/sync/`:

| Test | What it checks |
|---|---|
| `sync/mutex_counter` | 8 threads, 10 000 increments each, exact total |
| `sync/arc_threads_rss_flat` | 10^4 rounds with the allocator's live bytes flat |
| `sync/condvar_ping_pong` | 2 000 turns and a timed wait |
| `sync/once_contention` | 8 threads, one run, `once_lock` |
| `sync/channel_producers` | 4 producers, exact sum, per-producer order |
| `sync/channel_bounded` | backpressure and a full `try_send` |
| `sync/channel_disconnect` | empty, timeout and disconnected both ways, a sender dropped by a finishing thread |
| `atomic_register_pressure` | atomics reached through closures and three-deep call chains with many live locals on 4 threads, exact totals |
| `sync/env_threads` | the environment table under threads |
| `sync/single_thread` | the interpreter differential pair |
| `sync/wait_address_single` | wait and wake on one thread |
| `thread/spawn_join`, `thread/join_value`, `thread/current`, `thread/nested`, `thread/many_short`, `thread/slots` | the thread API |

The reject tests are `tests/*/diagnostics/safety/thread_capture_{raw_pointer,reference,global}.sn` and
`tests/*/language/threads/reject_*.sn`, the accept tests `tests/*/compiler/semantic/thread_capture_allowed.sn`
and `tests/*/language/threads/*.sn`.

## Limitations

- A thread-local variable's initializer is a static constant; the main thread's thread-local values are
  not dropped.
- The rwlock has no writer preference.
- Channels notice an implicitly dropped end by polling, within 32 ms.
- The sequential servers run one handler at a time: `run_http_server` serves its connections as
  tasks (or threads) and `run_https_server` as threads, but a slow handler still delays the others.
  The event-driven `run_http_server_evented` serves HTTP/1 concurrently, but an h2c connection holds
  its worker (each of its waits bounded by the body timeout), TLS is not event-driven yet, and Windows
  has no poller (IOCP).
- The body timeout bounds each pause of a request body, not its whole length: a client that keeps
  sending a byte at a time is bounded by the body size limit and the connection limit.
- Threads are not available on WASI or on freestanding targets. The interpreter runs each thread of the program on
  a host thread of its own ([Interpreter](../internals/interpreter.md), "Threads and tasks").

## See also

- [Type system](type-system.md#thread-capture-rules): the capture rules.
- [Ownership](ownership.md): moves, borrows and why closures own what they capture.
- [Standard library coverage](std-coverage.md): what `std.sync` and `std.thread` cover and what they lack.
- [Platform dependencies](platform-dependencies.md): the system calls under the wait/wake and thread layers.
- [Intrinsics](intrinsics.md): the spin hint for wait loops, fences of a fixed ordering and the cycle counter.
