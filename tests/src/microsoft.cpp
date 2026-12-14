// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "../data/llvm_microsoft.hpp"

#include <cxxdemangle/cxxdemangle.hpp>
#include <doctest/doctest.h>

#include <ostream>
#include <string>
#include <string_view>

TEST_CASE("LLVM Microsoft ABI fixture corpus") {
    for (auto const& fixture : cxxdemangle_test_data::microsoft_default) {
        CAPTURE(fixture.source);
        CAPTURE(fixture.line);
        CAPTURE(fixture.mangled);
        auto const result = fixture.mangled.starts_with('.') ? ::cxxdemangle::demangle_type(fixture.mangled)
                                                             : ::cxxdemangle::demangle_symbol(fixture.mangled);
        CHECK(result == fixture.expected);
    }
    for (auto const& fixture : cxxdemangle_test_data::microsoft_unchanged) {
        CAPTURE(fixture.source);
        CAPTURE(fixture.line);
        CAPTURE(fixture.mangled);
        auto const result = fixture.mangled.starts_with('.') ? ::cxxdemangle::demangle_type(fixture.mangled)
                                                             : ::cxxdemangle::demangle_symbol(fixture.mangled);
        CHECK(result == fixture.expected);
    }
}

TEST_CASE("Microsoft RTTI type names") {
    CHECK(::cxxdemangle::demangle_type(".?AVFoo@@") == "class Foo `RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_type(".?AUBar@@") == "struct Bar `RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_type(".?AW4Enum@@") == "enum Enum `RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_type(".H") == "int `RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_type(".X") == "void `RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_type(".PEAH") == "int *`RTTI Type Descriptor Name'");
    CHECK(::cxxdemangle::demangle_symbol("??_R1A@?0A@EA@Base@@8") ==
          "Base::`RTTI Base Class Descriptor at (0, -1, 0, 64)'");
}

TEST_CASE("Microsoft ARM64EC hybrid marker") {
    CHECK(::cxxdemangle::demangle_symbol("?add@@$$hYAHHH@Z") == "int __cdecl add(int, int)");
}

TEST_CASE("Malformed Microsoft calling convention") {
    auto const mangled = std::string_view{"?add@@Y?HHHH@Z"};
    CHECK(::cxxdemangle::demangle_symbol(mangled) == mangled);
}
