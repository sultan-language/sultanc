[العربية](../../ar/reference/inline-assembly.md) | **English**

# Inline assembly

`asm!(...)` (Arabic `تجميع!(...)`) puts machine instructions inside a function, with the values of the
program in their registers. It works on x86-64 and AArch64, on the Native and the LLVM backend. This page is
for programmers who need an instruction that neither the language nor [`std.intrinsics`](intrinsics.md) offers:
the syntax, the operands, the registers, the options, what the compiler checks, and what only the programmer
can keep. Prefer an intrinsic where one exists: it works on every target and in the interpreter.

```sultan
@@cfg(target_arch = "x86_64")
def add_and_double(a: u64, b: u64): u64 {
    let result: mutable u64 = a;
    unsafe {
        asm!(
            "addq {b}, {result}",
            "shlq $1, {result}",
            result = inout(reg) result,
            b = in(reg) b
        );
    };
    return result;
}
```

```sultan
@@تكوين(معمارية_الهدف = «x86_64»)
عرف اجمع_وضاعف(أ: ط64, ب: ط64): ط64 {
    ليكن الناتج: متغير ط64 = أ;
    خطر {
        تجميع!(
            «addq {ب}, {الناتج}»,
            «shlq $1, {الناتج}»,
            الناتج = مدخل_مخرج(سجل) الناتج,
            ب = مدخل(سجل) ب
        );
    };
    أرجع الناتج;
}
```

## The statement

`asm!(...)` is a statement in a function, in an `unsafe` block, ended by `;`. It is not a value: its results
leave through outputs. Its arguments, separated by commas (a comma may end the list), are in this order:

1. one or more texts: the *template*. Each text is one line or more; the texts are joined with a line break;
2. operands, `clobber_abi(...)` and `options(...)`, in any order among themselves.

| English | Arabic | Meaning |
| --- | --- | --- |
| `asm!` | `تجميع!` | the statement |
| `in(REG) value` | `مدخل(…) القيمة` | the register holds the value when the text starts |
| `out(REG) place` | `مخرج(…) المكان` | what the register holds at the end is written to the place |
| `inout(REG) place` | `مدخل_مخرج(…) المكان` | both, in one register |
| `inout(REG) value -> place` | `مدخل_مخرج(…) القيمة -> المكان` | both, with a value of its own going in |
| `lateout(REG) place` | `مخرج_متأخر(…) المكان` | an output that may share the register of an input: the text writes it only after it has read every input |
| `inlateout(REG) place` | `مدخل_مخرج_متأخر(…) المكان` | `inout`, whose register may also be that of another input with the same value |
| `const value` | `ثابت القيمة` | an integer known at compile time, written in the text as a number |
| `sym name` | `رمز الاسم` | the symbol of a function or of a module's value, written in the text |
| `clobber_abi("C")` | `يفسد_اصطلاح("C")` | the text changes every register that a call of this convention may change |
| `options(...)` | `خيارات(...)` | what the text promises ([options](#options)) |

These words are words only inside `asm!(...)`; elsewhere they stay ordinary names (or, like `in`, what they
already are). Both spellings work in either language's source, and so does Arabic punctuation (`،` and `؛`).

`REG` is a [register class](#register-classes), from which the compiler chooses, or a register by its name in
quotation marks: `in("rdi") file`. `_` in the place of an output discards it: `out("rcx") _` says that the
text changes RCX. An input cannot be `_`.

```sultan
@@cfg(all(target_arch = "x86_64", target_os = "linux"))
def write_all(file: u64, address: *u8, length: u64): i64 {
    let answer: i64;
    unsafe {
        asm!(
            "syscall",
            inout("rax") 1 as u64 -> answer,
            in("rdi") file, in("rsi") address, in("rdx") length,
            out("rcx") _, out("r11") _,
            options(nostack)
        );
    };
    return answer;
}
```

## The template

The text is the GNU assembler's: the AT&T syntax on x86-64 (`movq %rax, %rbx` writes RBX, a constant is
`$1`), the usual syntax on AArch64. Directives such as `.byte` may appear in it.

`{name}` and `{0}` are placeholders, as in a [format string](formatting.md): an operand by its name
(`name = in(reg) value`), by its position from 0, or, as `{}`, the next one. A brace itself is `{{` or `}}`.
`{name:e}` adds a [modifier](#modifiers). An operand with a register given by name has no name and no
placeholder: the text writes the register.

Every other operand must be used in the text. Where that is not wanted, name it in a comment of the text:
`/* {x} */`.

A label in the text must be a number (`1:`, `jnz 1b`): the compiler may put the text in the program more than
once, when it inlines the function, and a name would then be defined twice.

## Operands

An operand holds an integer (`i8` to `i64`, `u8` to `u64`, `int`, `uint`), `f32` or `f64`, a raw pointer, or
a vector of [`std.simd`](simd.md). In a vector register, `i128` and `u128` too. A `bool` and a `char` are
converted to an integer first. A function goes in as the address that `c_function_address(f)` gives, or by
its symbol with `sym`. Anything else goes in by its address, as a raw pointer.

- The value and the place of `inout(...) value -> place` have one type, or are pointers and integers of one size.
- `const` takes an integer of at most 64 bits that is known at compile time.
- `sym` takes a function with `@@c_abi`, an external function, or a value of a module that is stored in memory.

An input reads its value, and an output assigns its place, as the statement `place := ...` would: the place is
mutable, or a `let` without a value, which the statement initializes. The operands are read from left to
right, and then the outputs are written from left to right. An input that a loan forbids to read, or an output
that a loan forbids to write, is the usual ownership error.

A value smaller than its register fills only the low bits; the others are not defined.

## Register classes

### x86-64

| English | Arabic | Registers | Types |
| --- | --- | --- | --- |
| `reg` | `سجل` | RAX, RCX, RDX, RSI, RDI, R8 to R15 | integers of 16, 32 and 64 bits, floats, pointers |
| `reg_byte` | `سجل_بايت` | AL, CL, DL, SIL, DIL, R8B to R15B | `i8`, `u8` |
| `reg_abcd` | `سجل_عالي_البايت` | RAX, RCX, RDX | as `reg` |
| `xmm_reg` | `سجل_xmm` | XMM0 to XMM15 | integers of 32, 64 and 128 bits, floats, pointers, SIMD vectors |
| `ymm_reg` | `سجل_ymm` | YMM0 to YMM15 | as `xmm_reg`; needs `avx` |
| `zmm_reg` | `سجل_zmm` | ZMM0 to ZMM31 | as `xmm_reg`; needs `avx512f` |
| `kreg` | `سجل_قناع` | K1 to K7 | integers of 8 and 16 bits with `avx512f`, of 32 and 64 bits with `avx512bw` |

A feature comes from the options `-mavx`, `-mavx512f`, `-mavx512bw` or a `-march=` that has it
([The `sultanc` command line](command-line.md)). K0, `mm0` to `mm7`, `st(0)` to `st(7)` and `tmm0` to `tmm7`
are only ever discarded outputs: `out("st(0)") _`.

### AArch64

| English | Arabic | Registers | Types |
| --- | --- | --- | --- |
| `reg` | `سجل` | X0 to X17, X20 to X28, X30, and X18 where the platform leaves it free | integers of 8 to 64 bits, floats, pointers |
| `vreg` | `سجل_متجهي` | V0 to V31 | integers of 8 to 64 bits, floats, pointers, SIMD vectors |

`p0` to `p15` and `ffr` are only ever discarded outputs.

### Registers by name

Every usual name of a register works, and means the whole register: `"rax"`, `"eax"`, `"ax"` and `"al"` on
x86-64 (`al` is of the class `reg_byte`), `"xmm3"`, `"k1"`; `"x5"`, `"w5"`, `"v5"`, `"d5"`, `"lr"` on AArch64.
Two operands cannot have one register, except an input and a `lateout`.

These cannot be operands:

| Registers | Why |
| --- | --- |
| RSP, SP; RBP, X29; RIP; XZR | the stack pointer, the frame pointer, the instruction pointer, the zero register |
| AH, BH, CH, DH | they are the second byte of another register: use the class `reg_abcd` and the modifier `h` |
| RBX, X19 | the code generator keeps them: save the register and restore it in the text |
| X18 on macOS, iOS, Windows and Android | the platform keeps it |

### Modifiers

A placeholder without a modifier writes the whole register. A modifier writes a part of it, or its other name.

| Processor | Class | Modifier | Written |
| --- | --- | --- | --- |
| x86-64 | `reg` | none, `r` | `%rax` |
| x86-64 | `reg` | `e`, `x`, `l` | `%eax`, `%ax`, `%al` |
| x86-64 | `reg_abcd` | as `reg`, and `h` | `%ah` |
| x86-64 | `reg_byte` | none | `%al` |
| x86-64 | `xmm_reg`, `ymm_reg`, `zmm_reg` | none | `%xmm0`, `%ymm0`, `%zmm0` |
| x86-64 | `xmm_reg`, `ymm_reg`, `zmm_reg` | `x`, `y`, `z` | `%xmm0`, `%ymm0`, `%zmm0` |
| x86-64 | `kreg` | none | `%k1` |
| AArch64 | `reg` | none, `x`; `w` | `x0`; `w0` |
| AArch64 | `vreg` | none, `v`; `b`, `h`, `s`, `d`, `q` | `v0`; `b0`, `h0`, `s0`, `d0`, `q0` |

A value of 32 bits in `{x}` is a warning, `SULTANC-ASM-SUBREGISTER`: the text then works with the whole register,
whose upper half is not defined. Write `{x:e}` (`{x:w}` on AArch64) for the part, or `{x:r}` (`{x:x}`) to say
that the whole register is meant. The warning has no name for `@@allow`: the modifier is the answer to it.

## Options

| English | Arabic | The text promises | Effect in this compiler |
| --- | --- | --- | --- |
| `pure` | `نقي` | it does nothing but write its outputs, which depend only on its inputs; needs `nomem` or `readonly`, and an output that is not `_` | none: the statement stays |
| `nomem` | `بلا_ذاكرة` | it reads and writes no memory of the program | none: memory is taken as changed |
| `readonly` | `قراءة_فقط` | it writes no memory of the program; not together with `nomem` | none, likewise |
| `preserves_flags` | `يحفظ_الأعلام` | the condition flags and the floating-point status are the same at the end | none: they are taken as changed |
| `nostack` | `بلا_مكدس` | it pushes nothing on the stack | the stack pointer need not be aligned for a call when the text starts |
| `noreturn` | `لا_يعود` | it never reaches its end; not together with outputs or `pure` | the path ends here, as after `panic`; a processor trap follows the text |
| `raw` | `خام` | | the text has no placeholders, and `{` is an ordinary character |

The first four are permissions to optimize. This compiler does not use them yet, so a program must not count on
the statement being removed or moved.

Without an option the compiler assumes that the text changes the flags and any memory whose address has left
the function, and it neither removes nor reorders the statement.

### `clobber_abi`

`clobber_abi("C")` marks every register that a function of the convention may change as changed, except those
that are already outputs. It is for a text that calls a function. With it, every output names its register.

| Processor | Conventions |
| --- | --- |
| x86-64 | `"C"`, `"system"`, `"efiapi"`, `"win64"`, `"sysv64"` |
| AArch64 | `"C"`, `"system"`, `"efiapi"` |

## Rules the compiler cannot check

The compiler reads the operands and the options, not the instructions. A text that breaks one of these rules
makes the behaviour of the whole program undefined:

- A register that is not an input holds any value when the text starts.
- A register that is not an output holds the same value at the end as at the start. A discarded output is an
  output: name every register the text changes, those of a called function included.
- An `out` register may be written before the inputs are read; a `lateout` or `inlateout` register may not.
- The text reads and writes only memory that an external function could: through an address it was given, of
  data that lives and that no reference of the program holds at that time.
- The stack pointer is at the end what it was at the start. The text may push on the stack below it, unless it
  says `nostack`.
- Execution leaves the text at its end only. It does not jump into another `asm!`, and nothing unwinds through it.
- `pure`, `nomem`, `readonly`, `preserves_flags` and `noreturn` are true.
- On x86-64 the direction flag is clear at the end, and the x87 stack is unchanged unless `st(0)` to `st(7)` are
  all outputs.
- The text does not end with a prefix such as `lock`, which would apply to the compiler's next instruction.
- The text may be in the program more than once, or not follow the text of the `asm!` before it directly.

## Where it works

- **Targets.** x86-64 and AArch64; on another target the statement is `SULTANC-ASM-TARGET`. Put it in a function
  that `@@cfg(target_arch = "...")` keeps for its processor, and give the others a function in SultanC.
- **`sultanc run`** builds a program with an `asm!` and runs the result, because the interpreter runs no
  machine instructions.
- **Compile time.** A function that reaches an `asm!` cannot be evaluated at compile time.
- **Functions only.** There is no `asm!` at module level and no function made only of assembly. For those,
  [link an assembly file](intrinsics.md#machine-code-in-a-separate-assembly-file).

## Errors

| Code | Means |
| --- | --- |
| `SULTANC-ASM-SYNTAX` | the statement is malformed: an unknown word, an unused or unknown operand, options that exclude each other |
| `SULTANC-ASM-OPERAND` | the register, the class, the modifier or the symbol of an operand is not allowed |
| `SULTANC-ASM-TYPE` | the type of an operand does not fit |
| `SULTANC-ASM-TARGET` | the target is neither x86-64 nor AArch64 |
| `SULTANC-ASM-TEXT` | the assembler does not accept an instruction of the text; the error is at its line of the template |
| `SULTANC-ASM-SUBREGISTER` | warning: the text names the whole register of a smaller value |
| `SULTANC-ASM-UNSUPPORTED` | `asm` without `!`: the word alone is reserved |

An `asm!` outside `unsafe` is the ordinary error for an unsafe operation. The LLVM backend reports an error in the
text in LLVM's own words, without the line of the SultanC file; the Native backend gives the line.

## Sources and tests

`compiler/sultanc_parse/src/parser/inline_assembly.sn` reads the statement into
`compiler/sultanc_ast/src/inline_assembly.sn`. `compiler/sultanc_target/src/spec/assembly_registers.sn` has the tables
of this page; `compiler/sultanc_middle/src/types/inline_assembly_checks.sn` checks the operands with them and decides
what each becomes. `compiler/sultanc_msir_build/src/statements/inline_assembly.sn` writes the call that the backends
assemble (`compiler/sultanc_middle/src/msir/inline_assembly.sn`), the same as for the `asm` of an imported C file. The
tests are in `tests/{en,ar}/language/inline_assembly/` and `tests/{en,ar}/diagnostics/inline_assembly/`.

## See also

- [Intrinsics](intrinsics.md): bit operations, fences and the cycle counter without assembly.
- [SIMD types](simd.md): vectors in the language.
- [Conditional compilation](conditional-compilation.md): one function for each processor.
- [Jisr](../internals/jisr.md): the `asm` of imported C files, which shares the assembler.
