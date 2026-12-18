# AnyAscii (C implementation)

Unicode to ASCII transliteration, copied from <https://github.com/anyascii/anyascii> at commit
`389992a997665f77aced7e09839c9d1de0296d4f` (`impl/c`).

AnyAscii is distributed under the ISC license, see [LICENSE](LICENSE).

## Local changes

Upstream emits the two large mapping tables (`BANK0`, `BANK1`) as single string literals. MSVC
rejects string literals longer than 16380 bytes in C mode (C2026) and rejects exact-size character
array initialization in C++ mode (C2117), so those two initializers are written as brace-enclosed
numeric initializer lists instead. The encoded bytes and the lookup logic are unchanged.

## Updating

1. Copy `anyascii.h`, `utf8.c`, `utf8.h` and `LICENSE` from `impl/c` unchanged.
2. Copy `impl/c/anyascii.c` and rewrite the `BANK0`/`BANK1` initializers as numeric lists: every
   three-digit octal escape becomes the corresponding decimal byte, every other character keeps its
   byte value.
