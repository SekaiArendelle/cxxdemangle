// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include "cstring_view.hpp"
#include "detail/microsoft.hpp"

#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <string_view>

#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    #include <cxxabi.h>
#endif

namespace cxxdemangle {

#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
namespace detail {
struct cxa_buffer_deleter {
    void operator()(char* buffer) const noexcept {
        ::std::free(buffer);
    }
};

[[nodiscard]] inline auto demangle_itanium(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    auto status = int{};
    auto buffer = ::std::unique_ptr<char, cxa_buffer_deleter>{
        ::__cxxabiv1::__cxa_demangle(name.c_str(), nullptr, nullptr, ::std::addressof(status))};
    if (status == -1) [[unlikely]] {
        ::std::terminate();
    }
    if (status == 0 && buffer) {
        return ::std::string{buffer.get()};
    }
    return ::std::string{name.view()};
}
} // namespace detail
#endif

/// Return an owning, human-readable C++ symbol or type name.
///
/// Microsoft ABI symbols (including RTTI raw type names) are decoded on every
/// host. Itanium symbols and type encodings use __cxa_demangle when the host
/// provides <cxxabi.h>. Otherwise they are returned unchanged.
///
/// Empty, unrecognized, malformed, embedded-NUL, or resource-limited input is
/// returned byte-for-byte unchanged. The view need not be NUL-terminated.
/// Allocation failure terminates. Compile with exceptions disabled.
/// No I/O or shared mutable state is used.
[[nodiscard]] inline auto demangle(::std::string_view name) noexcept -> ::std::string {
    if (name.empty() || name.find('\0') != ::std::string_view::npos) {
        return ::std::string{name};
    }
    if (name.starts_with('?') || name.starts_with('.')) {
        return ::cxxdemangle::detail::demangle_microsoft(name);
    }
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    auto const terminated = ::std::string{name};
    return ::cxxdemangle::detail::demangle_itanium(::cxxdemangle::cstring_view{terminated});
#else
    return ::std::string{name};
#endif
}

/// Avoid the Itanium input copy when the caller has NUL-terminated storage.
[[nodiscard]] inline auto demangle(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    auto const view = name.view();
    if (view.empty() || view.find('\0') != ::std::string_view::npos) {
        return ::std::string{view};
    }
    if (view.starts_with('?') || view.starts_with('.')) {
        return ::cxxdemangle::detail::demangle_microsoft(view);
    }
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    return ::cxxdemangle::detail::demangle_itanium(name);
#else
    return ::std::string{view};
#endif
}

/// Convenience overload for string literals and C API/type_info names.
[[nodiscard]] inline auto demangle(char const* name) noexcept -> ::std::string {
    return ::cxxdemangle::demangle(::cxxdemangle::cstring_view{name});
}

} // namespace cxxdemangle
