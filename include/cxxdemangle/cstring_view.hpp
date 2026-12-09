// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace cxxdemangle {

/// A non-owning view whose data()[size()] is a NUL terminator.
/// The backing storage must remain alive and unmodified while the view is used.
/// A pointer must refer to a NUL-terminated string; nullptr denotes empty input.
/// Construction from a temporary std::string is deliberately disabled.
class cstring_view {
public:
    constexpr cstring_view() noexcept = default;

    constexpr explicit cstring_view(char const* text) noexcept
        : value_{text ? text : ""} {
    }

    constexpr explicit cstring_view(::std::string const& text) noexcept
        : value_{text.data(), text.size()} {
    }

    explicit cstring_view(::std::string&&) = delete;
    explicit cstring_view(::std::string const&&) = delete;

    [[nodiscard]] constexpr auto c_str() const noexcept -> char const* {
        return value_.data();
    }

    [[nodiscard]] constexpr auto data() const noexcept -> char const* {
        return value_.data();
    }

    [[nodiscard]] constexpr auto size() const noexcept -> ::std::size_t {
        return value_.size();
    }

    [[nodiscard]] constexpr auto empty() const noexcept -> bool {
        return value_.empty();
    }

    [[nodiscard]] constexpr auto view() const noexcept -> ::std::string_view {
        return value_;
    }

    [[nodiscard]] constexpr explicit operator ::std::string_view() const noexcept {
        return value_;
    }

private:
    ::std::string_view value_{""};
};

} // namespace cxxdemangle
