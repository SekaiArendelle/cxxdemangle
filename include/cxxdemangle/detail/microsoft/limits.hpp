// Internal support for the LLVM-derived Microsoft demangler.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <cstddef>

namespace cxxdemangle::detail::msvc {

inline constexpr std::size_t MaxInputBytes = 64 * 1024;
inline constexpr std::size_t MaxOutputBytes = 1024 * 1024;
inline constexpr std::size_t MaxParseDepth = 256;
inline constexpr std::size_t MaxParseSteps = 256 * 1024;
inline constexpr std::size_t MaxNodes = 64 * 1024;

} // namespace cxxdemangle::detail::msvc
