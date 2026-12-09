// Private entry point for the LLVM-derived Microsoft ABI demangler.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include "microsoft_parser.hpp"

#include <string>
#include <string_view>

namespace cxxdemangle::detail {

// An owning copy of Input is returned for malformed, unsupported, unrecognized,
// or over-budget encodings. The parser and its AST never outlive this call.
[[nodiscard]] inline std::string demangle_microsoft(std::string_view Input) noexcept {
    if (Input.empty() || Input.size() > msvc::MaxInputBytes || Input.find('\0') != std::string_view::npos ||
        (!Input.starts_with('?') && !Input.starts_with('.')))
        return std::string(Input);

    msvc::Demangler Parser;
    auto Remaining = Input;
    auto const* AST = Parser.parse(Remaining);
    if (Parser.Error || !AST || !Remaining.empty())
        return std::string(Input);

    msvc::OutputBuffer Output;
    AST->output(Output, msvc::OF_Default);
    if (Output.failed())
        return std::string(Input);
    return Output.take();
}

} // namespace cxxdemangle::detail
