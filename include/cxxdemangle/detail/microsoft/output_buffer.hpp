// Internal support for the LLVM-derived Microsoft demangler.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include "limits.hpp"
#include <charconv>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace cxxdemangle::detail::msvc {

[[nodiscard]] constexpr bool isAsciiDigit(char C) noexcept {
    return C >= '0' && C <= '9';
}

[[nodiscard]] constexpr bool isAsciiAlnum(char C) noexcept {
    return isAsciiDigit(C) || (C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z');
}

// A bounded std::string builder. Exceeding a budget records failure and stops
// rendering; the caller returns the original input. Allocation failure reaches
// the public noexcept boundary and terminates the process.
class OutputBuffer {
public:
    class Scope {
    public:
        explicit Scope(OutputBuffer& OB)
            : Buffer(OB) {
            Active = !OB.failed() && OB.Depth < MaxParseDepth && OB.Steps < MaxParseSteps;
            if (Active) {
                ++OB.Depth;
                ++OB.Steps;
            }
            else {
                OB.fail();
            }
        }

        ~Scope() {
            if (Active)
                --Buffer.Depth;
        }

        Scope(Scope const&) = delete;
        Scope& operator=(Scope const&) = delete;

        [[nodiscard]] explicit operator bool() const noexcept {
            return Active;
        }

    private:
        OutputBuffer& Buffer;
        bool Active = false;
    };

    OutputBuffer& operator<<(std::string_view Text) {
        if (!Data)
            return *this;
        if (Text.size() > MaxOutputBytes - Data->size()) {
            fail();
            return *this;
        }
        Data->append(Text);
        return *this;
    }

    OutputBuffer& operator<<(char C) {
        return *this << std::string_view(&C, 1);
    }

    template<std::integral T>
        requires (!std::same_as<T, char> && !std::same_as<T, bool>)
    OutputBuffer& operator<<(T Value) {
        if (!Data)
            return *this;
        char Digits[std::numeric_limits<T>::digits10 + 3];
        auto const Result = std::to_chars(Digits, Digits + sizeof(Digits), Value);
        if (Result.ec != std::errc{}) {
            fail();
            return *this;
        }
        return *this << std::string_view(Digits, static_cast<std::size_t>(Result.ptr - Digits));
    }

    [[nodiscard]] bool empty() const noexcept {
        return !Data || Data->empty();
    }

    [[nodiscard]] char back() const noexcept {
        return empty() ? '\0' : Data->back();
    }

    [[nodiscard]] std::size_t getCurrentPosition() const noexcept {
        return Data ? Data->size() : 0;
    }

    [[nodiscard]] bool failed() const noexcept {
        return !Data;
    }

    void fail() noexcept {
        Data.reset();
    }

    [[nodiscard]] operator std::string_view() const noexcept {
        return Data ? std::string_view{*Data} : std::string_view{};
    }

    [[nodiscard]] std::optional<std::string> take() {
        return std::move(Data);
    }

private:
    // A failed render has no output, distinct from a successful empty string.
    std::optional<std::string> Data{std::in_place};
    std::size_t Depth = 0;
    std::size_t Steps = 0;
};

} // namespace cxxdemangle::detail::msvc
