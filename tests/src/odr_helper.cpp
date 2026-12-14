// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <cxxdemangle/cxxdemangle.hpp>

#include <string>

[[nodiscard]] auto odr_demangle_from_other_translation_unit() noexcept -> std::string {
    return ::cxxdemangle::demangle_symbol("?add@@YAHHH@Z");
}
