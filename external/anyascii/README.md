# AnyAscii (C implementation)

Unicode to ASCII transliteration, copied from <https://github.com/anyascii/anyascii> at commit
`389992a997665f77aced7e09839c9d1de0296d4f` (`impl/c`).

AnyAscii is distributed under the ISC license, see [LICENSE](LICENSE).

## Local changes

Upstream emits the two large mapping tables (`BANK0`, `BANK1`) as single string literals. MSVC
rejects string literals longer than 16380 bytes in C mode (C2026) and rejects exact-size character
array initialization in C++ mode (C2117), so those two initializers are written as brace-enclosed
numeric initializer lists instead. The encoded bytes are unchanged.

`utf8_decode()` and `anyascii()` also had unchecked table accesses. `utf8_decode()` now validates the
input byte and decoder state before indexing `utf8d` and reports invalid input as `UTF8_REJECT`, and
`anyascii()` bounds-checks bank offsets against the size of `BANK0`/`BANK1` before returning a
pointer. Valid input produces the same results as upstream.

## Updating

1. Copy `anyascii.h`, `utf8.c`, `utf8.h` and `LICENSE` from `impl/c`, then reapply the `utf8_decode()`
   validation from the local changes above.
2. Copy `impl/c/anyascii.c`, rewrite the `BANK0`/`BANK1` initializers as numeric lists (every
   three-digit octal escape becomes the corresponding decimal byte, every other character keeps its
   byte value), and reapply the `anyascii()` bank bounds check from the local changes above.
