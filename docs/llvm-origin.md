# LLVM Microsoft demangler provenance

The Microsoft ABI parser and AST are adapted from the LLVM Project demangler at
revision `5eff11f8e9b56b1653950409355d829f48547127` (LLVM 23.1.0):

- `llvm/include/llvm/Demangle/MicrosoftDemangle.h`
- `llvm/include/llvm/Demangle/MicrosoftDemangleNodes.h`
- `llvm/lib/Demangle/MicrosoftDemangle.cpp`
- `llvm/lib/Demangle/MicrosoftDemangleNodes.cpp`

The adapted private implementation is in
`include/cxxdemangle/detail/microsoft_{parser,nodes,support}.hpp` and
`include/cxxdemangle/detail/microsoft.hpp`. Preserve the LLVM copyright and
SPDX notices in derived source. The full Apache-2.0 WITH LLVM-exception license
is distributed at `LICENSES/LLVM-exception.txt`.

## Adaptation

The implementation is header-only and namespaced under
`cxxdemangle::detail::msvc`. It keeps the upstream recursive-descent parsing and
AST/output layout for practical comparison, while replacing LLVM support
classes, allocator, and output streams with `std::string`, `std::vector`,
`std::deque`, `std::unique_ptr`, and `std::to_chars`. AST edges are non-owning;
the per-call node store owns each polymorphic node and the copied strings through
rendering. All out-of-class header definitions are inline. No LLVM library or
platform demangling API is linked.

The public boundary is `noexcept` and compiles with exceptions disabled. Parse
failures return the original input, and allocation failure terminates. The
implementation imposes budgets of 64 KiB input, 1 MiB rendered output, depth
256, 256 Ki parse/render steps, and 64 Ki AST nodes. Microsoft input must be
fully consumed. These strict semantics intentionally differ from LLVM's
`llvm-undname` partial-parse behavior: upstream examples with a valid prefix
followed by extra bytes are returned unchanged by this API.

## Scope and known differences

The port covers the Microsoft grammar supported by the pinned LLVM revision,
including templates, name and type backreferences, operators, pointer/member
pointer and array types, calling conventions, qualifiers, `noexcept`, RTTI,
tables, thunks, and encoded string literals. The pinned upstream implementation
leaves MD5 names opaque and does not implement `typeof` or UDT-returning special
intrinsics; this port retains those limitations. The parser accepts the `$$h` hybrid
marker in the position supported by this pinned grammar, but this limited handling
is not a promise of general ARM64EC support. Other ARM64EC forms may fall back
unchanged.

Exact test fixtures are imported from the pinned LLVM demangler tests and
checked against that revision's `llvm-undname`. Regeneration and fixture source
accounting are described in `tests/abi-corpus.md`; no LLVM checkout or oracle is
needed to build the library or run the checked-in tests.
