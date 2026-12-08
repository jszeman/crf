# CRF — notes for Claude

C Reactive Framework: a C99 hierarchical state machine framework for embedded targets
(including TI C2000). See README.md for the user-facing API.

## Layout and build

- `src/crf.h` — the only core header users include; core sources in `src/core`.
- `src/mod/<module>/` — module sources; public module headers sit directly in `src/mod`
  as `crf_<module>.h`.
- `test/` — Unity test suites, built by `build.zig` on the host with `zig cc`.
  - `zig build test` runs every suite; `zig build test-<suite>` runs one.
  - New suites are added to the `suites` table in `build.zig`.
- Code must also build with TI `cl2000`: `CHAR_BIT == 16`, `int` is 16 bits, there is no
  real 8-bit type. Don't rely on `sizeof` for byte counts; mask with `& 0xFFu` when packing
  bytes (CAN/CANopen frames).

## Naming: prefixes

Public names carry prefixes so they never collide with application code:

- Core files, types, functions and macros use their file's prefix: `crf_hsm_*`, `crf_pool_*`,
  `crf_queue_*`, `crf_event_*`, `CRF_*`.
- Module public headers and sources are `crf_<module>.h` / `crf_<module>.c`; linker-visible
  module functions carry the module name (`lm73_*`, `fram_*`). File-local items are `static`.
- Users add only `-I src` and include `"crf.h"` plus `"mod/crf_<module>.h"` — never
  individual core headers.

## Naming: type and variable postfixes

| Kind | Type postfix | Variable postfix |
|---|---|---|
| bool | | `_b` |
| char | | `_c` |
| unsigned / signed int | | `_u8` `_u16` `_u32` / `_s8` `_s16` `_s32` |
| bit-field | | `_u<width>` with the field width (`var_u4 : 4`) |
| float | `float32_t` / `float64_t` | `_f32` / `_f64` |
| struct | `_tst` | `_st` |
| union | `_tun` | `_un` |
| enum | `_ten` | `_en` |
| array | | `_a<postfix>` (`_au8`) |
| pointer | | `_p<postfix>` (`_pu32`, `_pst`) |
| function pointer | `_tpft` | `_pft` |
| volatile | | `_v<postfix>` (`_vu32`) |

- A method's first parameter `self` gets no postfix. Methods (struct function-pointer
  members whose first parameter is `self`) get no typedef and no postfix.
- Never hide pointers behind typedefs; spell them out: `const crf_signal_tst *sig`.

## Coding rules

- Lower-case function names, upper-case macros, names prefixed with the module name.
- Constant on the left of `==`; parenthesize the operands of `&&` / `||`.
- Braces on their own lines; lines at most 100 characters.
- `u` suffix on decimal constants.
- A `default` in every `switch`.
- `static` for everything private.
- Doxygen comments on public items.
- Asserts in functions longer than 10 lines.
- No recursion; no dynamic allocation after init.
