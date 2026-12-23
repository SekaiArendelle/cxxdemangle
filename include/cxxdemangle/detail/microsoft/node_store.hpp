//===- MicrosoftDemangleNodes.h ---------------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Modified for cxxdemangle: header-only C++23, private namespace, standard-library
// ownership/output, strict input consumption, and bounded parsing/rendering.
// See docs/llvm-origin.md and LICENSES/LLVM-exception.txt in the distribution.
//===----------------------------------------------------------------------===//

#pragma once

#include "node.hpp"
#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <utility>

namespace cxxdemangle::detail::msvc {

// Append only: deque growth preserves node pointers and views into saved strings.
class NodeStore {
    std::deque<std::string> Strings;
    std::deque<Node> Nodes;

public:
    NodeStore() = default;
    NodeStore(NodeStore const&) = delete;
    NodeStore& operator=(NodeStore const&) = delete;
    NodeStore(NodeStore&&) = delete;
    NodeStore& operator=(NodeStore&&) = delete;

    template<typename T, typename... Args>
    [[nodiscard]] Node* make(Args&&... args) {
        return &Nodes.emplace_back(std::in_place_type<T>, std::forward<Args>(args)...);
    }

    [[nodiscard]] std::size_t nodeCount() const noexcept {
        return Nodes.size();
    }

    [[nodiscard]] std::string_view save(std::string_view text) {
        return Strings.emplace_back(text);
    }
};
} // namespace cxxdemangle::detail::msvc
