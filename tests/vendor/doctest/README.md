# Local doctest copy

This directory contains doctest 2.4.12, copied from the locally maintained
`pltxt2htm/tests/include/doctest/` version. Its upstream copyright notices and
MIT license are preserved in `doctest.h` and `LICENSE.txt`.

That copy replaces `<ciso646>` with `<version>` when detecting libc++ with Clang,
because this project requires C++23, where `<ciso646>` is no longer standard.
Preserve this change when updating the header. The generated-file banner refers
to the original upstream CMake generation.

This directory is exposed only to test targets and is never installed with the
public library headers.
