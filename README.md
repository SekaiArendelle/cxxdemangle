# cxxdemangle

A header-only C++23 library for C++ symbol demangling. The implementation uses
only the standard library and, on platforms that provide it, the ABI runtime's
`__cxa_demangle`. Microsoft ABI demangling is implemented in the headers and
works independently of the host ABI.

The public entry point will be `cxxdemangle::demangle(std::string_view)`, returning
an owning `std::string`. Unrecognized or malformed input is returned unchanged.
The API is `noexcept` and supports builds with C++ exceptions disabled; memory
allocation failure terminates the process.

Configure and run the offline test suite:

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure
```

Consumers can use the CMake interface target `cxxdemangle::cxxdemangle`, or add
`include/` to their header search path. Set `CXXDEMANGLE_BUILD_TESTS=OFF` when
embedding the project if tests are not needed. The local doctest copy is used
only by tests; no dependencies are fetched during configuration or compilation.

Development commands:

```sh
python scripts/check.py format --check
python scripts/check.py tidy --build-dir build
```

See [AGENTS.md](AGENTS.md) for coding conventions and [tests/README.md](tests/README.md)
for test and sanitizer options. LLVM-derived Microsoft ABI code retains its
Apache-2.0 WITH LLVM-exception license; source provenance is documented alongside
the implementation. Doctest carries its own MIT license.
