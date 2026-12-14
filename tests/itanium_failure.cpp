// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <cxxdemangle/cxxdemangle.hpp>

#include <cstddef>
#include <string_view>

namespace {
int calls{};
}

extern "C" char* __wrap___cxa_demangle(char const*, char*, ::std::size_t*, int* status) {
    ++calls;
    if (status) {
        *status = -1;
    }
    return nullptr;
}

int main() {
    auto const name = ::cxxdemangle::cstring_view{"_Z3fooi"};
    auto const slice = ::std::string_view{"_Z3fooi.extra"}.substr(0, name.view().size());
    if (::cxxdemangle::demangle(name) != name.view() || calls != 1) {
        return 1;
    }
    return ::cxxdemangle::demangle(slice) == slice && calls == 2 ? 0 : 1;
}
