// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include "../cstring_view.hpp"

#include <string>
#include <string_view>

#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    #include <cstdlib>
    #include <cxxabi.h>

namespace cxxdemangle::detail {

struct cxa_buffer_guard {
    char* const data;

    explicit cxa_buffer_guard(::cxxdemangle::cstring_view name) noexcept
        : data{::abi::__cxa_demangle(name.c_str(), nullptr, nullptr, nullptr)} {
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

} // namespace cxxdemangle::detail

#else

namespace cxxdemangle::detail {

[[nodiscard]] inline auto demangle_itanium(::cxxdemangle::cstring_view name) noexcept -> ::std::string {
    return ::std::string{name.view()};
}

[[nodiscard]] inline auto demangle_itanium(::std::string_view name) noexcept -> ::std::string {
    return ::std::string{name};
}

} // namespace cxxdemangle::detail

#endif
