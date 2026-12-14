#include <cxxdemangle.hpp>
#include <string>

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    #error "The installed interface target must disable exceptions"
#endif

int main() {
    return ::cxxdemangle::demangle_symbol("?add@@YAHHH@Z") == "int __cdecl add(int, int)" ? 0 : 1;
}
