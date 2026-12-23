# Developer guide

Header-only C++23 symbol demangling library. The public API lives in
`include/cxxdemangle/`; tests use the local doctest copy under `tests/vendor/`.

## Workflow

- Keep changes focused; inspect existing code before editing.
- Do not modify unexpected staged changes. Git commits require explicit user
  authorization; when authorized, commit each completed subtask after testing and
  an independent read-only review. Do not push without explicit authorization.
- Format changed C++ with the root `.clang-format`. Do not format vendored doctest.
- Run affected tests, then the full CTest suite before committing substantive code.
- Request an independent, read-only subagent review of substantive changes. Review
  correctness, malformed input, lifetime/ownership, ODR safety, and test gaps. Fix
  confirmed findings and rerun affected checks before committing.

## C++ conventions

- Use C++23 and ASCII source. Prefer the standard library, then local code; do not
  introduce external runtime dependencies. Compile the implementation with
  exceptions disabled (`-fno-exceptions`, or the matching MSVC frontend flags).
  Public decoding entry points are `noexcept`; do not use `throw`, `try`, or
  `catch`. Ordinary parse errors and any null result from `__cxa_demangle`
  return the original input, including when the ABI runtime cannot allocate.
  Allocation failure in standard containers or strings terminates.
- Core code is header-only. Make definitions `constexpr` when permitted, otherwise
  `inline` where required for ODR safety. Namespace-scope constants are
  `inline constexpr`.
- Use postfix `const`, brace initialization, guard clauses, and `[[nodiscard]]`
  for queries, parsers, factories, and conversions. Prefer ordinary functions to
  named lambdas. Parse string views from their start, passing sliced views.
- Include internal headers using quoted relative paths; use angle brackets for
  standard and external headers. Keep headers self-contained.
- Prefer qualified free-function calls to avoid accidental ADL. Keep macros
  narrowly scoped and do not leak private macros to consumers.
- Avoid I/O, locale, RTTI, global mutable state, and platform APIs in core code.
  Use standard containers where they work with exceptions disabled. Add local
  storage only when a concrete requirement cannot be met by standard facilities.
- LLVM-derived private parser/AST code may retain upstream names and grammar.
  Use hand-written tagged unions for AST nodes and parse results, not virtual
  dispatch, std::variant, or std::expected. Use std::optional for two-state
  results. Keep storage and output in standard-library facilities. Preserve upstream
  license notices and record the source revision in `docs/llvm-origin.md`.

## Commands

`cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++`

`cmake --build build`

`ctest --test-dir build --output-on-failure`

`python scripts/check.py format --check`

`python scripts/check.py tidy --build-dir build`

See `README.md` and `tests/README.md` for platform and sanitizer details.
