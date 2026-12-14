// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include "cstring_view.hpp"
#include "detail/microsoft.hpp"

#include <cstdlib>
#include <string>
#include <string_view>

#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    #include <cxxabi.h>
#endif

namespace cxxdemangle {

namespace detail {
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
struct cxa_buffer_guard {
    char* const data;

    explicit cxa_buffer_guard(::cxxdemangle::cstring_view name) noexcept
        : data{::__cxxabiv1::__cxa_demangle(name.c_str(), nullptr, nullptr, nullptr)} {
    }

    cxa_buffer_guard(cxa_buffer_guard const&) = delete;
    auto operator=(cxa_buffer_guard const&) -> cxa_buffer_guard& = delete;

    ~cxa_buffer_guard() noexcept {
        ::std::free(data);
    }
};

[[nodiscard]] inline auto demangle_itanium(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    auto const buffer = cxa_buffer_guard{name};
    return buffer.data ? ::std::string{buffer.data} : ::std::string{name.view()};
}

[[nodiscard]] inline auto demangle_itanium(::std::string_view name) noexcept -> ::std::string {
    auto const terminated = ::std::string{name};
    return ::cxxdemangle::detail::demangle_itanium(::cxxdemangle::cstring_view{terminated});
}
#endif

[[nodiscard]] constexpr auto is_valid_input(::std::string_view name) noexcept -> bool {
    return !name.empty() && name.find('\0') == ::std::string_view::npos;
}

template<typename View>
[[nodiscard]] inline auto demangle_symbol(View name) noexcept -> ::std::string {
    auto const view = static_cast<::std::string_view>(name);
    if (!::cxxdemangle::detail::is_valid_input(view)) {
        return ::std::string{view};
    }
    if (view.starts_with('?')) {
        return ::cxxdemangle::detail::demangle_microsoft(view);
    }
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    if (view.starts_with("_Z")) {
        return ::cxxdemangle::detail::demangle_itanium(name);
    }
#endif
    return ::std::string{view};
}

template<typename View>
[[nodiscard]] inline auto demangle_type(View name) noexcept -> ::std::string {
    auto const view = static_cast<::std::string_view>(name);
    if (!::cxxdemangle::detail::is_valid_input(view)) {
        return ::std::string{view};
    }
    if (view.starts_with('.')) {
        return ::cxxdemangle::detail::demangle_microsoft(view);
    }
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    if (!view.starts_with('?') && !view.starts_with("_Z")) {
        return ::cxxdemangle::detail::demangle_itanium(name);
    }
#endif
    return ::std::string{view};
}

} // namespace detail

/// Decode a Microsoft (?) or Itanium (_Z) symbol. Other inputs are returned unchanged.
[[nodiscard]] inline auto demangle(::std::string_view name) noexcept -> ::std::string {
    return ::cxxdemangle::detail::demangle_symbol(name);
}

/// Avoid the Itanium input copy for NUL-terminated storage.
[[nodiscard]] inline auto demangle(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    return ::cxxdemangle::detail::demangle_symbol(name);
}

[[nodiscard]] inline auto demangle(char const* name) noexcept -> ::std::string {
    return ::cxxdemangle::demangle(::cxxdemangle::cstring_view{name});
}

/// Decode a Microsoft RTTI raw name (.) or an Itanium type encoding. Symbols pass through unchanged.
[[nodiscard]] inline auto demangle_type(::std::string_view name) noexcept -> ::std::string {
    return ::cxxdemangle::detail::demangle_type(name);
}

/// Avoid the Itanium input copy for NUL-terminated storage.
[[nodiscard]] inline auto demangle_type(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    return ::cxxdemangle::detail::demangle_type(name);
}

[[nodiscard]] inline auto demangle_type(char const* name) noexcept -> ::std::string {
    return ::cxxdemangle::demangle_type(::cxxdemangle::cstring_view{name});
}

} // namespace cxxdemangle
