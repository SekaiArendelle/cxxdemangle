// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "../data/llvm_microsoft.hpp"

#include <cxxdemangle/cxxdemangle.hpp>
#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>

TEST_CASE("Microsoft parser rejects malformed and over-budget input") {
    std::array<std::string_view, 10> malformed{"?",   "??",  "?foo@@Y", "?foo@@YAHHH@", "?foo@@YAHHH@Z$",
                                               "??@", ".?A", ".???",    "?foo@@$$h",    "??_R1A@?0A@EA@Base@@"};
    for (auto const input : malformed) {
        CAPTURE(input);
        CHECK(::cxxdemangle::demangle_symbol(input) == input);
        if (input.starts_with('.')) {
            CHECK(::cxxdemangle::demangle_type(input) == input);
        }
    }

    auto oversized = std::string(64 * 1024 + 1, 'x');
    oversized.front() = '?';
    CHECK(::cxxdemangle::demangle_symbol(std::string_view{oversized}) == oversized);

    oversized.front() = '.';
    CHECK(::cxxdemangle::demangle_type(oversized) == oversized);
    CHECK(::cxxdemangle::demangle_type(".Htail") == ".Htail");

    auto nested = std::string{"?f@@YAX"};
    nested.append(300, 'P');
    nested += "X@Z";
    CHECK(::cxxdemangle::demangle_symbol(nested) == nested);

    auto deeplyNested = std::string{"?f@@YAX"};
    deeplyNested.append(1024, 'P');
    deeplyNested += "X@Z";
    CHECK(::cxxdemangle::demangle_symbol(deeplyNested) == deeplyNested);

    auto unfinished = std::string(1024 * 1024, '?');
    CHECK(::cxxdemangle::demangle_symbol(unfinished) == unfinished);
}

TEST_CASE("Incomplete Itanium type encodings pass through unchanged") {
    CHECK(::cxxdemangle::demangle_type("P") == "P");
    CHECK(::cxxdemangle::demangle_type("N3Foo") == "N3Foo");
}

namespace {
auto decode(std::string_view input) -> std::string {
    return input.starts_with('.') ? ::cxxdemangle::demangle_type(input) : ::cxxdemangle::demangle_symbol(input);
}
} // namespace

TEST_CASE("Microsoft parser survives corpus truncations and mutations") {
    std::uint32_t state = 0x71ab34e8U;
    for (auto const& fixture : cxxdemangle_test_data::microsoft_default) {
        for (std::size_t length = 0; length <= fixture.mangled.size(); ++length)
            (void)decode(fixture.mangled.substr(0, length));

        for (unsigned mutation = 0; mutation != 4; ++mutation) {
            std::string input{fixture.mangled};
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            if (!input.empty())
                input[state % input.size()] = static_cast<char>(state >> 24);
            (void)decode(std::string_view{input});
        }
    }
}

TEST_CASE("Microsoft parser tolerates embedded NUL and trailing bytes") {
    auto const embedded = std::string{"?add@@YAHHH@Z\0tail", 19};
    CHECK(::cxxdemangle::demangle_symbol(std::string_view{embedded}) == embedded);
    CHECK(::cxxdemangle::demangle_symbol("?add@@YAHHH@Ztail") == "?add@@YAHHH@Ztail");
}
