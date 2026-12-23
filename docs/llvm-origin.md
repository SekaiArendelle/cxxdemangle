# LLVM Microsoft demangler provenance

The Microsoft ABI parser and AST are adapted from the LLVM Project demangler at
revision `5eff11f8e9b56b1653950409355d829f48547127` (LLVM 23.1.0):

- `llvm/include/llvm/Demangle/MicrosoftDemangle.h`
- `llvm/include/llvm/Demangle/MicrosoftDemangleNodes.h`
- `llvm/lib/Demangle/MicrosoftDemangle.cpp`
- `llvm/lib/Demangle/MicrosoftDemangleNodes.cpp`

The adapted private implementation is in
`include/cxxdemangle/detail/microsoft/` and
`include/cxxdemangle/detail/microsoft.hpp`. Preserve the LLVM copyright and
SPDX notices in derived source. The full Apache-2.0 WITH LLVM-exception license
is distributed at `LICENSES/LLVM-exception.txt`.

## Adaptation

The implementation is header-only and namespaced under
`cxxdemangle::detail::msvc`. It keeps LLVM's recursive-descent grammar and the two-phase
rendering of declarators, but uses no virtual functions. Each node has an
immutable tag and a single active union member. Node traits select the member
for construction and access; exhaustive switches handle destruction and output.
Thunk nodes embed signature data without sharing or copying the node tag.
The per-call store appends nodes and saved strings to separate `std::deque`s.
AST edges are non-owning and may be shared through backreferences.

Fallible grammar rules return a tagged `ParseResult<T>`. A successful null
pointer can denote an absent optional production, not a parse failure.
A failed output buffer discards its string, including during name memorization.
All out-of-class header definitions are inline. No LLVM library or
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
