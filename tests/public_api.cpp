// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <cxxdemangle/cxxdemangle.hpp>
#include <cxxdemangle.hpp>
#include <doctest/doctest.h>

#include <concepts>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <ostream>

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    #error "Library tests must be compiled with C++ exceptions disabled"
#endif

static_assert(noexcept(::cxxdemangle::demangle_symbol(::std::string_view{})));
static_assert(noexcept(::cxxdemangle::demangle_symbol(::cxxdemangle::cstring_view{})));
static_assert(noexcept(::cxxdemangle::demangle_symbol("?add@@YAHHH@Z")));
static_assert(::std::same_as<decltype(::cxxdemangle::demangle_symbol(::std::string_view{})), ::std::string>);
static_assert(!::std::constructible_from<::cxxdemangle::cstring_view, ::std::string&&>);
static_assert(!::std::constructible_from<::cxxdemangle::cstring_view, ::std::string const&&>);
static_assert(!::std::constructible_from<::cxxdemangle::cstring_view, ::std::string_view>);
static_assert(::std::same_as<decltype(::cxxdemangle::demangle_symbol(::std::string{})), ::std::string>);
static_assert(::cxxdemangle::cstring_view{}.c_str()[0] == '\0');
static_assert(::cxxdemangle::cstring_view{"abc"}.size() == 3);

TEST_CASE("cstring_view retains a valid NUL-terminated backing store") {
    auto const empty = ::cxxdemangle::cstring_view{};
    CHECK(empty.empty());
    CHECK(empty.data()[empty.size()] == '\0');
    CHECK(::cxxdemangle::demangle_symbol(empty).empty());
    CHECK(::cxxdemangle::demangle_symbol(nullptr).empty());

    auto const storage = ::std::string{"?add@@YAHHH@Z"};
    auto const name = ::cxxdemangle::cstring_view{storage};
    CHECK(name.data() == storage.data());
    CHECK(name.view() == storage);
    CHECK(name.data()[name.size()] == '\0');
    CHECK(::cxxdemangle::demangle_symbol(name) == "int __cdecl add(int, int)");
    CHECK(::cxxdemangle::demangle_symbol(storage) == "int __cdecl add(int, int)");
    CHECK(::cxxdemangle::demangle_symbol(::std::string{"?add@@YAHHH@Z"}) == "int __cdecl add(int, int)");
}

TEST_CASE("string_view overload respects the view boundary and returns owning storage") {
    auto storage = ::std::string{"?add@@YAHHH@Ztrailing"};
    auto result = ::cxxdemangle::demangle_symbol(
        ::std::string_view{storage}.substr(0, ::std::string_view{"?add@@YAHHH@Z"}.size()));
    CHECK(result == "int __cdecl add(int, int)");
    storage.assign("overwritten");
    CHECK(result == "int __cdecl add(int, int)");

    auto const bytes = ::std::string{"?add@@YAHHH@Z\0extra", 19};
    CHECK(::cxxdemangle::demangle_symbol(::std::string_view{bytes}) == bytes);
    CHECK(::cxxdemangle::demangle_symbol(::cxxdemangle::cstring_view{bytes}) == bytes);
}

static_assert(noexcept(::cxxdemangle::demangle_type(::std::string_view{})));
static_assert(noexcept(::cxxdemangle::demangle_type(::cxxdemangle::cstring_view{})));
static_assert(noexcept(::cxxdemangle::demangle_type("i")));

TEST_CASE("Symbols and raw type names use separate entry points") {
    CHECK(::cxxdemangle::demangle_symbol("i") == "i");
    CHECK(::cxxdemangle::demangle_symbol("f") == "f");
    CHECK(::cxxdemangle::demangle_symbol(::std::string_view{"Pi"}) == "Pi");
    CHECK(::cxxdemangle::demangle_symbol(".?AVFoo@@") == ".?AVFoo@@");
    CHECK(::cxxdemangle::demangle_type("?add@@YAHHH@Z") == "?add@@YAHHH@Z");
    CHECK(::cxxdemangle::demangle_type("_Z3fooi") == "_Z3fooi");
    CHECK(::cxxdemangle::demangle_type(nullptr).empty());
    auto const bytes = ::std::string{".H\0extra", 8};
    CHECK(::cxxdemangle::demangle_type(::std::string_view{bytes}) == bytes);
    CHECK(::cxxdemangle::demangle_type(::cxxdemangle::cstring_view{bytes}) == bytes);
}

TEST_CASE("Decoded type names own their storage") {
    auto storage = ::std::string{".Hextra"};
    auto const result = ::cxxdemangle::demangle_type(::std::string_view{storage}.substr(0, 2));
    storage.assign("overwritten");
    CHECK(result == "int `RTTI Type Descriptor Name'");
}

TEST_CASE("Itanium typeinfo names and unavailable runtimes") {
    auto const slice = ::std::string_view{"Piextra"}.substr(0, 2);
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    CHECK(::cxxdemangle::demangle_type(typeid(int).name()) == "int");
    CHECK(::cxxdemangle::demangle_type(typeid(void*).name()) == "void*");
    CHECK(::cxxdemangle::demangle_type(slice) == "int*");
#else
    CHECK(::cxxdemangle::demangle_type(slice) == slice);
    CHECK(::cxxdemangle::demangle_symbol("_Z3fooi") == "_Z3fooi");
#endif
}

TEST_CASE("NUL-terminated Itanium input and sliced input have the same result") {
    auto const terminated = ::std::string{"_Z3fooi"};
    auto const sliced = ::std::string_view{"_Z3fooiextra"}.substr(0, 7);
#if !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    auto const expected = ::std::string{"foo(int)"};
#else
    auto const expected = terminated;
#endif
    CHECK(::cxxdemangle::demangle_symbol(::cxxdemangle::cstring_view{terminated}) == expected);
    CHECK(::cxxdemangle::demangle_symbol(terminated.c_str()) == expected);
    CHECK(::cxxdemangle::demangle_symbol(sliced) == expected);
    CHECK(::cxxdemangle::demangle_symbol(::cxxdemangle::cstring_view{"a normal name"}) == "a normal name");
}
