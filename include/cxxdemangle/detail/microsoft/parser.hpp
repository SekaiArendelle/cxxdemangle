//===------------------------- MicrosoftDemangle.h --------------*- C++ -*-===//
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

#include "node_store.hpp"
#include "output.hpp"
#include "result.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace cxxdemangle::detail::msvc {

struct BackrefContext {
    static constexpr size_t Max = 10;

    Node* FunctionParams[Max]{};
    size_t FunctionParamCount = 0;

    // The first 10 BackReferences in a mangled name can be back-referenced by
    // special name @[0-9]. This is a storage for the first 10 BackReferences.
    Node* Names[Max]{};
    size_t NamesCount = 0;
};

// Template arguments have their own reference table, including on early exits.
class BackrefScope {
    BackrefContext& Current;
    BackrefContext Saved;

public:
    explicit constexpr BackrefScope(BackrefContext& Context) noexcept
        : Current{Context},
          Saved{std::exchange(Context, BackrefContext{})} {
    }

    constexpr ~BackrefScope() noexcept {
        Current = Saved;
    }

    BackrefScope(BackrefScope const&) = delete;
    BackrefScope& operator=(BackrefScope const&) = delete;
};

enum class QualifierMangleMode {
    Drop,
    Mangle,
    Result
};

enum NameBackrefBehavior : uint8_t {
    NBB_None = 0, // don't save any names as backrefs.
    NBB_Template = 1 << 0, // save template instanations.
    NBB_Simple = 1 << 1, // save simple names.
};

enum class FunctionIdentifierCodeGroup {
    Basic,
    Under,
    DoubleUnder
};

// Each parser owns the graph and saved names for a single demangling call.
class Demangler {
public:
    Demangler() = default;
    ~Demangler() = default;

    // A successful parse may leave a suffix for the enclosing grammar rule.
    [[nodiscard]] ParseResult<Node*> parse(std::string_view& MangledName);

private:
    [[nodiscard]] ParseResult<Node*> demangleEncodedSymbol(std::string_view& MangledName, Node* QN);
    [[nodiscard]] ParseResult<Node*> demangleDeclarator(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleMD5Name(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleTypeinfoName(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> demangleVariableEncoding(std::string_view& MangledName, StorageClass SC);
    [[nodiscard]] ParseResult<Node*> demangleFunctionEncoding(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Qualifiers> demanglePointerExtQualifiers(std::string_view& MangledName);

    [[nodiscard]] ParseResult<bool> isMemberPointer(std::string_view MangledName);

    [[nodiscard]] ParseResult<std::optional<PointerAuthQualifierNode::ArgArray>> demanglePointerAuthQualifier(
        std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> createPointerAuthQualifier(std::string_view& MangledName);

    // Parser functions. This is a recursive-descent parser.
    [[nodiscard]] ParseResult<Node*> demangleType(std::string_view& MangledName, QualifierMangleMode QMM);
    [[nodiscard]] ParseResult<Node*> demangleUnqualifiedType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Parsed> parseThunkOffsets(std::string_view& MangledName, char Specifier,
                                                        TemplateParameterReferenceNode& Ref);
    [[nodiscard]] ParseResult<Node*> demanglePrimitiveType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleCustomType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleClassType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demanglePointerType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleMemberPointerType(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleFunctionType(std::string_view& MangledName, bool HasThisQuals);

    [[nodiscard]] ParseResult<Node*> demangleArrayType(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> demangleFunctionParameterList(std::string_view& MangledName, bool& IsVariadic);
    [[nodiscard]] ParseResult<Node*> demangleTemplateParameterList(std::string_view& MangledName);

    [[nodiscard]] ParseResult<std::pair<uint64_t, bool>> demangleNumber(std::string_view& MangledName);
    [[nodiscard]] ParseResult<uint64_t> demangleUnsigned(std::string_view& MangledName);
    [[nodiscard]] ParseResult<int64_t> demangleSigned(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Parsed> memorizeString(std::string_view s);
    [[nodiscard]] ParseResult<Parsed> memorizeIdentifier(Node* Identifier);

    /// Allocate a copy of \p Borrowed into memory that we own.
    [[nodiscard]] ParseResult<std::string_view> copyString(OutputBuffer const& Buffer);

    [[nodiscard]] ParseResult<Node*> demangleFullyQualifiedTypeName(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleFullyQualifiedSymbolName(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> demangleUnqualifiedTypeName(std::string_view& MangledName, bool Memorize);
    [[nodiscard]] ParseResult<Node*> demangleUnqualifiedSymbolName(std::string_view& MangledName,
                                                                   NameBackrefBehavior NBB);

    [[nodiscard]] ParseResult<Node*> demangleNameScopeChain(std::string_view& MangledName, Node* UnqualifiedName);
    [[nodiscard]] ParseResult<Node*> demangleNameScopePiece(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> demangleBackRefName(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleTemplateInstantiationName(std::string_view& MangledName,
                                                                       NameBackrefBehavior NBB);
    [[nodiscard]] ParseResult<IntrinsicFunctionKind> translateIntrinsicFunctionCode(char CH,
                                                                                    FunctionIdentifierCodeGroup Group);
    [[nodiscard]] ParseResult<Node*> demangleFunctionIdentifierCode(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleFunctionIdentifierCode(std::string_view& MangledName,
                                                                    FunctionIdentifierCodeGroup Group);
    [[nodiscard]] ParseResult<Node*> demangleStructorIdentifier(std::string_view& MangledName, bool IsDestructor);
    [[nodiscard]] ParseResult<Node*> demangleConversionOperatorIdentifier(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleLiteralOperatorIdentifier(std::string_view& MangledName);

    [[nodiscard]] ParseResult<Node*> demangleSpecialIntrinsic(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleSpecialTableSymbolNode(std::string_view& MangledName,
                                                                    SpecialIntrinsicKind SIK);
    [[nodiscard]] ParseResult<Node*> demangleLocalStaticGuard(std::string_view& MangledName, bool IsThread);
    [[nodiscard]] ParseResult<Node*> demangleUntypedVariable(NodeStore& Arena, std::string_view& MangledName,
                                                             std::string_view VariableName);
    [[nodiscard]] ParseResult<Node*> demangleRttiBaseClassDescriptorNode(NodeStore& Arena,
                                                                         std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleInitFiniStub(std::string_view& MangledName, bool IsDestructor);

    [[nodiscard]] ParseResult<Node*> demangleSimpleName(std::string_view& MangledName, bool Memorize);
    [[nodiscard]] ParseResult<Node*> demangleAnonymousNamespaceName(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleLocallyScopedNamePiece(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleStringLiteral(std::string_view& MangledName);
    [[nodiscard]] ParseResult<Node*> demangleVcallThunkNode(std::string_view& MangledName);

    [[nodiscard]] ParseResult<std::string_view> demangleSimpleString(std::string_view& MangledName, bool Memorize);

    [[nodiscard]] ParseResult<FuncClass> demangleFunctionClass(std::string_view& MangledName);
    [[nodiscard]] ParseResult<CallingConv> demangleCallingConvention(std::string_view& MangledName);
    [[nodiscard]] ParseResult<StorageClass> demangleVariableStorageClass(std::string_view& MangledName);
    [[nodiscard]] ParseResult<bool> demangleThrowSpecification(std::string_view& MangledName);
    [[nodiscard]] ParseResult<wchar_t> demangleWcharLiteral(std::string_view& MangledName);
    [[nodiscard]] ParseResult<uint8_t> demangleCharLiteral(std::string_view& MangledName);
    [[nodiscard]] ParseResult<std::pair<Qualifiers, bool>> demangleQualifiers(std::string_view& MangledName);

    // Each parsing call charges work and depth; the entry point also limits input.
    class ParseScope {
    public:
        explicit ParseScope(Demangler& D)
            : Parser(D) {
            Active = D.Depth < MaxParseDepth && D.Steps < MaxParseSteps && D.Arena.nodeCount() < MaxNodes;
            if (Active) {
                ++D.Depth;
                ++D.Steps;
            }
        }

        ~ParseScope() {
            if (Active)
                --Parser.Depth;
        }

        ParseScope(ParseScope const&) = delete;
        ParseScope& operator=(ParseScope const&) = delete;

        [[nodiscard]] explicit operator bool() const {
            return Active;
        }

    private:
        Demangler& Parser;
        bool Active = false;
    };

    std::size_t Depth = 0;
    std::size_t Steps = 0;
    std::size_t SavedBytes = 0;
    NodeStore Arena;

    // A single type uses one global back-ref table for all function params.
    // This means back-refs can even go "into" other types.  Examples:
    //
    //  // Second int* is a back-ref to first.
    //  void foo(int *, int*);
    //
    //  // Second int* is not a back-ref to first (first is not a function param).
    //  int* foo(int*);
    //
    //  // Second int* is a back-ref to first (ALL function types share the same
    //  // back-ref map.
    //  using F = void(*)(int*);
    //  F G(int *);
    BackrefContext Backrefs;
};

[[nodiscard]] constexpr bool startsWith(std::string_view S, char Prefix) noexcept {
    return S.starts_with(Prefix);
}

[[nodiscard]] constexpr bool startsWith(std::string_view S, std::string_view Prefix) noexcept {
    return S.starts_with(Prefix);
}

// Unlike string_view::front(), this is also defined on a truncated encoding.
[[nodiscard]] constexpr char popFront(std::string_view& S) noexcept {
    if (S.empty())
        return '\0';
    char const Result = S.front();
    S.remove_prefix(1);
    return Result;
}

[[nodiscard]] constexpr bool startsWithDigit(std::string_view S) {
    return !S.empty() && isAsciiDigit(S.front());
}

inline bool consumeFront(std::string_view& S, char C) {
    if (!startsWith(S, C))
        return false;
    S.remove_prefix(1);
    return true;
}

inline bool consumeFront(std::string_view& S, std::string_view C) {
    if (!startsWith(S, C))
        return false;
    S.remove_prefix(C.size());
    return true;
}

inline bool consumeFront(std::string_view& S, std::string_view PrefixA, std::string_view PrefixB, bool A) {
    const std::string_view& Prefix = A ? PrefixA : PrefixB;
    return consumeFront(S, Prefix);
}

inline bool startsWith(std::string_view S, std::string_view PrefixA, std::string_view PrefixB, bool A) {
    const std::string_view& Prefix = A ? PrefixA : PrefixB;
    return startsWith(S, Prefix);
}

[[nodiscard]] inline ParseResult<bool> Demangler::isMemberPointer(std::string_view MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    char const F = popFront(MangledName);
    switch (F) {
    case '$':
        // This is probably an rvalue reference (e.g. $$Q), and you cannot have an
        // rvalue reference to a member.
        return false;
    case 'A':
        // 'A' indicates a reference, and you cannot have a reference to a member
        // function or member.
        return false;
    case 'P':
    case 'Q':
    case 'R':
    case 'S':
        // These 4 values indicate some kind of pointer, but we still don't know
        // what.
        break;
    default:
        // isMemberPointer() is called only if isPointerType() returns true,
        // and it rejects other prefixes.
        return ParseError::Invalid;
    }

    // If it starts with a number, then 6 indicates a non-member function
    // pointer, and 8 indicates a member function pointer.
    if (startsWithDigit(MangledName)) {
        if (MangledName[0] != '6' && MangledName[0] != '8') {
            return ParseError::Invalid;
        }
        return (MangledName[0] == '8');
    }

    // Remove ext qualifiers since those can appear on either type and are
    // therefore not indicative.
    consumeFront(MangledName, 'E'); // 64-bit
    consumeFront(MangledName, 'I'); // restrict
    consumeFront(MangledName, 'F'); // unaligned
    auto const PointerAuthQualifierResult = demanglePointerAuthQualifier(MangledName);
    if (!PointerAuthQualifierResult)
        return PointerAuthQualifierResult.error();

    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    // The next value should be either ABCD (non-member) or QRST (member).
    switch (MangledName.front()) {
    case 'A':
    case 'B':
    case 'C':
    case 'D':
        return false;
    case 'Q':
    case 'R':
    case 'S':
    case 'T':
        return true;
    default:
        return ParseError::Invalid;
    }
}

inline SpecialIntrinsicKind consumeSpecialIntrinsicKind(std::string_view& MangledName) {
    if (consumeFront(MangledName, "?_7"))
        return SpecialIntrinsicKind::Vftable;
    if (consumeFront(MangledName, "?_8"))
        return SpecialIntrinsicKind::Vbtable;
    if (consumeFront(MangledName, "?_9"))
        return SpecialIntrinsicKind::VcallThunk;
    if (consumeFront(MangledName, "?_A"))
        return SpecialIntrinsicKind::Typeof;
    if (consumeFront(MangledName, "?_B"))
        return SpecialIntrinsicKind::LocalStaticGuard;
    if (consumeFront(MangledName, "?_C"))
        return SpecialIntrinsicKind::StringLiteralSymbol;
    if (consumeFront(MangledName, "?_P"))
        return SpecialIntrinsicKind::UdtReturning;
    if (consumeFront(MangledName, "?_R0"))
        return SpecialIntrinsicKind::RttiTypeDescriptor;
    if (consumeFront(MangledName, "?_R1"))
        return SpecialIntrinsicKind::RttiBaseClassDescriptor;
    if (consumeFront(MangledName, "?_R2"))
        return SpecialIntrinsicKind::RttiBaseClassArray;
    if (consumeFront(MangledName, "?_R3"))
        return SpecialIntrinsicKind::RttiClassHierarchyDescriptor;
    if (consumeFront(MangledName, "?_R4"))
        return SpecialIntrinsicKind::RttiCompleteObjLocator;
    if (consumeFront(MangledName, "?_S"))
        return SpecialIntrinsicKind::LocalVftable;
    if (consumeFront(MangledName, "?__E"))
        return SpecialIntrinsicKind::DynamicInitializer;
    if (consumeFront(MangledName, "?__F"))
        return SpecialIntrinsicKind::DynamicAtexitDestructor;
    if (consumeFront(MangledName, "?__J"))
        return SpecialIntrinsicKind::LocalStaticThreadGuard;
    return SpecialIntrinsicKind::None;
}

inline bool startsWithLocalScopePattern(std::string_view S) {
    if (!consumeFront(S, '?'))
        return false;

    size_t End = S.find('?');
    if (End == std::string_view::npos)
        return false;
    std::string_view Candidate = S.substr(0, End);
    if (Candidate.empty())
        return false;

    // \?[0-9]\?
    // ?@? is the discriminator 0.
    if (Candidate.size() == 1)
        return Candidate[0] == '@' || (Candidate[0] >= '0' && Candidate[0] <= '9');

    // If it's not 0-9, then it's an encoded number terminated with an @
    if (Candidate.back() != '@')
        return false;
    Candidate.remove_suffix(1);

    // An encoded number starts with B-P and all subsequent digits are in A-P.
    // Note that the reason the first digit cannot be A is two fold.  First, it
    // would create an ambiguity with ?A which delimits the beginning of an
    // anonymous namespace.  Second, A represents 0, and you don't start a multi
    // digit number with a leading 0.  Presumably the anonymous namespace
    // ambiguity is also why single digit encoded numbers use 0-9 rather than A-J.
    if (Candidate[0] < 'B' || Candidate[0] > 'P')
        return false;
    Candidate.remove_prefix(1);
    while (!Candidate.empty()) {
        if (Candidate[0] < 'A' || Candidate[0] > 'P')
            return false;
        Candidate.remove_prefix(1);
    }

    return true;
}

inline bool isTagType(std::string_view S) {
    if (S.empty())
        return false;
    switch (S.front()) {
    case 'T': // union
    case 'U': // struct
    case 'V': // class
    case 'W': // enum
        return true;
    }
    return false;
}

inline bool isCustomType(std::string_view S) {
    return S.starts_with('?');
}

inline bool isPointerType(std::string_view S) {
    if (S.empty())
        return false;
    if (startsWith(S, "$$Q")) // foo &&
        return true;

    switch (S.front()) {
    case 'A': // foo &
    case 'P': // foo *
    case 'Q': // foo *const
    case 'R': // foo *volatile
    case 'S': // foo *const volatile
        return true;
    }
    return false;
}

inline bool isArrayType(std::string_view S) {
    return S.starts_with('Y');
}

inline bool isFunctionType(std::string_view S) {
    return startsWith(S, "$$A8@@") || startsWith(S, "$$A6");
}

inline FunctionRefQualifier demangleFunctionRefQualifier(std::string_view& MangledName) {
    if (consumeFront(MangledName, 'G'))
        return FunctionRefQualifier::Reference;
    else if (consumeFront(MangledName, 'H'))
        return FunctionRefQualifier::RValueReference;
    return FunctionRefQualifier::None;
}

inline std::pair<Qualifiers, PointerAffinity> demanglePointerCVQualifiers(std::string_view& MangledName) {
    if (consumeFront(MangledName, "$$Q"))
        return std::make_pair(Q_None, PointerAffinity::RValueReference);

    char const F = popFront(MangledName);
    switch (F) {
    case 'A':
        return std::make_pair(Q_None, PointerAffinity::Reference);
    case 'P':
        return std::make_pair(Q_None, PointerAffinity::Pointer);
    case 'Q':
        return std::make_pair(Q_Const, PointerAffinity::Pointer);
    case 'R':
        return std::make_pair(Q_Volatile, PointerAffinity::Pointer);
    case 'S':
        return std::make_pair(Q_ConstVolatile, PointerAffinity::Pointer);
    }
    // This function is only called if isPointerType() returns true,
    // and it only returns true for the six cases listed above.
    return {};
}

[[nodiscard]] inline ParseResult<std::string_view> Demangler::copyString(OutputBuffer const& Buffer) {
    if (Buffer.failed())
        return ParseError::Rendering;
    std::string_view const Borrowed{Buffer};
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (Borrowed.size() > MaxOutputBytes - SavedBytes) {
        return ParseError::Budget;
    }
    SavedBytes += Borrowed.size();
    return Arena.save(Borrowed);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleSpecialTableSymbolNode(std::string_view& MangledName,
                                                                                  SpecialIntrinsicKind K) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* NI = Arena.make<NamedIdentifierNode>();
    switch (K) {
    case SpecialIntrinsicKind::Vftable:
        NI->as<NamedIdentifierNode>().Name = "`vftable'";
        break;
    case SpecialIntrinsicKind::Vbtable:
        NI->as<NamedIdentifierNode>().Name = "`vbtable'";
        break;
    case SpecialIntrinsicKind::LocalVftable:
        NI->as<NamedIdentifierNode>().Name = "`local vftable'";
        break;
    case SpecialIntrinsicKind::RttiCompleteObjLocator:
        NI->as<NamedIdentifierNode>().Name = "`RTTI Complete Object Locator'";
        break;
    default:
        return ParseError::Invalid;
    }
    auto const QNResult = demangleNameScopeChain(MangledName, NI);
    if (!QNResult)
        return QNResult.error();
    Node* QN = *QNResult;
    Node* STSN = Arena.make<SpecialTableSymbolNode>();
    STSN->symbol().Name = QN;
    bool IsMember = false;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }
    char Front = MangledName.front();
    MangledName.remove_prefix(1);
    if (Front != '6' && Front != '7') {
        return ParseError::Invalid;
    }

    auto const QualifiersResult = demangleQualifiers(MangledName);
    if (!QualifiersResult)
        return QualifiersResult.error();
    std::tie(STSN->as<SpecialTableSymbolNode>().Quals, IsMember) = *QualifiersResult;

    std::vector<Node*> Targets;
    while (!consumeFront(MangledName, '@')) {
        auto const QNResult = demangleFullyQualifiedTypeName(MangledName);
        if (!QNResult)
            return QNResult.error();
        Targets.push_back(*QNResult);
    }

    if (!Targets.empty()) {
        STSN->as<SpecialTableSymbolNode>().TargetNames = Arena.make<NodeArrayNode>();
        STSN->as<SpecialTableSymbolNode>().TargetNames->as<NodeArrayNode>().Nodes = std::move(Targets);
    }

    return STSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleLocalStaticGuard(std::string_view& MangledName,
                                                                            bool IsThread) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* LSGI = Arena.make<LocalStaticGuardIdentifierNode>();
    LSGI->as<LocalStaticGuardIdentifierNode>().IsThread = IsThread;
    auto const QNResult = demangleNameScopeChain(MangledName, LSGI);
    if (!QNResult)
        return QNResult.error();
    Node* QN = *QNResult;
    Node* LSGVN = Arena.make<LocalStaticGuardVariableNode>();
    LSGVN->symbol().Name = QN;

    if (consumeFront(MangledName, "4IA"))
        LSGVN->as<LocalStaticGuardVariableNode>().IsVisible = false;
    else if (consumeFront(MangledName, "5"))
        LSGVN->as<LocalStaticGuardVariableNode>().IsVisible = true;
    else {
        return ParseError::Invalid;
    }

    if (!MangledName.empty()) {
        auto const ScopeIndexResult = demangleUnsigned(MangledName);
        if (!ScopeIndexResult)
            return ScopeIndexResult.error();
        LSGI->as<LocalStaticGuardIdentifierNode>().ScopeIndex = *ScopeIndexResult;
    }
    return LSGVN;
}

inline Node* synthesizeNamedIdentifier(NodeStore& Arena, std::string_view Name) {
    Node* Id = Arena.make<NamedIdentifierNode>();
    Id->as<NamedIdentifierNode>().Name = Name;
    return Id;
}

inline Node* synthesizeQualifiedName(NodeStore& Arena, Node* Identifier) {
    Node* QN = Arena.make<QualifiedNameNode>();
    QN->as<QualifiedNameNode>().Components = Arena.make<NodeArrayNode>();
    QN->as<QualifiedNameNode>().Components->as<NodeArrayNode>().Nodes.push_back(Identifier);
    return QN;
}

inline Node* synthesizeQualifiedName(NodeStore& Arena, std::string_view Name) {
    Node* Id = synthesizeNamedIdentifier(Arena, Name);
    return synthesizeQualifiedName(Arena, Id);
}

inline Node* synthesizeType(NodeStore& Arena, Node* Type, std::string_view Description) {
    Node* VSN = Arena.make<VariableSymbolNode>();
    VSN->as<VariableSymbolNode>().DecorativeName = true;
    VSN->as<VariableSymbolNode>().Type = Type;
    VSN->symbol().Name = synthesizeQualifiedName(Arena, Description);
    return VSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleUntypedVariable(NodeStore& Arena,
                                                                           std::string_view& MangledName,
                                                                           std::string_view VariableName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* NI = synthesizeNamedIdentifier(Arena, VariableName);
    auto const QNResult = demangleNameScopeChain(MangledName, NI);
    if (!QNResult)
        return QNResult.error();
    Node* QN = *QNResult;
    Node* VSN = Arena.make<VariableSymbolNode>();
    VSN->symbol().Name = QN;
    if (consumeFront(MangledName, "8"))
        return VSN;

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleRttiBaseClassDescriptorNode(NodeStore& Arena,
                                                                                       std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* RBCDN = Arena.make<RttiBaseClassDescriptorNode>();
    auto const NVOffsetResult = demangleUnsigned(MangledName);
    if (!NVOffsetResult)
        return NVOffsetResult.error();
    RBCDN->as<RttiBaseClassDescriptorNode>().NVOffset = *NVOffsetResult;
    auto const VBPtrOffsetResult = demangleSigned(MangledName);
    if (!VBPtrOffsetResult)
        return VBPtrOffsetResult.error();
    RBCDN->as<RttiBaseClassDescriptorNode>().VBPtrOffset = *VBPtrOffsetResult;
    auto const VBTableOffsetResult = demangleUnsigned(MangledName);
    if (!VBTableOffsetResult)
        return VBTableOffsetResult.error();
    RBCDN->as<RttiBaseClassDescriptorNode>().VBTableOffset = *VBTableOffsetResult;
    auto const FlagsResult = demangleUnsigned(MangledName);
    if (!FlagsResult)
        return FlagsResult.error();
    RBCDN->as<RttiBaseClassDescriptorNode>().Flags = *FlagsResult;

    Node* VSN = Arena.make<VariableSymbolNode>();
    auto const NameResult = demangleNameScopeChain(MangledName, RBCDN);
    if (!NameResult)
        return NameResult.error();
    VSN->symbol().Name = *NameResult;
    if (!consumeFront(MangledName, '8')) {
        return ParseError::Invalid;
    }
    return VSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleInitFiniStub(std::string_view& MangledName,
                                                                        bool IsDestructor) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* DSIN = Arena.make<DynamicStructorIdentifierNode>();
    DSIN->as<DynamicStructorIdentifierNode>().IsDestructor = IsDestructor;

    bool IsKnownStaticDataMember = false;
    if (consumeFront(MangledName, '?'))
        IsKnownStaticDataMember = true;

    auto const SymbolResult = demangleDeclarator(MangledName);
    if (!SymbolResult)
        return SymbolResult.error();
    Node* Symbol = *SymbolResult;

    Node* FSN = nullptr;

    if (Symbol->kind() == NodeKind::VariableSymbol) {
        DSIN->as<DynamicStructorIdentifierNode>().Variable = Symbol;

        // Older versions of clang mangled this type of symbol incorrectly.  They
        // would omit the leading ? and they would only emit a single @ at the end.
        // The correct mangling is a leading ? and 2 trailing @ signs.  Handle
        // both cases.
        int AtCount = IsKnownStaticDataMember ? 2 : 1;
        for (int I = 0; I < AtCount; ++I) {
            if (consumeFront(MangledName, '@'))
                continue;
            return ParseError::Invalid;
        }

        auto const FSNResult = demangleFunctionEncoding(MangledName);
        if (!FSNResult)
            return FSNResult.error();
        FSN = *FSNResult;
        if (FSN)
            FSN->symbol().Name = synthesizeQualifiedName(Arena, DSIN);
    }
    else {
        if (IsKnownStaticDataMember) {
            // This was supposed to be a static data member, but we got a function.
            return ParseError::Invalid;
        }

        FSN = Symbol;
        DSIN->as<DynamicStructorIdentifierNode>().Name = Symbol->symbol().Name;
        FSN->symbol().Name = synthesizeQualifiedName(Arena, DSIN);
    }

    return FSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleSpecialIntrinsic(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    SpecialIntrinsicKind SIK = consumeSpecialIntrinsicKind(MangledName);

    switch (SIK) {
    case SpecialIntrinsicKind::None:
        return nullptr;
    case SpecialIntrinsicKind::StringLiteralSymbol:
        return demangleStringLiteral(MangledName);
    case SpecialIntrinsicKind::Vftable:
    case SpecialIntrinsicKind::Vbtable:
    case SpecialIntrinsicKind::LocalVftable:
    case SpecialIntrinsicKind::RttiCompleteObjLocator:
        return demangleSpecialTableSymbolNode(MangledName, SIK);
    case SpecialIntrinsicKind::VcallThunk:
        return demangleVcallThunkNode(MangledName);
    case SpecialIntrinsicKind::LocalStaticGuard:
        return demangleLocalStaticGuard(MangledName, /*IsThread=*/false);
    case SpecialIntrinsicKind::LocalStaticThreadGuard:
        return demangleLocalStaticGuard(MangledName, /*IsThread=*/true);
    case SpecialIntrinsicKind::RttiTypeDescriptor: {
        auto const TResult = demangleType(MangledName, QualifierMangleMode::Result);
        if (!TResult)
            return TResult.error();
        Node* T = *TResult;

        if (!consumeFront(MangledName, "@8"))
            break;
        if (!MangledName.empty())
            break;
        return synthesizeType(Arena, T, "`RTTI Type Descriptor'");
    }
    case SpecialIntrinsicKind::RttiBaseClassArray:
        return demangleUntypedVariable(Arena, MangledName, "`RTTI Base Class Array'");
    case SpecialIntrinsicKind::RttiClassHierarchyDescriptor:
        return demangleUntypedVariable(Arena, MangledName, "`RTTI Class Hierarchy Descriptor'");
    case SpecialIntrinsicKind::RttiBaseClassDescriptor:
        return demangleRttiBaseClassDescriptorNode(Arena, MangledName);
    case SpecialIntrinsicKind::DynamicInitializer:
        return demangleInitFiniStub(MangledName, /*IsDestructor=*/false);
    case SpecialIntrinsicKind::DynamicAtexitDestructor:
        return demangleInitFiniStub(MangledName, /*IsDestructor=*/true);
    case SpecialIntrinsicKind::Typeof:
    case SpecialIntrinsicKind::UdtReturning:
        // It's unclear which tools produces these manglings, so demangling
        // support is not (yet?) implemented.
        break;
    case SpecialIntrinsicKind::Unknown:
        return ParseError::Invalid; // Never returned by consumeSpecialIntrinsicKind.
    }
    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFunctionIdentifierCode(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, '?'))) {
        return ParseError::Invalid;
    }
    MangledName.remove_prefix(1);
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    if (consumeFront(MangledName, "__"))
        return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::DoubleUnder);
    if (consumeFront(MangledName, "_"))
        return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::Under);
    return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::Basic);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleStructorIdentifier(std::string_view&, bool IsDestructor) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* N = Arena.make<StructorIdentifierNode>();
    N->as<StructorIdentifierNode>().IsDestructor = IsDestructor;
    return N;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleConversionOperatorIdentifier(std::string_view&) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* N = Arena.make<ConversionOperatorIdentifierNode>();
    return N;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleLiteralOperatorIdentifier(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* N = Arena.make<LiteralOperatorIdentifierNode>();
    auto const NameResult = demangleSimpleString(MangledName, /*Memorize=*/false);
    if (!NameResult)
        return NameResult.error();
    N->as<LiteralOperatorIdentifierNode>().Name = *NameResult;
    return N;
}

[[nodiscard]] inline ParseResult<IntrinsicFunctionKind> Demangler::translateIntrinsicFunctionCode(
    char CH, FunctionIdentifierCodeGroup Group) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    using IFK = IntrinsicFunctionKind;
    if (!(CH >= '0' && CH <= '9') && !(CH >= 'A' && CH <= 'Z')) {
        return ParseError::Invalid;
    }

    // Not all ? identifiers are intrinsics *functions*.  This function only maps
    // operator codes for the special functions, all others are handled elsewhere,
    // hence the IFK::None entries in the table.
    static constexpr IFK Basic[36] = {
        IFK::None, // ?0 # Foo::Foo()
        IFK::None, // ?1 # Foo::~Foo()
        IFK::New, // ?2 # operator new
        IFK::Delete, // ?3 # operator delete
        IFK::Assign, // ?4 # operator=
        IFK::RightShift, // ?5 # operator>>
        IFK::LeftShift, // ?6 # operator<<
        IFK::LogicalNot, // ?7 # operator!
        IFK::Equals, // ?8 # operator==
        IFK::NotEquals, // ?9 # operator!=
        IFK::ArraySubscript, // ?A # operator[]
        IFK::None, // ?B # Foo::operator <type>()
        IFK::Pointer, // ?C # operator->
        IFK::Dereference, // ?D # operator*
        IFK::Increment, // ?E # operator++
        IFK::Decrement, // ?F # operator--
        IFK::Minus, // ?G # operator-
        IFK::Plus, // ?H # operator+
        IFK::BitwiseAnd, // ?I # operator&
        IFK::MemberPointer, // ?J # operator->*
        IFK::Divide, // ?K # operator/
        IFK::Modulus, // ?L # operator%
        IFK::LessThan, // ?M operator<
        IFK::LessThanEqual, // ?N operator<=
        IFK::GreaterThan, // ?O operator>
        IFK::GreaterThanEqual, // ?P operator>=
        IFK::Comma, // ?Q operator,
        IFK::Parens, // ?R operator()
        IFK::BitwiseNot, // ?S operator~
        IFK::BitwiseXor, // ?T operator^
        IFK::BitwiseOr, // ?U operator|
        IFK::LogicalAnd, // ?V operator&&
        IFK::LogicalOr, // ?W operator||
        IFK::TimesEqual, // ?X operator*=
        IFK::PlusEqual, // ?Y operator+=
        IFK::MinusEqual, // ?Z operator-=
    };
    static constexpr IFK Under[36] = {
        IFK::DivEqual, // ?_0 operator/=
        IFK::ModEqual, // ?_1 operator%=
        IFK::RshEqual, // ?_2 operator>>=
        IFK::LshEqual, // ?_3 operator<<=
        IFK::BitwiseAndEqual, // ?_4 operator&=
        IFK::BitwiseOrEqual, // ?_5 operator|=
        IFK::BitwiseXorEqual, // ?_6 operator^=
        IFK::None, // ?_7 # vftable
        IFK::None, // ?_8 # vbtable
        IFK::None, // ?_9 # vcall
        IFK::None, // ?_A # typeof
        IFK::None, // ?_B # local static guard
        IFK::None, // ?_C # string literal
        IFK::VbaseDtor, // ?_D # vbase destructor
        IFK::VecDelDtor, // ?_E # vector deleting destructor
        IFK::DefaultCtorClosure, // ?_F # default constructor closure
        IFK::ScalarDelDtor, // ?_G # scalar deleting destructor
        IFK::VecCtorIter, // ?_H # vector constructor iterator
        IFK::VecDtorIter, // ?_I # vector destructor iterator
        IFK::VecVbaseCtorIter, // ?_J # vector vbase constructor iterator
        IFK::VdispMap, // ?_K # virtual displacement map
        IFK::EHVecCtorIter, // ?_L # eh vector constructor iterator
        IFK::EHVecDtorIter, // ?_M # eh vector destructor iterator
        IFK::EHVecVbaseCtorIter, // ?_N # eh vector vbase constructor iterator
        IFK::CopyCtorClosure, // ?_O # copy constructor closure
        IFK::None, // ?_P<name> # udt returning <name>
        IFK::None, // ?_Q # <unknown>
        IFK::None, // ?_R0 - ?_R4 # RTTI Codes
        IFK::None, // ?_S # local vftable
        IFK::LocalVftableCtorClosure, // ?_T # local vftable constructor closure
        IFK::ArrayNew, // ?_U operator new[]
        IFK::ArrayDelete, // ?_V operator delete[]
        IFK::None, // ?_W <unused>
        IFK::None, // ?_X <unused>
        IFK::None, // ?_Y <unused>
        IFK::None, // ?_Z <unused>
    };
    static constexpr IFK DoubleUnder[36] = {
        IFK::None, // ?__0 <unused>
        IFK::None, // ?__1 <unused>
        IFK::None, // ?__2 <unused>
        IFK::None, // ?__3 <unused>
        IFK::None, // ?__4 <unused>
        IFK::None, // ?__5 <unused>
        IFK::None, // ?__6 <unused>
        IFK::None, // ?__7 <unused>
        IFK::None, // ?__8 <unused>
        IFK::None, // ?__9 <unused>
        IFK::ManVectorCtorIter, // ?__A managed vector ctor iterator
        IFK::ManVectorDtorIter, // ?__B managed vector dtor iterator
        IFK::EHVectorCopyCtorIter, // ?__C EH vector copy ctor iterator
        IFK::EHVectorVbaseCopyCtorIter, // ?__D EH vector vbase copy ctor iter
        IFK::None, // ?__E dynamic initializer for `T'
        IFK::None, // ?__F dynamic atexit destructor for `T'
        IFK::VectorCopyCtorIter, // ?__G vector copy constructor iter
        IFK::VectorVbaseCopyCtorIter, // ?__H vector vbase copy ctor iter
        IFK::ManVectorVbaseCopyCtorIter, // ?__I managed vector vbase copy ctor
                                         // iter
        IFK::None, // ?__J local static thread guard
        IFK::None, // ?__K operator ""_name
        IFK::CoAwait, // ?__L operator co_await
        IFK::Spaceship, // ?__M operator<=>
        IFK::None, // ?__N <unused>
        IFK::None, // ?__O <unused>
        IFK::None, // ?__P <unused>
        IFK::None, // ?__Q <unused>
        IFK::None, // ?__R <unused>
        IFK::None, // ?__S <unused>
        IFK::None, // ?__T <unused>
        IFK::None, // ?__U <unused>
        IFK::None, // ?__V <unused>
        IFK::None, // ?__W <unused>
        IFK::None, // ?__X <unused>
        IFK::None, // ?__Y <unused>
        IFK::None, // ?__Z <unused>
    };

    int Index = (CH >= '0' && CH <= '9') ? (CH - '0') : (CH - 'A' + 10);
    switch (Group) {
    case FunctionIdentifierCodeGroup::Basic:
        return Basic[Index];
    case FunctionIdentifierCodeGroup::Under:
        return Under[Index];
    case FunctionIdentifierCodeGroup::DoubleUnder:
        return DoubleUnder[Index];
    }
    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFunctionIdentifierCode(std::string_view& MangledName,
                                                                                  FunctionIdentifierCodeGroup Group) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }
    char const CH = popFront(MangledName);
    if (Group == FunctionIdentifierCodeGroup::Basic) {
        if (CH == '0' || CH == '1')
            return demangleStructorIdentifier(MangledName, CH == '1');
        if (CH == 'B')
            return demangleConversionOperatorIdentifier(MangledName);
    }
    if (Group == FunctionIdentifierCodeGroup::DoubleUnder && CH == 'K')
        return demangleLiteralOperatorIdentifier(MangledName);
    auto const KindResult = translateIntrinsicFunctionCode(CH, Group);
    if (!KindResult)
        return KindResult.error();
    IntrinsicFunctionKind Kind = *KindResult;
    return Arena.make<IntrinsicFunctionIdentifierNode>(Kind);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleEncodedSymbol(std::string_view& MangledName, Node* Name) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    // ARM64EC inserts its hybrid marker after the complete name.
    consumeFront(MangledName, "$$h");
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    // Read a variable.
    switch (MangledName.front()) {
    case '0':
    case '1':
    case '2':
    case '3':
    case '4': {
        auto const SCResult = demangleVariableStorageClass(MangledName);
        if (!SCResult)
            return SCResult.error();
        StorageClass SC = *SCResult;
        return demangleVariableEncoding(MangledName, SC);
    }
    }
    auto const FSNResult = demangleFunctionEncoding(MangledName);
    if (!FSNResult)
        return FSNResult.error();
    Node* FSN = *FSNResult;

    Node* UQN = Name->getUnqualifiedIdentifier();
    if (UQN->kind() == NodeKind::ConversionOperatorIdentifier) {
        Node* COIN = UQN;
        if (FSN)
            COIN->as<ConversionOperatorIdentifierNode>().TargetType =
                FSN->as<FunctionSymbolNode>().Signature->signature().ReturnType;
    }
    return FSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleDeclarator(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // What follows is a main symbol name. This may include namespaces or class
    // back references.
    auto const QNResult = demangleFullyQualifiedSymbolName(MangledName);
    if (!QNResult)
        return QNResult.error();
    Node* QN = *QNResult;

    auto const SymbolResult = demangleEncodedSymbol(MangledName, QN);
    if (!SymbolResult)
        return SymbolResult.error();
    Node* Symbol = *SymbolResult;

    Symbol->symbol().Name = QN;

    Node* UQN = QN->getUnqualifiedIdentifier();
    if (UQN->kind() == NodeKind::ConversionOperatorIdentifier) {
        Node* COIN = UQN;
        if (!COIN->as<ConversionOperatorIdentifierNode>().TargetType) {
            return ParseError::Invalid;
        }
    }
    return Symbol;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleMD5Name(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, "??@"))) {
        return ParseError::Invalid;
    }
    // This is an MD5 mangled name.  We can't demangle it, just return the
    // mangled name.
    // An MD5 mangled name is ??@ followed by 32 characters and a terminating @.
    size_t MD5Last = MangledName.find('@', std::string_view("??@").size());
    if (MD5Last == std::string_view::npos) {
        return ParseError::Invalid;
    }
    const char* Start = MangledName.data();
    const size_t StartSize = MangledName.size();
    MangledName.remove_prefix(MD5Last + 1);

    // There are two additional special cases for MD5 names:
    // 1. For complete object locators where the object name is long enough
    //    for the object to have an MD5 name, the complete object locator is
    //    called ??@...@??_R4@ (with a trailing "??_R4@" instead of the usual
    //    leading "??_R4". This is handled here.
    // 2. For catchable types, in versions of MSVC before 2015 (<1900) or after
    //    2017.2 (>= 1914), the catchable type mangling is _CT??@...@??@...@8
    //    instead of_CT??@...@8 with just one MD5 name. Since we don't yet
    //    demangle catchable types anywhere, this isn't handled for MD5 names
    //    either.
    consumeFront(MangledName, "??_R4@");

    if (!(MangledName.size() < StartSize)) {
        return ParseError::Invalid;
    }
    const size_t Count = StartSize - MangledName.size();
    std::string_view MD5(Start, Count);
    Node* S = Arena.make<Md5SymbolNode>();
    S->symbol().Name = synthesizeQualifiedName(Arena, MD5);

    return S;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleTypeinfoName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, '.'))) {
        return ParseError::Invalid;
    }
    consumeFront(MangledName, '.');

    auto const TResult = demangleType(MangledName, QualifierMangleMode::Result);
    if (!TResult)
        return TResult.error();
    Node* T = *TResult;
    if (!MangledName.empty()) {
        return ParseError::Invalid;
    }
    return synthesizeType(Arena, T, "`RTTI Type Descriptor Name'");
}

// Parser entry point.
[[nodiscard]] inline ParseResult<Node*> Demangler::parse(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // Typeinfo names are strings stored in RTTI data. They're not symbol names.
    // It's still useful to demangle them. They're the only demangled entity
    // that doesn't start with a "?" but a ".".
    if (startsWith(MangledName, '.'))
        return demangleTypeinfoName(MangledName);

    if (startsWith(MangledName, "??@"))
        return demangleMD5Name(MangledName);

    // MSVC-style mangled symbols must start with '?'.
    if (!startsWith(MangledName, '?')) {
        return ParseError::Invalid;
    }

    consumeFront(MangledName, '?');

    // ?$ is a template instantiation, but all other names that start with ? are
    // operators / special names.
    auto const SIResult = demangleSpecialIntrinsic(MangledName);
    if (!SIResult)
        return SIResult.error();
    if (*SIResult)
        return SIResult;

    return demangleDeclarator(MangledName);
}

// <type-encoding> ::= <storage-class> <variable-type>
// <storage-class> ::= 0  # private static member
//                 ::= 1  # protected static member
//                 ::= 2  # public static member
//                 ::= 3  # global
//                 ::= 4  # static local

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleVariableEncoding(std::string_view& MangledName,
                                                                            StorageClass SC) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* VSN = Arena.make<VariableSymbolNode>();

    auto const TypeResult = demangleType(MangledName, QualifierMangleMode::Drop);
    if (!TypeResult)
        return TypeResult.error();
    auto& Variable = VSN->as<VariableSymbolNode>();
    Variable.Type = *TypeResult;
    Variable.SC = SC;

    // For pointers, the final qualifiers belong to the pointee instead.
    if (Variable.Type->kind() == NodeKind::PointerType) {
        auto& Pointer = Variable.Type->as<PointerTypeNode>();
        auto const Ext = demanglePointerExtQualifiers(MangledName);
        if (!Ext)
            return Ext.error();
        Pointer.Spec.Quals = Qualifiers(Pointer.Spec.Quals | *Ext);
        auto const Child = demangleQualifiers(MangledName);
        if (!Child)
            return Child.error();
        if (Pointer.ClassParent) {
            auto const Parent = demangleFullyQualifiedTypeName(MangledName);
            if (!Parent)
                return Parent.error();
        }
        auto& Pointee = Pointer.Pointee->type();
        Pointee.Quals = Qualifiers(Pointee.Quals | (*Child).first);
    }
    else {
        auto const Quals = demangleQualifiers(MangledName);
        if (!Quals)
            return Quals.error();
        Variable.Type->type().Quals = (*Quals).first;
    }
    return VSN;
}

// Sometimes numbers are encoded in mangled symbols. For example,
// "int (*x)[20]" is a valid C type (x is a pointer to an array of
// length 20), so we need some way to embed numbers as part of symbols.
// This function parses it.
//
// <number>               ::= [?] <non-negative integer>
//
// <non-negative integer> ::= <decimal digit> # when 1 <= Number <= 10
//                        ::= <hex digit>+ @  # when Number == 0 or >= 10
//
// <hex-digit>            ::= [A-P]           # A = 0, B = 1, ...
[[nodiscard]] inline ParseResult<std::pair<uint64_t, bool>> Demangler::demangleNumber(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    bool IsNegative = consumeFront(MangledName, '?');

    if (startsWithDigit(MangledName)) {
        uint64_t Ret = MangledName[0] - '0' + 1;
        MangledName.remove_prefix(1);
        return std::pair{Ret, IsNegative};
    }

    uint64_t Ret = 0;
    for (size_t i = 0; i < MangledName.size(); ++i) {
        char C = MangledName[i];
        if (C == '@') {
            MangledName.remove_prefix(i + 1);
            return std::pair{Ret, IsNegative};
        }
        if ('A' <= C && C <= 'P') {
            if (Ret > (std::numeric_limits<uint64_t>::max() >> 4)) {
                return ParseError::Invalid;
            }
            Ret = (Ret << 4) + static_cast<uint64_t>(C - 'A');
            continue;
        }
        break;
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<uint64_t> Demangler::demangleUnsigned(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    bool IsNegative = false;
    uint64_t Number = 0;
    auto const NumberResult = demangleNumber(MangledName);
    if (!NumberResult)
        return NumberResult.error();
    std::tie(Number, IsNegative) = *NumberResult;
    if (IsNegative)
        return ParseError::Invalid;
    return Number;
}

[[nodiscard]] inline ParseResult<int64_t> Demangler::demangleSigned(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    bool IsNegative = false;
    uint64_t Number = 0;
    auto const NumberResult = demangleNumber(MangledName);
    if (!NumberResult)
        return NumberResult.error();
    std::tie(Number, IsNegative) = *NumberResult;
    constexpr auto SignedMax = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
    if (Number > SignedMax + static_cast<uint64_t>(IsNegative)) {
        return ParseError::Invalid;
    }
    if (IsNegative && Number == SignedMax + 1)
        return std::numeric_limits<int64_t>::min();
    auto const I = static_cast<int64_t>(Number);
    return IsNegative ? -I : I;
}

// First 10 strings can be referenced by special BackReferences ?0, ?1, ..., ?9.
// Memorize it.
[[nodiscard]] inline ParseResult<Parsed> Demangler::memorizeString(std::string_view S) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (Backrefs.NamesCount >= BackrefContext::Max)
        return Parsed{};
    for (size_t i = 0; i < Backrefs.NamesCount; ++i)
        if (S == Backrefs.Names[i]->as<NamedIdentifierNode>().Name)
            return Parsed{};
    Node* N = Arena.make<NamedIdentifierNode>();
    N->as<NamedIdentifierNode>().Name = S;
    Backrefs.Names[Backrefs.NamesCount++] = N;
    return Parsed{};
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleBackRefName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWithDigit(MangledName))) {
        return ParseError::Invalid;
    }

    size_t I = MangledName[0] - '0';
    if (I >= Backrefs.NamesCount) {
        return ParseError::Invalid;
    }

    MangledName.remove_prefix(1);
    return Backrefs.Names[I];
}

[[nodiscard]] inline ParseResult<Parsed> Demangler::memorizeIdentifier(Node* Identifier) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // Render this class template name into a string buffer so that we can
    // memorize it for the purpose of back-referencing.
    OutputBuffer OB;
    output(*Identifier, OB, OF_Default);
    auto const OwnedResult = copyString(OB);
    if (!OwnedResult)
        return OwnedResult.error();
    return memorizeString(*OwnedResult);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleTemplateInstantiationName(std::string_view& MangledName,
                                                                                     NameBackrefBehavior NBB) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, "?$"))) {
        return ParseError::Invalid;
    }
    consumeFront(MangledName, "?$");

    Node* Identifier = nullptr;
    {
        BackrefScope Local{Backrefs};
        auto const IdentifierResult = demangleUnqualifiedSymbolName(MangledName, NBB_Simple);
        if (!IdentifierResult)
            return IdentifierResult.error();
        Identifier = *IdentifierResult;
        auto const TemplateParamsResult = demangleTemplateParameterList(MangledName);
        if (!TemplateParamsResult)
            return TemplateParamsResult.error();
        Identifier->identifier().TemplateParams = *TemplateParamsResult;
    }

    if (NBB & NBB_Template) {
        // NBB_Template is only set for types and non-leaf names ("a::" in "a::b").
        // Structors and conversion operators only makes sense in a leaf name, so
        // reject them in NBB_Template contexts.
        if (Identifier->kind() == NodeKind::ConversionOperatorIdentifier ||
            Identifier->kind() == NodeKind::StructorIdentifier) {
            return ParseError::Invalid;
        }

        auto const MemorizeIdentifierResult = memorizeIdentifier(Identifier);
        if (!MemorizeIdentifierResult)
            return MemorizeIdentifierResult.error();
    }

    return Identifier;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleSimpleName(std::string_view& MangledName, bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    auto const SResult = demangleSimpleString(MangledName, Memorize);
    if (!SResult)
        return SResult.error();
    std::string_view S = *SResult;

    Node* Name = Arena.make<NamedIdentifierNode>();
    Name->as<NamedIdentifierNode>().Name = S;
    return Name;
}

inline bool isRebasedHexDigit(char C) {
    return (C >= 'A' && C <= 'P');
}

inline uint8_t rebasedHexDigitToNumber(char C) {
    return (C <= 'J') ? (C - 'A') : (10 + C - 'K');
}

[[nodiscard]] inline ParseResult<uint8_t> Demangler::demangleCharLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }
    if (!startsWith(MangledName, '?')) {
        const uint8_t F = MangledName.front();
        MangledName.remove_prefix(1);
        return F;
    }

    MangledName.remove_prefix(1);
    if (MangledName.empty())
        return ParseError::Invalid;

    if (consumeFront(MangledName, '$')) {
        // Two hex digits
        if (MangledName.size() < 2)
            return ParseError::Invalid;
        std::string_view Nibbles = MangledName.substr(0, 2);
        if (!isRebasedHexDigit(Nibbles[0]) || !isRebasedHexDigit(Nibbles[1]))
            return ParseError::Invalid;
        // Don't append the null terminator.
        uint8_t C1 = rebasedHexDigitToNumber(Nibbles[0]);
        uint8_t C2 = rebasedHexDigitToNumber(Nibbles[1]);
        MangledName.remove_prefix(2);
        return (C1 << 4) | C2;
    }

    if (startsWithDigit(MangledName)) {
        const char* Lookup = ",/\\:. \n\t'-";
        char C = Lookup[MangledName[0] - '0'];
        MangledName.remove_prefix(1);
        return C;
    }

    if (MangledName[0] >= 'a' && MangledName[0] <= 'z') {
        char Lookup[26] = {'\xE1', '\xE2', '\xE3', '\xE4', '\xE5', '\xE6', '\xE7', '\xE8', '\xE9',
                           '\xEA', '\xEB', '\xEC', '\xED', '\xEE', '\xEF', '\xF0', '\xF1', '\xF2',
                           '\xF3', '\xF4', '\xF5', '\xF6', '\xF7', '\xF8', '\xF9', '\xFA'};
        char C = Lookup[MangledName[0] - 'a'];
        MangledName.remove_prefix(1);
        return C;
    }

    if (MangledName[0] >= 'A' && MangledName[0] <= 'Z') {
        char Lookup[26] = {'\xC1', '\xC2', '\xC3', '\xC4', '\xC5', '\xC6', '\xC7', '\xC8', '\xC9',
                           '\xCA', '\xCB', '\xCC', '\xCD', '\xCE', '\xCF', '\xD0', '\xD1', '\xD2',
                           '\xD3', '\xD4', '\xD5', '\xD6', '\xD7', '\xD8', '\xD9', '\xDA'};
        char C = Lookup[MangledName[0] - 'A'];
        MangledName.remove_prefix(1);
        return C;
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<wchar_t> Demangler::demangleWcharLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    uint8_t C1, C2;

    auto const C1Result = demangleCharLiteral(MangledName);
    if (!C1Result)
        return C1Result.error();
    C1 = *C1Result;
    if (MangledName.empty())
        return ParseError::Invalid;
    auto const C2Result = demangleCharLiteral(MangledName);
    if (!C2Result)
        return C2Result.error();
    C2 = *C2Result;

    return ((wchar_t)C1 << 8) | (wchar_t)C2;
}

inline void writeHexDigit(char* Buffer, uint8_t Digit) {
    *Buffer = (Digit < 10) ? ('0' + Digit) : ('A' + Digit - 10);
}

inline void outputHex(OutputBuffer& OB, unsigned C) {
    // It's easier to do the math if we can work from right to left, but we need
    // to print the numbers from left to right.  So render this into a temporary
    // buffer first, then output the temporary buffer.  Each byte is of the form
    // \xAB, which means that each byte needs 4 characters.  Since there are at
    // most 4 bytes, we need a 4*4+1 = 17 character temporary buffer.
    char TempBuffer[17]{};
    constexpr int MaxPos = sizeof(TempBuffer) - 1;

    int Pos = MaxPos - 1; // TempBuffer[MaxPos] is the terminating \0.
    while (C != 0) {
        for (int I = 0; I < 2; ++I) {
            writeHexDigit(&TempBuffer[Pos--], C % 16);
            C /= 16;
        }
    }
    TempBuffer[Pos--] = 'x';

    TempBuffer[Pos--] = '\\';
    OB << std::string_view(&TempBuffer[Pos + 1]);
}

inline void outputEscapedChar(OutputBuffer& OB, unsigned C) {
    switch (C) {
    case '\0': // nul
        OB << "\\0";
        return;
    case '\'': // single quote
        OB << "\\\'";
        return;
    case '\"': // double quote
        OB << "\\\"";
        return;
    case '\\': // backslash
        OB << "\\\\";
        return;
    case '\a': // bell
        OB << "\\a";
        return;
    case '\b': // backspace
        OB << "\\b";
        return;
    case '\f': // form feed
        OB << "\\f";
        return;
    case '\n': // new line
        OB << "\\n";
        return;
    case '\r': // carriage return
        OB << "\\r";
        return;
    case '\t': // tab
        OB << "\\t";
        return;
    case '\v': // vertical tab
        OB << "\\v";
        return;
    default:
        break;
    }

    if (C > 0x1F && C < 0x7F) {
        // Standard ascii char.
        OB << (char)C;
        return;
    }

    outputHex(OB, C);
}

inline unsigned countTrailingNullBytes(const uint8_t* StringBytes, unsigned Length) {
    unsigned Count = 0;
    while (Length > Count && StringBytes[Length - Count - 1] == 0)
        ++Count;
    return Count;
}

inline unsigned countEmbeddedNulls(const uint8_t* StringBytes, unsigned Length) {
    unsigned Result = 0;
    for (unsigned I = 0; I < Length; ++I) {
        if (*StringBytes++ == 0)
            ++Result;
    }
    return Result;
}

// A mangled (non-wide) string literal stores the total length of the string it
// refers to (passed in NumBytes), and it contains up to 32 bytes of actual text
// (passed in StringBytes, NumChars).
inline unsigned guessCharByteSize(const uint8_t* StringBytes, unsigned NumChars, uint64_t NumBytes) {
    // If the number of bytes is odd, this is guaranteed to be a char string.
    if (NumBytes % 2 == 1)
        return 1;

    // All strings can encode at most 32 bytes of data.  If it's less than that,
    // then we encoded the entire string.  In this case we check for a 1-byte,
    // 2-byte, or 4-byte null terminator.
    if (NumBytes < 32) {
        unsigned TrailingNulls = countTrailingNullBytes(StringBytes, NumChars);
        if (TrailingNulls >= 4 && NumBytes % 4 == 0)
            return 4;
        if (TrailingNulls >= 2)
            return 2;
        return 1;
    }

    // The whole string was not able to be encoded.  Try to look at embedded null
    // terminators to guess.  The heuristic is that we count all embedded null
    // terminators.  If more than 2/3 are null, it's a char32.  If more than 1/3
    // are null, it's a char16.  Otherwise it's a char8.  This obviously isn't
    // perfect and is biased towards languages that have ascii alphabets, but this
    // was always going to be best effort since the encoding is lossy.
    unsigned Nulls = countEmbeddedNulls(StringBytes, NumChars);
    if (Nulls >= 2 * NumChars / 3 && NumBytes % 4 == 0)
        return 4;
    if (Nulls >= NumChars / 3)
        return 2;
    return 1;
}

inline unsigned decodeMultiByteChar(const uint8_t* StringBytes, unsigned CharIndex, unsigned CharBytes) {
    unsigned Offset = CharIndex * CharBytes;
    unsigned Result = 0;
    StringBytes = StringBytes + Offset;
    for (unsigned I = 0; I < CharBytes; ++I) {
        unsigned C = static_cast<unsigned>(StringBytes[I]);
        Result |= C << (8 * I);
    }
    return Result;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleVcallThunkNode(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* FSN = Arena.make<FunctionSymbolNode>();
    Node* VTIN = Arena.make<VcallThunkIdentifierNode>();
    FSN->as<FunctionSymbolNode>().Signature = Arena.make<ThunkSignatureNode>();
    FSN->as<FunctionSymbolNode>().Signature->signature().FunctionClass = FC_NoParameterList;

    auto const NameResult = demangleNameScopeChain(MangledName, VTIN);
    if (!NameResult)
        return NameResult.error();
    FSN->symbol().Name = *NameResult;
    if (!consumeFront(MangledName, "$B"))
        return ParseError::Invalid;
    auto const OffsetInVTableResult = demangleUnsigned(MangledName);
    if (!OffsetInVTableResult)
        return OffsetInVTableResult.error();
    VTIN->as<VcallThunkIdentifierNode>().OffsetInVTable = *OffsetInVTableResult;
    if (!consumeFront(MangledName, 'A'))
        return ParseError::Invalid;
    auto const CallConventionResult = demangleCallingConvention(MangledName);
    if (!CallConventionResult)
        return CallConventionResult.error();
    FSN->as<FunctionSymbolNode>().Signature->signature().CallConvention = *CallConventionResult;
    return FSN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleStringLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;

    OutputBuffer OB;
    std::string_view CRC;
    uint64_t StringByteSize;
    bool IsWcharT = false;
    bool IsNegative = false;
    size_t CrcEndPos = 0;
    char F;

    Node* Result = Arena.make<EncodedStringLiteralNode>();

    // Prefix indicating the beginning of a string literal
    if (!consumeFront(MangledName, "@_"))
        return ParseError::Invalid;
    if (MangledName.empty())
        return ParseError::Invalid;

    // Char Type (regular or wchar_t)
    F = MangledName.front();
    MangledName.remove_prefix(1);
    switch (F) {
    case '1':
        IsWcharT = true;
        [[fallthrough]];
    case '0':
        break;
    default:
        return ParseError::Invalid;
    }

    // Encoded Length
    auto const NumberResult = demangleNumber(MangledName);
    if (!NumberResult)
        return NumberResult.error();
    std::tie(StringByteSize, IsNegative) = *NumberResult;
    if (IsNegative || StringByteSize < (IsWcharT ? 2 : 1))
        return ParseError::Invalid;

    // CRC 32 (always 8 characters plus a terminator)
    CrcEndPos = MangledName.find('@');
    if (CrcEndPos == std::string_view::npos)
        return ParseError::Invalid;
    CRC = MangledName.substr(0, CrcEndPos);
    MangledName.remove_prefix(CrcEndPos + 1);
    if (MangledName.empty())
        return ParseError::Invalid;

    if (IsWcharT) {
        Result->as<EncodedStringLiteralNode>().Char = CharKind::Wchar;
        if (StringByteSize > 64)
            Result->as<EncodedStringLiteralNode>().IsTruncated = true;

        while (!consumeFront(MangledName, '@')) {
            // For a wide string StringByteSize has to have an even length.
            if (StringByteSize % 2 != 0)
                return ParseError::Invalid;
            if (StringByteSize == 0)
                return ParseError::Invalid;
            if (MangledName.size() < 2)
                return ParseError::Invalid;
            auto const WResult = demangleWcharLiteral(MangledName);
            if (!WResult)
                return WResult.error();
            wchar_t W = *WResult;
            if (StringByteSize != 2 || Result->as<EncodedStringLiteralNode>().IsTruncated)
                outputEscapedChar(OB, W);
            StringByteSize -= 2;
        }
    }
    else {
        // The max byte length is actually 32, but some compilers mangled strings
        // incorrectly, so we have to assume it can go higher.
        constexpr unsigned MaxStringByteLength = 32 * 4;
        uint8_t StringBytes[MaxStringByteLength];

        unsigned BytesDecoded = 0;
        while (!consumeFront(MangledName, '@')) {
            if (MangledName.size() < 1 || BytesDecoded >= MaxStringByteLength)
                return ParseError::Invalid;
            auto const CharLiteralResult = demangleCharLiteral(MangledName);
            if (!CharLiteralResult)
                return CharLiteralResult.error();
            StringBytes[BytesDecoded++] = *CharLiteralResult;
        }

        if (StringByteSize > BytesDecoded)
            Result->as<EncodedStringLiteralNode>().IsTruncated = true;

        unsigned CharBytes = guessCharByteSize(StringBytes, BytesDecoded, StringByteSize);
        if (StringByteSize % CharBytes != 0) {
            return ParseError::Invalid;
        }
        switch (CharBytes) {
        case 1:
            Result->as<EncodedStringLiteralNode>().Char = CharKind::Char;
            break;
        case 2:
            Result->as<EncodedStringLiteralNode>().Char = CharKind::Char16;
            break;
        case 4:
            Result->as<EncodedStringLiteralNode>().Char = CharKind::Char32;
            break;
        default:
            return ParseError::Invalid;
        }
        const unsigned NumChars = BytesDecoded / CharBytes;
        for (unsigned CharIndex = 0; CharIndex < NumChars; ++CharIndex) {
            unsigned NextChar = decodeMultiByteChar(StringBytes, CharIndex, CharBytes);
            if (CharIndex + 1 < NumChars || Result->as<EncodedStringLiteralNode>().IsTruncated)
                outputEscapedChar(OB, NextChar);
        }
    }

    auto const DecodedStringResult = copyString(OB);
    if (!DecodedStringResult)
        return DecodedStringResult.error();
    Result->as<EncodedStringLiteralNode>().DecodedString = *DecodedStringResult;
    return Result;
}

// Returns MangledName's prefix before the first '@', or an error if
// MangledName contains no '@' or the prefix has length 0.
[[nodiscard]] inline ParseResult<std::string_view> Demangler::demangleSimpleString(std::string_view& MangledName,
                                                                                   bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    std::string_view S;
    for (size_t i = 0; i < MangledName.size(); ++i) {
        if (MangledName[i] != '@')
            continue;
        if (i == 0)
            break;
        S = MangledName.substr(0, i);
        MangledName.remove_prefix(i + 1);

        if (Memorize) {
            auto const MemorizeStringResult = memorizeString(S);
            if (!MemorizeStringResult)
                return MemorizeStringResult.error();
        }
        return S;
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleAnonymousNamespaceName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, "?A"))) {
        return ParseError::Invalid;
    }
    consumeFront(MangledName, "?A");

    Node* Node = Arena.make<NamedIdentifierNode>();
    Node->as<NamedIdentifierNode>().Name = "`anonymous namespace'";
    size_t EndPos = MangledName.find('@');
    if (EndPos == std::string_view::npos) {
        return ParseError::Invalid;
    }
    std::string_view NamespaceKey = MangledName.substr(0, EndPos);
    auto const MemorizeStringResult = memorizeString(NamespaceKey);
    if (!MemorizeStringResult)
        return MemorizeStringResult.error();

    MangledName = MangledName.substr(EndPos + 1);
    return Node;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleLocallyScopedNamePiece(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWithLocalScopePattern(MangledName))) {
        return ParseError::Invalid;
    }

    Node* Identifier = Arena.make<NamedIdentifierNode>();
    consumeFront(MangledName, '?');
    uint64_t Number = 0;
    bool IsNegative = false;
    auto const NumberResult = demangleNumber(MangledName);
    if (!NumberResult)
        return NumberResult.error();
    std::tie(Number, IsNegative) = *NumberResult;
    if (IsNegative) {
        return ParseError::Invalid;
    }

    // One ? to terminate the number
    consumeFront(MangledName, '?');

    auto const ParentScopeResult = parse(MangledName);
    if (!ParentScopeResult)
        return ParentScopeResult.error();
    Node* ParentScope = *ParentScopeResult;

    // Render the parent symbol's name into a buffer.
    OutputBuffer OB;
    OB << '`';
    output(*ParentScope, OB, OF_Default);
    OB << '\'';
    OB << "::`" << Number << "'";

    auto const NameResult = copyString(OB);
    if (!NameResult)
        return NameResult.error();
    Identifier->as<NamedIdentifierNode>().Name = *NameResult;
    return Identifier;
}

// Parses a type name in the form of A@B@C@@ which represents C::B::A.
[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFullyQualifiedTypeName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    auto const IdentifierResult = demangleUnqualifiedTypeName(MangledName, /*Memorize=*/true);
    if (!IdentifierResult)
        return IdentifierResult.error();
    return demangleNameScopeChain(MangledName, *IdentifierResult);
}

// Parses a symbol name in the form of A@B@C@@ which represents C::B::A.
// Symbol names have slightly different rules regarding what can appear
// so we separate out the implementations for flexibility.
[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFullyQualifiedSymbolName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // This is the final component of a symbol name (i.e. the leftmost component
    // of a mangled name.  Since the only possible template instantiation that
    // can appear in this context is a function template, and since those are
    // not saved for the purposes of name backreferences, only backref simple
    // names.
    auto const IdentifierResult = demangleUnqualifiedSymbolName(MangledName, NBB_Simple);
    if (!IdentifierResult)
        return IdentifierResult.error();
    Node* Identifier = *IdentifierResult;

    auto const QNResult = demangleNameScopeChain(MangledName, Identifier);
    if (!QNResult)
        return QNResult.error();
    Node* QN = *QNResult;

    if (Identifier->kind() == NodeKind::StructorIdentifier) {
        auto const& Components = QN->as<QualifiedNameNode>().Components->as<NodeArrayNode>().Nodes;
        if (Components.size() < 2)
            return ParseError::Invalid;
        Identifier->as<StructorIdentifierNode>().Class = Components[Components.size() - 2];
    }
    return QN;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleUnqualifiedTypeName(std::string_view& MangledName,
                                                                               bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // An inner-most name can be a back-reference, because a fully-qualified name
    // (e.g. Scope + Inner) can contain other fully qualified names inside of
    // them (for example template parameters), and these nested parameters can
    // refer to previously mangled types.
    if (startsWithDigit(MangledName))
        return demangleBackRefName(MangledName);

    if (startsWith(MangledName, "?$"))
        return demangleTemplateInstantiationName(MangledName, NBB_Template);

    return demangleSimpleName(MangledName, Memorize);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleUnqualifiedSymbolName(std::string_view& MangledName,
                                                                                 NameBackrefBehavior NBB) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (startsWithDigit(MangledName))
        return demangleBackRefName(MangledName);
    if (startsWith(MangledName, "?$"))
        return demangleTemplateInstantiationName(MangledName, NBB);
    if (startsWith(MangledName, '?'))
        return demangleFunctionIdentifierCode(MangledName);
    return demangleSimpleName(MangledName, /*Memorize=*/(NBB & NBB_Simple) != 0);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleNameScopePiece(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (startsWithDigit(MangledName))
        return demangleBackRefName(MangledName);

    if (startsWith(MangledName, "?$"))
        return demangleTemplateInstantiationName(MangledName, NBB_Template);

    if (startsWith(MangledName, "?A"))
        return demangleAnonymousNamespaceName(MangledName);

    if (startsWithLocalScopePattern(MangledName))
        return demangleLocallyScopedNamePiece(MangledName);

    return demangleSimpleName(MangledName, /*Memorize=*/true);
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleNameScopeChain(std::string_view& MangledName,
                                                                          Node* UnqualifiedName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    std::vector<Node*> Components{UnqualifiedName};
    while (!consumeFront(MangledName, '@')) {
        if (MangledName.empty()) {
            return ParseError::Invalid;
        }
        auto const ElemResult = demangleNameScopePiece(MangledName);
        if (!ElemResult)
            return ElemResult.error();
        Node* Elem = *ElemResult;

        Components.push_back(Elem);
    }
    std::reverse(Components.begin(), Components.end());

    Node* QN = Arena.make<QualifiedNameNode>();
    QN->as<QualifiedNameNode>().Components = Arena.make<NodeArrayNode>();
    QN->as<QualifiedNameNode>().Components->as<NodeArrayNode>().Nodes = std::move(Components);
    return QN;
}

[[nodiscard]] inline ParseResult<FuncClass> Demangler::demangleFunctionClass(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    char const F = popFront(MangledName);
    switch (F) {
    case '9':
        return FuncClass(FC_ExternC | FC_NoParameterList);
    case 'A':
        return FC_Private;
    case 'B':
        return FuncClass(FC_Private | FC_Far);
    case 'C':
        return FuncClass(FC_Private | FC_Static);
    case 'D':
        return FuncClass(FC_Private | FC_Static | FC_Far);
    case 'E':
        return FuncClass(FC_Private | FC_Virtual);
    case 'F':
        return FuncClass(FC_Private | FC_Virtual | FC_Far);
    case 'G':
        return FuncClass(FC_Private | FC_StaticThisAdjust);
    case 'H':
        return FuncClass(FC_Private | FC_StaticThisAdjust | FC_Far);
    case 'I':
        return FuncClass(FC_Protected);
    case 'J':
        return FuncClass(FC_Protected | FC_Far);
    case 'K':
        return FuncClass(FC_Protected | FC_Static);
    case 'L':
        return FuncClass(FC_Protected | FC_Static | FC_Far);
    case 'M':
        return FuncClass(FC_Protected | FC_Virtual);
    case 'N':
        return FuncClass(FC_Protected | FC_Virtual | FC_Far);
    case 'O':
        return FuncClass(FC_Protected | FC_Virtual | FC_StaticThisAdjust);
    case 'P':
        return FuncClass(FC_Protected | FC_Virtual | FC_StaticThisAdjust | FC_Far);
    case 'Q':
        return FuncClass(FC_Public);
    case 'R':
        return FuncClass(FC_Public | FC_Far);
    case 'S':
        return FuncClass(FC_Public | FC_Static);
    case 'T':
        return FuncClass(FC_Public | FC_Static | FC_Far);
    case 'U':
        return FuncClass(FC_Public | FC_Virtual);
    case 'V':
        return FuncClass(FC_Public | FC_Virtual | FC_Far);
    case 'W':
        return FuncClass(FC_Public | FC_Virtual | FC_StaticThisAdjust);
    case 'X':
        return FuncClass(FC_Public | FC_Virtual | FC_StaticThisAdjust | FC_Far);
    case 'Y':
        return FuncClass(FC_Global);
    case 'Z':
        return FuncClass(FC_Global | FC_Far);
    case '$': {
        FuncClass VFlag = FC_VirtualThisAdjust;
        if (consumeFront(MangledName, 'R'))
            VFlag = FuncClass(VFlag | FC_VirtualThisAdjustEx);
        if (MangledName.empty())
            break;
        const char F = MangledName.front();
        MangledName.remove_prefix(1);
        switch (F) {
        case '0':
            return FuncClass(FC_Private | FC_Virtual | VFlag);
        case '1':
            return FuncClass(FC_Private | FC_Virtual | VFlag | FC_Far);
        case '2':
            return FuncClass(FC_Protected | FC_Virtual | VFlag);
        case '3':
            return FuncClass(FC_Protected | FC_Virtual | VFlag | FC_Far);
        case '4':
            return FuncClass(FC_Public | FC_Virtual | VFlag);
        case '5':
            return FuncClass(FC_Public | FC_Virtual | VFlag | FC_Far);
        }
    }
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<CallingConv> Demangler::demangleCallingConvention(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    const char F = MangledName.front();
    MangledName.remove_prefix(1);
    switch (F) {
    case 'A':
    case 'B':
        return CallingConv::Cdecl;
    case 'C':
    case 'D':
        return CallingConv::Pascal;
    case 'E':
    case 'F':
        return CallingConv::Thiscall;
    case 'G':
    case 'H':
        return CallingConv::Stdcall;
    case 'I':
    case 'J':
        return CallingConv::Fastcall;
    case 'M':
    case 'N':
        return CallingConv::Clrcall;
    case 'O':
    case 'P':
        return CallingConv::Eabi;
    case 'Q':
        return CallingConv::Vectorcall;
    case 'S':
        return CallingConv::Swift;
    case 'W':
        return CallingConv::SwiftAsync;
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<StorageClass> Demangler::demangleVariableStorageClass(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty() || !(MangledName.front() >= '0' && MangledName.front() <= '4')) {
        return ParseError::Invalid;
    }

    const char F = MangledName.front();
    MangledName.remove_prefix(1);
    switch (F) {
    case '0':
        return StorageClass::PrivateStatic;
    case '1':
        return StorageClass::ProtectedStatic;
    case '2':
        return StorageClass::PublicStatic;
    case '3':
        return StorageClass::Global;
    case '4':
        return StorageClass::FunctionLocalStatic;
    }
    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<std::pair<Qualifiers, bool>> Demangler::demangleQualifiers(
    std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    const char F = MangledName.front();
    MangledName.remove_prefix(1);
    switch (F) {
    // Member qualifiers
    case 'Q':
        return std::make_pair(Q_None, true);
    case 'R':
        return std::make_pair(Q_Const, true);
    case 'S':
        return std::make_pair(Q_Volatile, true);
    case 'T':
        return std::make_pair(Q_ConstVolatile, true);
    // Non-Member qualifiers
    case 'A':
        return std::make_pair(Q_None, false);
    case 'B':
        return std::make_pair(Q_Const, false);
    case 'C':
        return std::make_pair(Q_Volatile, false);
    case 'D':
        return std::make_pair(Q_ConstVolatile, false);
    }
    return ParseError::Invalid;
}

// <variable-type> ::= <type> <cvr-qualifiers>
//                 ::= <type> <pointee-cvr-qualifiers> # pointers, references
[[nodiscard]] inline ParseResult<Node*> Demangler::demangleType(std::string_view& MangledName,
                                                                QualifierMangleMode QMM) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Qualifiers Quals = Q_None;
    if (QMM == QualifierMangleMode::Mangle || (QMM == QualifierMangleMode::Result && consumeFront(MangledName, '?'))) {
        auto const Prefix = demangleQualifiers(MangledName);
        if (!Prefix)
            return Prefix.error();
        Quals = (*Prefix).first;
    }
    auto const Ty = demangleUnqualifiedType(MangledName);
    if (!Ty)
        return Ty.error();
    auto& Type = (*Ty)->type();
    Type.Quals = Qualifiers(Type.Quals | Quals);
    return Ty;
}

// Dispatch within demangleType's existing parse budget.
[[nodiscard]] inline ParseResult<Node*> Demangler::demangleUnqualifiedType(std::string_view& MangledName) {
    if (MangledName.empty())
        return ParseError::Invalid;
    if (isTagType(MangledName))
        return demangleClassType(MangledName);
    if (isPointerType(MangledName)) {
        auto const Member = isMemberPointer(MangledName);
        if (!Member)
            return Member.error();
        return *Member ? demangleMemberPointerType(MangledName) : demanglePointerType(MangledName);
    }
    if (isArrayType(MangledName))
        return demangleArrayType(MangledName);
    if (isFunctionType(MangledName)) {
        if (consumeFront(MangledName, "$$A8@@"))
            return demangleFunctionType(MangledName, true);
        if (!consumeFront(MangledName, "$$A6"))
            return ParseError::Invalid;
        return demangleFunctionType(MangledName, false);
    }
    if (isCustomType(MangledName))
        return demangleCustomType(MangledName);
    return demanglePrimitiveType(MangledName);
}

[[nodiscard]] inline ParseResult<bool> Demangler::demangleThrowSpecification(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (consumeFront(MangledName, "_E"))
        return true;
    if (consumeFront(MangledName, 'Z'))
        return false;

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFunctionType(std::string_view& MangledName,
                                                                        bool HasThisQuals) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* FTy = Arena.make<FunctionSignatureNode>();

    if (HasThisQuals) {
        auto const QualsResult = demanglePointerExtQualifiers(MangledName);
        if (!QualsResult)
            return QualsResult.error();
        FTy->type().Quals = *QualsResult;
        FTy->signature().RefQualifier = demangleFunctionRefQualifier(MangledName);
        auto const QualifiersResult = demangleQualifiers(MangledName);
        if (!QualifiersResult)
            return QualifiersResult.error();
        FTy->type().Quals = Qualifiers(FTy->type().Quals | (*QualifiersResult).first);
    }

    // Fields that appear on both member and non-member functions.
    auto const CallConventionResult = demangleCallingConvention(MangledName);
    if (!CallConventionResult)
        return CallConventionResult.error();
    FTy->signature().CallConvention = *CallConventionResult;

    // <return-type> ::= <type>
    //               ::= @ # structors (they have no declared return type)
    bool IsStructor = consumeFront(MangledName, '@');
    if (!IsStructor) {
        auto const ReturnTypeResult = demangleType(MangledName, QualifierMangleMode::Result);
        if (!ReturnTypeResult)
            return ReturnTypeResult.error();
        FTy->signature().ReturnType = *ReturnTypeResult;
    }

    auto const ParamsResult = demangleFunctionParameterList(MangledName, FTy->signature().IsVariadic);
    if (!ParamsResult)
        return ParamsResult.error();
    FTy->signature().Params = *ParamsResult;

    auto const IsNoexceptResult = demangleThrowSpecification(MangledName);
    if (!IsNoexceptResult)
        return IsNoexceptResult.error();
    FTy->signature().IsNoexcept = *IsNoexceptResult;

    return FTy;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFunctionEncoding(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    FuncClass ExtraFlags = FC_None;
    if (consumeFront(MangledName, "$$J0"))
        ExtraFlags = FC_ExternC;

    if (MangledName.empty()) {
        return ParseError::Invalid;
    }

    auto const FCResult = demangleFunctionClass(MangledName);
    if (!FCResult)
        return FCResult.error();
    FuncClass FC = *FCResult;
    FC = FuncClass(ExtraFlags | FC);

    Node* FSN = nullptr;
    Node* TTN = nullptr;
    if (FC & FC_StaticThisAdjust) {
        TTN = Arena.make<ThunkSignatureNode>();
        auto const StaticOffsetResult = demangleSigned(MangledName);
        if (!StaticOffsetResult)
            return StaticOffsetResult.error();
        TTN->as<ThunkSignatureNode>().ThisAdjust.StaticOffset = *StaticOffsetResult;
    }
    else if (FC & FC_VirtualThisAdjust) {
        TTN = Arena.make<ThunkSignatureNode>();
        if (FC & FC_VirtualThisAdjustEx) {
            auto const VBPtrOffsetResult = demangleSigned(MangledName);
            if (!VBPtrOffsetResult)
                return VBPtrOffsetResult.error();
            TTN->as<ThunkSignatureNode>().ThisAdjust.VBPtrOffset = *VBPtrOffsetResult;
            auto const VBOffsetOffsetResult = demangleSigned(MangledName);
            if (!VBOffsetOffsetResult)
                return VBOffsetOffsetResult.error();
            TTN->as<ThunkSignatureNode>().ThisAdjust.VBOffsetOffset = *VBOffsetOffsetResult;
        }
        auto const VtordispOffsetResult = demangleSigned(MangledName);
        if (!VtordispOffsetResult)
            return VtordispOffsetResult.error();
        TTN->as<ThunkSignatureNode>().ThisAdjust.VtordispOffset = *VtordispOffsetResult;
        auto const StaticOffsetResult = demangleSigned(MangledName);
        if (!StaticOffsetResult)
            return StaticOffsetResult.error();
        TTN->as<ThunkSignatureNode>().ThisAdjust.StaticOffset = *StaticOffsetResult;
    }

    if (FC & FC_NoParameterList) {
        // This is an extern "C" function whose full signature hasn't been mangled.
        // This happens when we need to mangle a local symbol inside of an extern
        // "C" function.
        FSN = Arena.make<FunctionSignatureNode>();
    }
    else {
        bool HasThisQuals = !(FC & (FC_Global | FC_Static));
        auto const FSNResult = demangleFunctionType(MangledName, HasThisQuals);
        if (!FSNResult)
            return FSNResult.error();
        FSN = *FSNResult;
    }

    if (TTN) {
        TTN->signature() = FSN->signature();
        FSN = TTN;
    }
    FSN->signature().FunctionClass = FC;

    Node* Symbol = Arena.make<FunctionSymbolNode>();
    Symbol->as<FunctionSymbolNode>().Signature = FSN;
    return Symbol;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleCustomType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(startsWith(MangledName, '?'))) {
        return ParseError::Invalid;
    }
    MangledName.remove_prefix(1);

    Node* CTN = Arena.make<CustomTypeNode>();
    auto const IdentifierResult = demangleUnqualifiedTypeName(MangledName, /*Memorize=*/true);
    if (!IdentifierResult)
        return IdentifierResult.error();
    CTN->as<CustomTypeNode>().Identifier = *IdentifierResult;
    if (!consumeFront(MangledName, '@'))
        return ParseError::Invalid;

    return CTN;
}

// Reads a primitive type.
[[nodiscard]] inline ParseResult<Node*> Demangler::demanglePrimitiveType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (consumeFront(MangledName, "$$T"))
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Nullptr);

    char const F = popFront(MangledName);
    switch (F) {
    case 'X':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Void);
    case 'D':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Char);
    case 'C':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Schar);
    case 'E':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Uchar);
    case 'F':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Short);
    case 'G':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Ushort);
    case 'H':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Int);
    case 'I':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Uint);
    case 'J':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Long);
    case 'K':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Ulong);
    case 'M':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Float);
    case 'N':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Double);
    case 'O':
        return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Ldouble);
    case '_': {
        if (MangledName.empty()) {
            return ParseError::Invalid;
        }
        const char F = MangledName.front();
        MangledName.remove_prefix(1);
        switch (F) {
        case 'N':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Bool);
        case 'J':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Int64);
        case 'K':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Uint64);
        case 'W':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Wchar);
        case 'Q':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Char8);
        case 'S':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Char16);
        case 'U':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Char32);
        case 'P':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::Auto);
        case 'T':
            return Arena.make<PrimitiveTypeNode>(PrimitiveKind::DecltypeAuto);
        }
        break;
    }
    }
    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleClassType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* TT = nullptr;

    char const F = popFront(MangledName);
    switch (F) {
    case 'T':
        TT = Arena.make<TagTypeNode>(TagKind::Union);
        break;
    case 'U':
        TT = Arena.make<TagTypeNode>(TagKind::Struct);
        break;
    case 'V':
        TT = Arena.make<TagTypeNode>(TagKind::Class);
        break;
    case 'W':
        if (!consumeFront(MangledName, '4')) {
            return ParseError::Invalid;
        }
        TT = Arena.make<TagTypeNode>(TagKind::Enum);
        break;
    default:
        return ParseError::Invalid;
    }

    auto const QualifiedNameResult = demangleFullyQualifiedTypeName(MangledName);
    if (!QualifiedNameResult)
        return QualifiedNameResult.error();
    TT->as<TagTypeNode>().QualifiedName = *QualifiedNameResult;
    return TT;
}

// <pointer-type> ::= E? <pointer-cvr-qualifiers> <ext-qualifiers> <type>
//                       # the E is required for 64-bit non-static pointers
[[nodiscard]] inline ParseResult<Node*> Demangler::demanglePointerType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* Pointer = Arena.make<PointerTypeNode>();

    std::tie(Pointer->type().Quals, Pointer->as<PointerTypeNode>().Affinity) = demanglePointerCVQualifiers(MangledName);

    if (consumeFront(MangledName, "6")) {
        auto const PointeeResult = demangleFunctionType(MangledName, false);
        if (!PointeeResult)
            return PointeeResult.error();
        Pointer->as<PointerTypeNode>().Pointee = *PointeeResult;
        return Pointer;
    }

    auto const ExtQualsResult = demanglePointerExtQualifiers(MangledName);
    if (!ExtQualsResult)
        return ExtQualsResult.error();
    Qualifiers ExtQuals = *ExtQualsResult;
    Pointer->type().Quals = Qualifiers(Pointer->type().Quals | ExtQuals);

    auto const PointerAuthQualifierResult = createPointerAuthQualifier(MangledName);
    if (!PointerAuthQualifierResult)
        return PointerAuthQualifierResult.error();
    Pointer->as<PointerTypeNode>().PointerAuthQualifier = *PointerAuthQualifierResult;

    auto const PointeeResult = demangleType(MangledName, QualifierMangleMode::Mangle);
    if (!PointeeResult)
        return PointeeResult.error();
    Pointer->as<PointerTypeNode>().Pointee = *PointeeResult;
    return Pointer;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleMemberPointerType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Node* Pointer = Arena.make<PointerTypeNode>();

    std::tie(Pointer->type().Quals, Pointer->as<PointerTypeNode>().Affinity) = demanglePointerCVQualifiers(MangledName);
    if (Pointer->as<PointerTypeNode>().Affinity != PointerAffinity::Pointer) {
        return ParseError::Invalid;
    }

    auto const ExtQualsResult = demanglePointerExtQualifiers(MangledName);
    if (!ExtQualsResult)
        return ExtQualsResult.error();
    Qualifiers ExtQuals = *ExtQualsResult;
    Pointer->type().Quals = Qualifiers(Pointer->type().Quals | ExtQuals);

    // isMemberPointer() only returns true if there is at least one character
    // after the qualifiers.
    if (consumeFront(MangledName, "8")) {
        auto const ClassParentResult = demangleFullyQualifiedTypeName(MangledName);
        if (!ClassParentResult)
            return ClassParentResult.error();
        Pointer->as<PointerTypeNode>().ClassParent = *ClassParentResult;
        auto const PointeeResult = demangleFunctionType(MangledName, true);
        if (!PointeeResult)
            return PointeeResult.error();
        Pointer->as<PointerTypeNode>().Pointee = *PointeeResult;
    }
    else {
        Qualifiers PointeeQuals = Q_None;
        bool IsMember = false;
        auto const QualifiersResult = demangleQualifiers(MangledName);
        if (!QualifiersResult)
            return QualifiersResult.error();
        std::tie(PointeeQuals, IsMember) = *QualifiersResult;
        if (!IsMember) {
            return ParseError::Invalid;
        }
        auto const ClassParentResult = demangleFullyQualifiedTypeName(MangledName);
        if (!ClassParentResult)
            return ClassParentResult.error();
        Pointer->as<PointerTypeNode>().ClassParent = *ClassParentResult;

        auto const PointeeResult = demangleType(MangledName, QualifierMangleMode::Drop);
        if (!PointeeResult)
            return PointeeResult.error();
        Pointer->as<PointerTypeNode>().Pointee = *PointeeResult;
        if (Pointer->as<PointerTypeNode>().Pointee)
            Pointer->as<PointerTypeNode>().Pointee->type().Quals = PointeeQuals;
    }

    return Pointer;
}

[[nodiscard]] inline ParseResult<Qualifiers> Demangler::demanglePointerExtQualifiers(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    Qualifiers Quals = Q_None;
    if (consumeFront(MangledName, 'E'))
        Quals = Qualifiers(Quals | Q_Pointer64);
    if (consumeFront(MangledName, 'I'))
        Quals = Qualifiers(Quals | Q_Restrict);
    if (consumeFront(MangledName, 'F'))
        Quals = Qualifiers(Quals | Q_Unaligned);

    return Quals;
}

[[nodiscard]] inline ParseResult<std::optional<PointerAuthQualifierNode::ArgArray>>
Demangler::demanglePointerAuthQualifier(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!consumeFront(MangledName, "__ptrauth"))
        return std::optional<PointerAuthQualifierNode::ArgArray>{};

    constexpr unsigned NumArgs = PointerAuthQualifierNode::NumArgs;
    PointerAuthQualifierNode::ArgArray Array;

    for (unsigned I = 0; I < NumArgs; ++I) {
        bool IsNegative = false;
        uint64_t Value = 0;
        auto const NumberResult = demangleNumber(MangledName);
        if (!NumberResult)
            return NumberResult.error();
        std::tie(Value, IsNegative) = *NumberResult;
        if (IsNegative) {
            return ParseError::Invalid;
        }

        Array[I] = Value;
    }

    return std::optional{Array};
}

[[nodiscard]] inline ParseResult<Node*> Demangler::createPointerAuthQualifier(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    constexpr unsigned NumArgs = PointerAuthQualifierNode::NumArgs;
    auto const ValsResult = demanglePointerAuthQualifier(MangledName);
    if (!ValsResult)
        return ValsResult.error();
    std::optional<PointerAuthQualifierNode::ArgArray> Vals = *ValsResult;

    if (!Vals)
        return nullptr;

    Node* PtrAuthQual = Arena.make<PointerAuthQualifierNode>();
    Node* Array = Arena.make<NodeArrayNode>();
    PtrAuthQual->as<PointerAuthQualifierNode>().Components = Array;
    Array->as<NodeArrayNode>().Nodes.resize(NumArgs);

    for (unsigned I = 0; I < NumArgs; ++I)
        Array->as<NodeArrayNode>().Nodes[I] = Arena.make<IntegerLiteralNode>((*Vals)[I], false);

    return PtrAuthQual;
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleArrayType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    if (!(MangledName.starts_with('Y'))) {
        return ParseError::Invalid;
    }
    MangledName.remove_prefix(1);

    uint64_t Rank = 0;
    bool IsNegative = false;
    auto const NumberResult = demangleNumber(MangledName);
    if (!NumberResult)
        return NumberResult.error();
    std::tie(Rank, IsNegative) = *NumberResult;
    if (IsNegative || Rank == 0 || Rank > MangledName.size()) {
        return ParseError::Invalid;
    }

    Node* ATy = Arena.make<ArrayTypeNode>();
    auto* Dimensions = Arena.make<NodeArrayNode>();

    for (uint64_t I = 0; I < Rank; ++I) {
        uint64_t D = 0;
        auto const NumberResult = demangleNumber(MangledName);
        if (!NumberResult)
            return NumberResult.error();
        std::tie(D, IsNegative) = *NumberResult;
        if (IsNegative) {
            return ParseError::Invalid;
        }
        Dimensions->as<NodeArrayNode>().Nodes.push_back(Arena.make<IntegerLiteralNode>(D, IsNegative));
    }
    ATy->as<ArrayTypeNode>().Dimensions = Dimensions;

    if (consumeFront(MangledName, "$$C")) {
        bool IsMember = false;
        auto const QualifiersResult = demangleQualifiers(MangledName);
        if (!QualifiersResult)
            return QualifiersResult.error();
        std::tie(ATy->type().Quals, IsMember) = *QualifiersResult;
        if (IsMember) {
            return ParseError::Invalid;
        }
    }

    auto const ElementTypeResult = demangleType(MangledName, QualifierMangleMode::Drop);
    if (!ElementTypeResult)
        return ElementTypeResult.error();
    ATy->as<ArrayTypeNode>().ElementType = *ElementTypeResult;
    return ATy;
}

// Reads a function's parameters.
[[nodiscard]] inline ParseResult<Node*> Demangler::demangleFunctionParameterList(std::string_view& MangledName,
                                                                                 bool& IsVariadic) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    // Empty parameter list.
    if (consumeFront(MangledName, 'X'))
        return nullptr;

    std::vector<Node*> Params;
    while (!startsWith(MangledName, '@') && !startsWith(MangledName, 'Z')) {
        if (startsWithDigit(MangledName)) {
            size_t N = MangledName[0] - '0';
            if (N >= Backrefs.FunctionParamCount) {
                return ParseError::Invalid;
            }
            MangledName.remove_prefix(1);

            Params.push_back(Backrefs.FunctionParams[N]);
            continue;
        }

        size_t OldSize = MangledName.size();

        auto const TNResult = demangleType(MangledName, QualifierMangleMode::Drop);
        if (!TNResult)
            return TNResult.error();
        Node* TN = *TNResult;

        Params.push_back(TN);

        size_t CharsConsumed = OldSize - MangledName.size();
        if (CharsConsumed == 0) {
            return ParseError::Invalid;
        }

        // Single-letter types are ignored for backreferences because memorizing
        // them doesn't save anything.
        if (Backrefs.FunctionParamCount <= 9 && CharsConsumed > 1)
            Backrefs.FunctionParams[Backrefs.FunctionParamCount++] = TN;
    }

    Node* NA = Arena.make<NodeArrayNode>();
    NA->as<NodeArrayNode>().Nodes = std::move(Params);
    // A non-empty parameter list is terminated by either 'Z' (variadic) parameter
    // list or '@' (non variadic).  Careful not to consume "@Z", as in that case
    // the following Z could be a throw specifier.
    if (consumeFront(MangledName, '@'))
        return NA;

    if (consumeFront(MangledName, 'Z')) {
        IsVariadic = true;
        return NA;
    }

    return ParseError::Invalid;
}

[[nodiscard]] inline ParseResult<Parsed> Demangler::parseThunkOffsets(std::string_view& MangledName, char Specifier,
                                                                      TemplateParameterReferenceNode& Ref) {
    int Count{};
    switch (Specifier) {
    case '1':
        return Parsed{};
    case 'H':
        Count = 1;
        break;
    case 'I':
    case 'F':
        Count = 2;
        break;
    case 'J':
    case 'G':
        Count = 3;
        break;
    default:
        return ParseError::Invalid;
    }
    for (int I = 0; I < Count; ++I) {
        auto const Offset = demangleSigned(MangledName);
        if (!Offset)
            return Offset.error();
        Ref.ThunkOffsets[I] = *Offset;
    }
    Ref.ThunkOffsetCount = Count;
    return Parsed{};
}

[[nodiscard]] inline ParseResult<Node*> Demangler::demangleTemplateParameterList(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return ParseError::Budget;
    std::vector<Node*> Params;

    while (!startsWith(MangledName, '@')) {
        if (consumeFront(MangledName, "$S") || consumeFront(MangledName, "$$V") || consumeFront(MangledName, "$$$V") ||
            consumeFront(MangledName, "$$Z")) {
            // parameter pack separator
            continue;
        }

        // Template parameter lists don't participate in back-referencing.
        Node* TP = nullptr;

        // <auto-nttp> ::= $ M <type> <nttp>
        const bool IsAutoNTTP = consumeFront(MangledName, "$M");
        if (IsAutoNTTP) {
            // The deduced type of the auto NTTP parameter isn't printed so
            // we want to ignore the AST created from demangling the type.
            // The unused AST is still owned by the parser and destroyed on return.
            auto const TypeResult = demangleType(MangledName, QualifierMangleMode::Drop);
            if (!TypeResult)
                return TypeResult.error();
        }

        if (consumeFront(MangledName, "$$Y")) {
            // Template alias
            auto const TPResult = demangleFullyQualifiedTypeName(MangledName);
            if (!TPResult)
                return TPResult.error();
            TP = *TPResult;
        }
        else if (consumeFront(MangledName, "$$B")) {
            // Array
            auto const TPResult = demangleType(MangledName, QualifierMangleMode::Drop);
            if (!TPResult)
                return TPResult.error();
            TP = *TPResult;
        }
        else if (consumeFront(MangledName, "$$C")) {
            // Type has qualifiers.
            auto const TPResult = demangleType(MangledName, QualifierMangleMode::Mangle);
            if (!TPResult)
                return TPResult.error();
            TP = *TPResult;
        }
        else if (startsWith(MangledName, "$1", "1", !IsAutoNTTP) || startsWith(MangledName, "$H", "H", !IsAutoNTTP) ||
                 startsWith(MangledName, "$I", "I", !IsAutoNTTP) || startsWith(MangledName, "$J", "J", !IsAutoNTTP)) {
            // Pointer to member
            TP = Arena.make<TemplateParameterReferenceNode>();
            auto& Ref = TP->as<TemplateParameterReferenceNode>();
            Ref.IsMemberPointer = true;

            if (!IsAutoNTTP)
                MangledName.remove_prefix(1); // Remove leading '$'

            // 1 - single inheritance       <name>
            // H - multiple inheritance     <name> <number>
            // I - virtual inheritance      <name> <number> <number>
            // J - unspecified inheritance  <name> <number> <number> <number>
            char InheritanceSpecifier = MangledName.front();
            MangledName.remove_prefix(1);
            Node* S = nullptr;
            if (startsWith(MangledName, '?')) {
                auto const SResult = parse(MangledName);
                if (!SResult)
                    return SResult.error();
                S = *SResult;
                if (!S->symbol().Name) {
                    return ParseError::Invalid;
                }
                auto const MemorizeIdentifierResult = memorizeIdentifier(S->symbol().Name->getUnqualifiedIdentifier());
                if (!MemorizeIdentifierResult)
                    return MemorizeIdentifierResult.error();
            }

            auto const Offsets = parseThunkOffsets(MangledName, InheritanceSpecifier, Ref);
            if (!Offsets)
                return Offsets.error();
            Ref.Affinity = PointerAffinity::Pointer;
            Ref.Symbol = S;
        }
        else if (startsWith(MangledName, "$E?")) {
            consumeFront(MangledName, "$E");
            // Reference to symbol
            TP = Arena.make<TemplateParameterReferenceNode>();
            auto& Ref = TP->as<TemplateParameterReferenceNode>();
            auto const SymbolResult = parse(MangledName);
            if (!SymbolResult)
                return SymbolResult.error();
            Ref.Symbol = *SymbolResult;
            Ref.Affinity = PointerAffinity::Reference;
        }
        else if (startsWith(MangledName, "$F", "F", !IsAutoNTTP) || startsWith(MangledName, "$G", "G", !IsAutoNTTP)) {
            TP = Arena.make<TemplateParameterReferenceNode>();
            auto& Ref = TP->as<TemplateParameterReferenceNode>();

            // Data member pointer.
            if (!IsAutoNTTP)
                MangledName.remove_prefix(1); // Remove leading '$'
            char InheritanceSpecifier = MangledName.front();
            MangledName.remove_prefix(1);

            auto const Offsets = parseThunkOffsets(MangledName, InheritanceSpecifier, Ref);
            if (!Offsets)
                return Offsets.error();
            Ref.IsMemberPointer = true;
        }

        else if (consumeFront(MangledName, "$0", "0", !IsAutoNTTP)) {
            // Integral non-type template parameter
            bool IsNegative = false;
            uint64_t Value = 0;
            auto const NumberResult = demangleNumber(MangledName);
            if (!NumberResult)
                return NumberResult.error();
            std::tie(Value, IsNegative) = *NumberResult;

            TP = Arena.make<IntegerLiteralNode>(Value, IsNegative);
        }
        else {
            auto const TPResult = demangleType(MangledName, QualifierMangleMode::Drop);
            if (!TPResult)
                return TPResult.error();
            TP = *TPResult;
        }

        Params.push_back(TP);
    }

    // Template parameter lists cannot be variadic, so it can only be terminated
    // by @ (as opposed to 'Z' in the function parameter case).
    if (!consumeFront(MangledName, '@'))
        return ParseError::Invalid;
    auto* Result = Arena.make<NodeArrayNode>();
    Result->as<NodeArrayNode>().Nodes = std::move(Params);
    return Result;
}

} // namespace cxxdemangle::detail::msvc
