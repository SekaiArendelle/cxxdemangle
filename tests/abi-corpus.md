# ABI test corpus

The checked-in `tests/data/llvm_microsoft.hpp` fixtures derive from
`llvm/test/Demangle/ms-*.test` and `invalid-manglings.test` in the LLVM Project,
revision `5eff11f8e9b56b1653950409355d829f48547127`. Derived fixture data is licensed
Apache-2.0 WITH LLVM-exception; the generated header preserves the notice.

The import used `LLVM version 23.1.0` with default formatting and `--warn-trailing`.
The importer checks each literal default `CHECK` against the oracle and stores
the oracle's complete output. FileCheck normally accepts substrings: omitted
access specifiers such as `public:` are retained in the exact fixtures.
Both names in a shared x86/x64 CHECK block are imported. FileCheck's default
horizontal-whitespace normalization is used when validating CHECK substrings.
LLVM's input-line whitespace trimming is applied to the source corpus only; API
tests separately require exact preservation of caller-supplied whitespace. No external tool or
LLVM checkout is needed to compile or run these tests.

| LLVM source | Exact default demanglings | Original input expected | Skipped |
| --- | ---: | ---: | ---: |
| ms-arg-qualifiers.test | 116 | 0 | 0 |
| ms-auto-templates.test | 32 | 0 | 0 |
| ms-back-references.test | 57 | 0 | 0 |
| ms-basic.test | 79 | 0 | 0 |
| ms-conversion-operators.test | 16 | 0 | 0 |
| ms-cxx11.test | 47 | 0 | 0 |
| ms-cxx14.test | 11 | 0 | 0 |
| ms-cxx17-noexcept.test | 8 | 0 | 0 |
| ms-cxx20.test | 2 | 1 | 0 |
| ms-mangle.test | 134 | 0 | 0 |
| ms-md5.test | 0 | 3 | 0 |
| ms-nested-scopes.test | 40 | 0 | 0 |
| ms-operators.test | 85 | 0 | 0 |
| ms-options.test | 4 | 0 | 0 |
| ms-placeholder-return-type.test | 5 | 0 | 0 |
| ms-ptrauth.test | 3 | 0 | 0 |
| ms-return-qualifiers.test | 59 | 0 | 0 |
| ms-string-literals.test | 373 | 1 | 0 |
| ms-template-callback.test | 16 | 0 | 0 |
| ms-templates-memptrs-2.test | 9 | 0 | 0 |
| ms-templates-memptrs.test | 31 | 0 | 0 |
| ms-templates.test | 76 | 0 | 0 |
| ms-thunks.test | 4 | 0 | 0 |
| ms-windows.test | 5 | 0 | 0 |
| invalid-manglings.test | 0 | 80 | 0 |
| **Total** | **1212** | **85** | **0** |

## Import decisions

Only the default `CHECK` prefix is used from `ms-options.test`; checks for
nondefault flags are excluded. `ms-windows.test` at this pinned revision
runs plain `llvm-undname`, so its five calling-convention cases are included
using complete default outputs. A source file requiring nondefault flags
would be skipped rather than treating those expectations as defaults.
Commented-out FIXME examples are not active input and are excluded.
Regex/variable FileCheck expectations are skipped with their source location
below, rather than being interpreted as exact strings.

LLVM permits partial parses in these upstream positive examples. This API
requires complete consumption, so the expected result is the original input:

- `ms-cxx20.test:8`: trailing bytes.
- `ms-md5.test:14`: trailing bytes.
- `ms-string-literals.test:793`: trailing bytes.

Skipped inputs:

- None.

## Additional observable-contract coverage

`tests/public_api.cpp` checks owning results, mutable/destroyed source buffers,
non-terminated string-view slices, empty/default views, byte-preserving fallback,
embedded NULs, Itanium encodings where `__cxa_demangle` is available, and linkage
through `tests/src/odr.cpp`. `tests/src/microsoft.cpp` checks exact imported
fixtures and raw RTTI type names.

`tests/src/malformed.cpp` runs deterministic, bounded truncations and mutations
of the positive corpus. Mutations can still be valid names, so only safety is
asserted for arbitrary mutations; known invalid fixtures, embedded NULs and
appended junk have exact unchanged expectations. Standalone nested-pointer examples at depths 300 and 1024, plus a 1 MiB unfinished name, exercise graceful
rejection without relying on private parser limits. The pinned ms-* files contain
no ARM64EC marker examples; a malformed `$$h` form is covered as unchanged, and a valid marker position is covered separately.

## Regeneration

```sh
python scripts/import_llvm_tests.py --llvm-source D:/projects/llvm-project
```

The importer requires `llvm-undname`, `clang-format` and a checkout at the
recorded revision. Use `--undname` and `--clang-format` to select executables.
It writes only the generated header and this report.
