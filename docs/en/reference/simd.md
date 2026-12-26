# SIMD types

`simd<T, N>` / `حزمة<T، N>` is N lanes of a number type T that together fill 128 bits. The type
and its operations are in `std.simd` (`المكتبة.حزم`), which a program imports:

```sultan
import std.simd;

def add_rows(a: [] f32, b: [] f32, out: mutable [] f32): unit {
    let i: mutable uint = 0;
    while (i + 4 <= length(a) as uint) {
        let x: simd<f32, 4> = load(a, i);
        let y: simd<f32, 4> = load(b, i);
        store(x + y, out, i);
        i := i + 4;
    }
}
```

```sultan
استورد المكتبة.حزم;

عرف الرئيسية(): عدد {
    ليكن أ: حزمة<ع32، 4> = املأ(1.5);
    أرجع المجموع(أ + أ) مثل عدد;
}
```

## Shapes

| Lanes | Types |
|---|---|
| 4 | `simd<f32, 4>`, `simd<i32, 4>`, `simd<u32, 4>` |
| 2 | `simd<f64, 2>`, `simd<i64, 2>`, `simd<u64, 2>` |
| 8 | `simd<i16, 8>`, `simd<u16, 8>` |
| 16 | `simd<i8, 16>`, `simd<u8, 16>` |

`simd` / `حزمة` is a contextual word: before `<` in a type it names a SIMD type, and anywhere else it
is an ordinary name. The lane type is written as one of the number types above, in either spelling
(`f32` or `ع32`), and the count as an integer literal. Any other shape is `SULTANC-TYPE-SIMD-SHAPE`
with the reason `simd.unsupported-shape`; a SIMD type in a module that does not import `std.simd`
is the same code with the reason `simd.needs-import`.

## Values

A SIMD value is `Copy` and `Clone`; one with integer lanes is `Eq`, and every one is `PartialEq`
(all lanes equal). Its operators work lane by lane:

| Operators | Lanes |
|---|---|
| `+`, `-`, `*` | every shape; integer lanes wrap (`250 + 10` is `4` in a `u8` lane) |
| `/` | every shape; an integer lane divided by zero is the run-time division failure |
| `%` | integer lanes |
| unary `-` | float and signed lanes (a signed lane wraps) |
| `&`, `|`, `^`, `!` and `~` | integer lanes |
| `<<`, `>>` | integer lanes, by the lanes of the right operand modulo the lane width |

Float lanes follow IEEE 754.

## Functions

| Function | Arabic | Result |
|---|---|---|
| `splat(x)` | `املأ` | every lane `x` |
| `lane(v, i)` | `مسار` | lane `i` (a panic past the last) |
| `with_lane(v, i, x)` | `بمسار` | `v` with lane `i` replaced by `x` |
| `load(s, start)` | `حمل` | the lanes from `s[start]` on (a slice; a vector is viewed as one) |
| `store(v, s, start)` | `خزن` | writes the lanes into the `mutable [] T` `s` from `start` on |
| `select(m, a, b)` | `اختر` | each lane from `a` where the mask's lane is set, else from `b` |
| `min(a, b)`, `max(a, b)` | `الأصغر`، `الأكبر` | lane by lane; a float NaN lane gives the other |
| `sum(v)` | `المجموع` | the lanes added from the first; integer lanes wrap |
| `lanes_equal`, `lanes_not_equal`, `lanes_less`, `lanes_less_equal`, `lanes_greater`, `lanes_greater_equal` | `مسارات_متساوية`، `مسارات_مختلفة`، `مسارات_أصغر`، `مسارات_أصغر_أو_تساوي`، `مسارات_أكبر`، `مسارات_أكبر_أو_تساوي` | a mask |
| `lane_count<V>()` | `عدد_المسارات` | N |

A comparison gives a mask: the unsigned SIMD type with the same lanes (`simd<u32, 4>` for
`simd<f32, 4>`), all ones in a lane where the comparison holds and zero elsewhere. `PartialOrd`
returns one ordering for two values, so the lane comparisons are these functions, not `<`.

`load` and `store` read and write through the slice's own bounds check, so a slice shorter than the
lanes from `start` is the slice-bounds failure at run time.

Each function is generic over the trait `simd_lanes` / `مسارات_حزمة`, whose associated types `Lane`
and `Mask` are a shape's lane type and its mask. A call takes its shape from its arguments or from
the type its place expects (`let v: simd<f32, 4> = splat(1.0)`, `v * splat(k)`); an operand of a
nested operator that only `splat` gives is written with its type (`let two: simd<i16, 8> =
splat(2);`).

## How it is compiled

Each shape is a record of its N lanes in `library/portable-simd/crates/core_simd/src/core_simd.sn`, with
the operator traits implemented by one compiler operation on the whole value each. The compiler
names the record for the written type: the parser reads `simd<T, N>` as a name of the kind
`صنف_اسم_تركيبي.حزمة` (`compiler/sultanc_parse/src/parser/types.sn`), and Name binds it to the record its shape
names, which the frontend registers as a language item (`شكل_حزمة_مكتوب`,
`compiler/sultanc_middle/src/types/language_traits.sn`). The records are aligned to
their size: 16 bytes for every 128-bit shape (`هل_نوع_حزمة`, `compiler/sultanc_abi/src/layout/layout_resolution.sn`),
so `align_of` is 16 and a struct pads before a SIMD field. A value is one vector in MSIR
(`نوع_مسير.متجه_آلي`) and stays in a vector register. The native backends compile its operations to SSE2 on
x86-64 and NEON on ARM64, at every optimization level, and the LLVM backend to the target's vector
instructions. Where the target has no instruction for an operation, such as the product of 64-bit integer
lanes, and on wasm32 and in the interpreter, the operation runs lane by lane with the same results
(`compiler/sultanc_msir_transform/src/scalar/expand_vector_operations.sn`). A vector is passed to a function
and to C as C passes `__m128i` or `int32x4_t`: in a vector register while there is one. The allocator returns 16-byte aligned blocks (`allocator_alignment`, `library/core/src/alloc/layout.sn`),
so every element of a `vector` of SIMD values is aligned as well (`tests/en/language/simd/heap_alignment.sn`).

## See also

- [Types](type-system.md)
- [Traits](traits.md)
