// Internal support for the LLVM-derived Microsoft demangler.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <charconv>
#include <concepts>
#include <cstddef>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace cxxdemangle::detail::msvc {

inline constexpr std::size_t MaxInputBytes = 64 * 1024;
inline constexpr std::size_t MaxOutputBytes = 1024 * 1024;
inline constexpr std::size_t MaxParseDepth = 256;
inline constexpr std::size_t MaxParseSteps = 256 * 1024;
inline constexpr std::size_t MaxNodes = 64 * 1024;

[[nodiscard]] constexpr bool isAsciiDigit(char C) noexcept {
    return C >= '0' && C <= '9';
}

[[nodiscard]] constexpr bool isAsciiAlnum(char C) noexcept {
    return isAsciiDigit(C) || (C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z');
}

[[nodiscard]] constexpr bool startsWith(std::string_view S, char Prefix) noexcept {
    return S.starts_with(Prefix);
}

[[nodiscard]] constexpr bool startsWith(std::string_view S, std::string_view Prefix) noexcept {
    return S.starts_with(Prefix);
}

// Unlike string_view::front(), this is also defined on a truncated encoding.
[[nodiscard]] constexpr char popFront(std::string_view& S) noexcept {
    if (S.empty())
        return '\0';
    char const Result = S.front();
    S.remove_prefix(1);
    return Result;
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
            Active = !OB.Failed && OB.Depth < MaxParseDepth && OB.Steps < MaxParseSteps;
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
        if (Failed)
            return *this;
        if (Text.size() > MaxOutputBytes - Data.size()) {
            fail();
            return *this;
        }
        Data.append(Text);
        return *this;
    }

    OutputBuffer& operator<<(char C) {
        return *this << std::string_view(&C, 1);
    }

    template<std::integral T>
        requires (!std::same_as<T, char> && !std::same_as<T, bool>)
    OutputBuffer& operator<<(T Value) {
        if (Failed)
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
        return Data.empty();
    }

    [[nodiscard]] char back() const noexcept {
        return Data.empty() ? '\0' : Data.back();
    }

    [[nodiscard]] std::size_t getCurrentPosition() const noexcept {
        return Data.size();
    }

    [[nodiscard]] bool failed() const noexcept {
        return Failed;
    }

    void fail() noexcept {
        Failed = true;
    }

    [[nodiscard]] operator std::string_view() const noexcept {
        return Data;
    }

    [[nodiscard]] std::string take() {
        if (Failed)
            return {};
        return std::move(Data);
    }

private:
    std::string Data;
    std::size_t Depth = 0;
    std::size_t Steps = 0;
    bool Failed = false;
};

} // namespace cxxdemangle::detail::msvc
