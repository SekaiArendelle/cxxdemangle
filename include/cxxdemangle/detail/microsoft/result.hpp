// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once
#include <cstdlib>
#include <type_traits>

namespace cxxdemangle::detail::msvc {

enum class ParseError : unsigned char {
    Invalid,
    Budget,
    Rendering
};

struct Parsed {};

// Parser values are small, non-owning and trivially destructible. A null
// pointer or false can be a successful result, never an error sentinel.
template<typename T>
class [[nodiscard]] ParseResult {
    static_assert(std::is_trivially_destructible_v<T>);

    union {
        T Value;
        ParseError Failure;
    };

    bool const Success;

public:
    constexpr ParseResult(T value) noexcept
        : Value{value},
          Success{true} {
    }

    constexpr ParseResult(ParseError error) noexcept
        : Failure{error},
          Success{false} {
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept {
        return Success;
    }

    [[nodiscard]] constexpr T const& operator*() const noexcept {
        if (!Success)
            std::abort();
        return Value;
    }

    [[nodiscard]] constexpr ParseError error() const noexcept {
        if (Success)
            std::abort();
        return Failure;
    }
};
} // namespace cxxdemangle::detail::msvc
