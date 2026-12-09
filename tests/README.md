# Tests

The doctest 2.4.12 single-header copy and its MIT license are vendored from
`D:/projects/pltxt2htm/tests/include/doctest/`. They are test-only: no downloads,
package manager, or runtime dependency is needed by library consumers.

Run from the project root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure
```

All tests compile with C++ exceptions disabled, including doctest itself.
GCC and MSVC-compatible Clang are supported. On Windows, use a developer command
prompt when the compiler needs the MSVC SDK environment. Pass
`-DCXXDEMANGLE_SANITIZERS=address` for AddressSanitizer, or
`-DCXXDEMANGLE_SANITIZERS=address,undefined` where both runtimes are available.
MSVC ABI sanitizer builds use the release CRT even with a Debug configuration.
Sanitizers require the `clang++` or `g++` driver; `clang-cl` builds are supported
without sanitizers. Sanitizer diagnostics fail the test process. On Windows, put
the matching compiler runtime DLL directories first in `PATH` (including the
Clang ASan runtime directory for AddressSanitizer builds).

The test executable initially provides the runner; ABI cases are added with the
library implementation. Cross-translation-unit tests verify header-only linkage.
