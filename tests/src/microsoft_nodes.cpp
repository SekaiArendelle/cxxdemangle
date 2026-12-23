// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <cxxdemangle/detail/microsoft/parser.hpp>
#include <cxxdemangle/cxxdemangle.hpp>
#include <doctest/doctest.h>

#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>

namespace {
namespace ms = ::cxxdemangle::detail::msvc;
static_assert(!std::is_polymorphic_v<ms::Node>);
static_assert(!std::is_move_constructible_v<ms::Node>);
static_assert(!std::is_copy_constructible_v<ms::Node>);
static_assert(!std::is_move_constructible_v<ms::NodeStore>);

TEST_CASE("Microsoft node edges and saved names survive store growth") {
    ms::NodeStore Store;
    auto* Name = Store.make<ms::NamedIdentifierNode>();
    Name->as<ms::NamedIdentifierNode>().Name = Store.save("short");
    auto* List = Store.make<ms::NodeArrayNode>();
    List->as<ms::NodeArrayNode>().Nodes = {Name, Name};
    for (int I = 0; I < 4096; ++I) {
        auto* N = Store.make<ms::NamedIdentifierNode>();
        N->as<ms::NamedIdentifierNode>().Name = Store.save("next");
    }
    ms::OutputBuffer Buffer;
    ms::output(*List, Buffer, ms::OF_Default);
    CHECK_FALSE(Buffer.failed());
    CHECK(std::string_view{Buffer} == "short, short");
}

TEST_CASE("Microsoft RTTI decoration can be suppressed without hiding ordinary names") {
    for (auto Input :
         {std::string_view{".?AUBase@@"}, std::string_view{"??_R0?AUBase@@@8"}, std::string_view{"?x@@3HA"}}) {
        auto const Ordinary = Input.starts_with("?x");
        ms::Demangler Parser;
        auto const Root = Parser.parse(Input);
        CHECK(static_cast<bool>(Root));
        if (!Root)
            return;
        CHECK(Input.empty());
        ms::OutputBuffer Buffer;
        ms::output(**Root, Buffer, ms::OF_NoDecorativeRTTITypeDescriptor);
        CHECK(std::string_view{Buffer} == (Ordinary ? "int x" : "struct Base"));
    }
}

TEST_CASE("Microsoft thunk retains its tag after signature assignment") {
    for (auto Input : {std::string_view{"?f@C@@WBA@EAAHXZ"}, std::string_view{"??_EDerived@@$4PPPPPPPM@A@EAAPEAXI@Z"},
                       std::string_view{"?f@A@simple@@$R477PPPPPPPM@7AEXXZ"}}) {
        ms::Demangler Parser;
        auto const Root = Parser.parse(Input);
        CHECK(static_cast<bool>(Root));
        if (!Root)
            return;
        CHECK(Input.empty());
        CHECK((*Root)->kind() == ms::NodeKind::FunctionSymbol);
        if ((*Root)->kind() != ms::NodeKind::FunctionSymbol)
            return;
        auto const* Signature = (*Root)->as<ms::FunctionSymbolNode>().Signature;
        CHECK(Signature);
        if (!Signature)
            return;
        CHECK(Signature->kind() == ms::NodeKind::ThunkSignature);
    }
}

TEST_CASE("Microsoft parser distinguishes absent, present and malformed pointer authentication") {
    CHECK(::cxxdemangle::demangle_symbol("?foo@@YAXPEAH@Z") == "void __cdecl foo(int *)");
    CHECK(::cxxdemangle::demangle_symbol("?foo@@YAXPE__ptrauth20OK@AH@Z") ==
          "void __cdecl foo(int *__ptrauth(3, 1, 234))");
    for (auto const Input : {std::string_view{"?foo@@YAXPE__ptrauth20"},
                             std::string_view{"?foo@@YAXPE__ptrauth?10OK@AH@Z"}, std::string_view{"??_R0?AUBase@@@"}}) {
        auto Remaining = Input;
        ms::Demangler Parser;
        auto const Result = Parser.parse(Remaining);
        CHECK_FALSE(static_cast<bool>(Result));
        if (Result)
            return;
        CHECK(Result.error() == ms::ParseError::Invalid);
        CHECK(::cxxdemangle::demangle_symbol(Input) == Input);
    }
}

TEST_CASE("Microsoft budget errors do not produce partial output") {
    auto Encoded = std::string{"?f@@YAX"};
    for (int I = 0; I < 300; ++I)
        Encoded += "PA";
    Encoded += "X@Z";
    std::string_view Remaining{Encoded};
    ms::Demangler Parser;
    auto const Result = Parser.parse(Remaining);
    CHECK_FALSE(static_cast<bool>(Result));
    if (Result)
        return;
    CHECK(Result.error() == ms::ParseError::Budget);
    ms::OutputBuffer Buffer;
    Buffer << std::string(ms::MaxOutputBytes, 'x');
    CHECK_FALSE(Buffer.failed());
    Buffer << '!' << "tail";
    CHECK_FALSE(Buffer.take().has_value());
    ms::OutputBuffer Empty;
    CHECK(Empty.take().has_value());
}

TEST_CASE("Failed template rendering is propagated even for discarded auto NTTP types") {
    // A short encoding expands past the output budget during name memorization.
    // The deduced type itself is not printed in the final declaration.
    auto Input = std::string{"??$f@$MV?$T@V"} + std::string(2048, 'A') + "@@";
    for (int I = 0; I < 600; ++I)
        Input += "V1@";
    Input += "@@00@@YAXXZ";
    auto Remaining = std::string_view{Input};
    ms::Demangler Parser;
    auto const Result = Parser.parse(Remaining);
    CHECK_FALSE(static_cast<bool>(Result));
    if (!Result)
        CHECK(Result.error() == ms::ParseError::Rendering);
    CHECK(::cxxdemangle::demangle_symbol(Input) == Input);
}
} // namespace
