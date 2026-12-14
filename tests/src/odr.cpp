// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <cxxdemangle/cxxdemangle.hpp>
#include <doctest/doctest.h>

#include <string>

[[nodiscard]] auto odr_demangle_from_other_translation_unit() noexcept -> std::string;

TEST_CASE("header-only definitions are linkable from multiple translation units") {
    CHECK(::cxxdemangle::demangle_symbol("?add@@YAHHH@Z") == "int __cdecl add(int, int)");
    CHECK(odr_demangle_from_other_translation_unit() == "int __cdecl add(int, int)");
}
