# cxxdemangle

Header-only C++23 demangling with no external runtime dependencies. Microsoft ABI
symbols are decoded on every supported host by an adapted LLVM parser. Itanium
symbols and type encodings use the host ABI runtime's `__cxa_demangle` when
`<cxxabi.h>` is available outside MSVC ABI builds.

```cpp
#include <cxxdemangle/cxxdemangle.hpp> // or <cxxdemangle.hpp>
#include <string>
#include <string_view>

auto name = cxxdemangle::demangle_symbol("?add@@YAHHH@Z");
// "int __cdecl add(int, int)"

auto storage = std::string{"_Z3fooi"};
auto direct = cxxdemangle::demangle_symbol(cxxdemangle::cstring_view{storage});
// "foo(int)" when __cxa_demangle is available; otherwise "_Z3fooi".

auto sliced = cxxdemangle::demangle_symbol(std::string_view{"?add@@YAHHH@Zextra"}.substr(0, std::string_view{"?add@@YAHHH@Z"}.size()));
// The view need not be NUL-terminated.
```

Use `demangle_symbol` for Microsoft (`?`) and Itanium (`_Z`) symbols. A C symbol such as
`i` stays unchanged. For type names, migrate calls to `demangle_type`. It accepts
Microsoft RTTI raw names (`.` prefix, from `type_info::raw_name()`) and Itanium
type encodings (from `type_info::name()`). For example, `demangle_type("i")`
returns `int` with an Itanium runtime. Both APIs pass through inputs belonging
to the other category.

The overloads return an owning `std::string` and are `[[nodiscard]]` and `noexcept`:

```cpp
std::string cxxdemangle::demangle_symbol(std::string_view) noexcept;
std::string cxxdemangle::demangle_symbol(cxxdemangle::cstring_view) noexcept;
std::string cxxdemangle::demangle_symbol(char const*) noexcept;

std::string cxxdemangle::demangle_type(std::string_view) noexcept;
std::string cxxdemangle::demangle_type(cxxdemangle::cstring_view) noexcept;
std::string cxxdemangle::demangle_type(char const*) noexcept;
```

`cstring_view` borrows NUL-terminated storage. Construct it explicitly from a C
string or an lvalue `std::string`; arbitrary `string_view` and temporary strings
are deliberately rejected. Keep its backing storage alive and unmodified. This
lets the Itanium path call `__cxa_demangle` without copying the input. The general
`string_view` overload makes a NUL-terminated copy for that runtime call. The C
string overload also avoids that copy; a null pointer means empty input.
Microsoft decoding reads the view directly and does not require a terminator.

Empty, unrecognized, malformed, embedded-NUL, unsupported, or resource-limited
input is returned unchanged. Microsoft symbols must be consumed completely, so
trailing garbage is rejected. Without an Itanium ABI runtime, Itanium input is
returned unchanged.

Compile with C++ exceptions disabled. If `__cxa_demangle` returns null for any
reason, including allocation failure, the library returns the original input.
Allocation failure in standard containers or strings, including the returned
string, terminates the program. A local RAII guard frees the ABI buffer after
copying the decoded name into the returned string. The implementation performs no I/O,
uses no global mutable state, and does not require RTTI or a link to LLVM,
DbgHelp, or a platform demangling DLL.

Microsoft decoding supports templates, name/type backreferences, operators,
member/function pointers, arrays, calling conventions, qualifiers, `noexcept`,
RTTI, virtual tables, thunks, and encoded string literals as implemented by the
pinned LLVM parser. Some rare upstream encodings remain unsupported, including
`typeof` and UDT-returning special intrinsics. MD5 names remain opaque. See
[docs/llvm-origin.md](docs/llvm-origin.md) for provenance and adaptation details.
The Microsoft parser bounds input to 64 KiB, output to 1 MiB, and parse/render
recursion to 256 calls; budget exhaustion returns the original input. Itanium
parsing and formatting follow the host ABI runtime's behavior.

Use the CMake interface target, which requires C++23 and disables exceptions for
its consumers:

```cmake
add_subdirectory(path/to/cxxdemangle)
target_link_libraries(your_target PRIVATE cxxdemangle::cxxdemangle)
```

Or install the headers and package configuration:

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix path/to/install
```

Then use `find_package(cxxdemangle CONFIG REQUIRED)` and the same target. Set
`CXXDEMANGLE_BUILD_TESTS=OFF` to omit tests. Direct header consumers must select
C++23 and disable exceptions themselves (`-fno-exceptions` with GCC/clang++, or
`/EHs-c-` with MSVC/clang-cl; also `_HAS_EXCEPTIONS=0` with the MSVC STL).
CMake recomputes exception options for the installed package's consumer compiler.

Tests are offline and use a local doctest copy. Development checks:

```sh
python scripts/check.py format --check
python scripts/check.py tidy --build-dir build
```

Pixi can provision CMake, Ninja, Python, Clang/LLVM tools, and GCC from
conda-forge. On Windows, Clang also needs MSVC Build Tools and the Windows SDK.
Run these commands in a developer shell to test with Clang and check the code.

```sh
pixi install
pixi run test
pixi run format
pixi run tidy
```

Run `pixi run -e gcc test` to test with GCC. Each Pixi environment uses its own
`build-pixi-<environment>` directory.

See [AGENTS.md](AGENTS.md) for conventions and [tests/README.md](tests/README.md)
for toolchain, sanitizer, and test details. LLVM-derived code is licensed
Apache-2.0 WITH LLVM-exception; provenance and adaptation details are in
[docs/llvm-origin.md](docs/llvm-origin.md), and the complete license is in
[LICENSES/LLVM-exception.txt](LICENSES/LLVM-exception.txt). Test-only doctest uses
the MIT license shipped with its header.
