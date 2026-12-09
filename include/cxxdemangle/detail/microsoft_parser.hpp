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

#include "microsoft_nodes.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace cxxdemangle::detail::msvc {

// Standard-library ownership replaces LLVM's arena. AST edges are non-owning;
// deleting this vector destroys each polymorphic node exactly once.
class NodeStore {
public:
    template<typename T, typename... Args>
    T* make(Args&&... ConstructorArgs) {
        auto Owned = std::make_unique<T>(std::forward<Args>(ConstructorArgs)...);
        auto* Result = Owned.get();
        Nodes.push_back(std::move(Owned));
        return Result;
    }

    [[nodiscard]] std::size_t nodeCount() const {
        return Nodes.size();
    }

    [[nodiscard]] std::string_view save(std::string_view Borrowed) {
        Strings.emplace_back(Borrowed);
        return Strings.back();
    }

private:
    std::vector<std::unique_ptr<Node>> Nodes;
    std::deque<std::string> Strings;
};

struct BackrefContext {
    static constexpr size_t Max = 10;

    TypeNode* FunctionParams[Max]{};
    size_t FunctionParamCount = 0;

    // The first 10 BackReferences in a mangled name can be back-referenced by
    // special name @[0-9]. This is a storage for the first 10 BackReferences.
    NamedIdentifierNode* Names[Max]{};
    size_t NamesCount = 0;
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

// Demangler class takes the main role in demangling symbols.
// It has a set of functions to parse mangled symbols into Type instances.
// It also has a set of functions to convert Type instances to strings.
class Demangler {
public:
    Demangler() = default;
    ~Demangler() = default;

    // You are supposed to call parse() first and then check if error is true.  If
    // it is false, call output() to write the formatted name to the given stream.
    SymbolNode* parse(std::string_view& MangledName);

    // True if an error occurred.
    bool Error = false;

private:
    SymbolNode* demangleEncodedSymbol(std::string_view& MangledName, QualifiedNameNode* QN);
    SymbolNode* demangleDeclarator(std::string_view& MangledName);
    SymbolNode* demangleMD5Name(std::string_view& MangledName);
    SymbolNode* demangleTypeinfoName(std::string_view& MangledName);

    VariableSymbolNode* demangleVariableEncoding(std::string_view& MangledName, StorageClass SC);
    FunctionSymbolNode* demangleFunctionEncoding(std::string_view& MangledName);

    Qualifiers demanglePointerExtQualifiers(std::string_view& MangledName);

    bool isMemberPointer(std::string_view MangledName, bool& Error);

    std::optional<PointerAuthQualifierNode::ArgArray> demanglePointerAuthQualifier(std::string_view& MangledName);

    PointerAuthQualifierNode* createPointerAuthQualifier(std::string_view& MangledName);

    // Parser functions. This is a recursive-descent parser.
    TypeNode* demangleType(std::string_view& MangledName, QualifierMangleMode QMM);
    PrimitiveTypeNode* demanglePrimitiveType(std::string_view& MangledName);
    CustomTypeNode* demangleCustomType(std::string_view& MangledName);
    TagTypeNode* demangleClassType(std::string_view& MangledName);
    PointerTypeNode* demanglePointerType(std::string_view& MangledName);
    PointerTypeNode* demangleMemberPointerType(std::string_view& MangledName);
    FunctionSignatureNode* demangleFunctionType(std::string_view& MangledName, bool HasThisQuals);

    ArrayTypeNode* demangleArrayType(std::string_view& MangledName);

    NodeArrayNode* demangleFunctionParameterList(std::string_view& MangledName, bool& IsVariadic);
    NodeArrayNode* demangleTemplateParameterList(std::string_view& MangledName);

    std::pair<uint64_t, bool> demangleNumber(std::string_view& MangledName);
    uint64_t demangleUnsigned(std::string_view& MangledName);
    int64_t demangleSigned(std::string_view& MangledName);

    void memorizeString(std::string_view s);
    void memorizeIdentifier(IdentifierNode* Identifier);

    /// Allocate a copy of \p Borrowed into memory that we own.
    std::string_view copyString(std::string_view Borrowed);

    QualifiedNameNode* demangleFullyQualifiedTypeName(std::string_view& MangledName);
    QualifiedNameNode* demangleFullyQualifiedSymbolName(std::string_view& MangledName);

    IdentifierNode* demangleUnqualifiedTypeName(std::string_view& MangledName, bool Memorize);
    IdentifierNode* demangleUnqualifiedSymbolName(std::string_view& MangledName, NameBackrefBehavior NBB);

    QualifiedNameNode* demangleNameScopeChain(std::string_view& MangledName, IdentifierNode* UnqualifiedName);
    IdentifierNode* demangleNameScopePiece(std::string_view& MangledName);

    NamedIdentifierNode* demangleBackRefName(std::string_view& MangledName);
    IdentifierNode* demangleTemplateInstantiationName(std::string_view& MangledName, NameBackrefBehavior NBB);
    IntrinsicFunctionKind translateIntrinsicFunctionCode(char CH, FunctionIdentifierCodeGroup Group);
    IdentifierNode* demangleFunctionIdentifierCode(std::string_view& MangledName);
    IdentifierNode* demangleFunctionIdentifierCode(std::string_view& MangledName, FunctionIdentifierCodeGroup Group);
    StructorIdentifierNode* demangleStructorIdentifier(std::string_view& MangledName, bool IsDestructor);
    ConversionOperatorIdentifierNode* demangleConversionOperatorIdentifier(std::string_view& MangledName);
    LiteralOperatorIdentifierNode* demangleLiteralOperatorIdentifier(std::string_view& MangledName);

    SymbolNode* demangleSpecialIntrinsic(std::string_view& MangledName);
    SpecialTableSymbolNode* demangleSpecialTableSymbolNode(std::string_view& MangledName, SpecialIntrinsicKind SIK);
    LocalStaticGuardVariableNode* demangleLocalStaticGuard(std::string_view& MangledName, bool IsThread);
    VariableSymbolNode* demangleUntypedVariable(NodeStore& Arena, std::string_view& MangledName,
                                                std::string_view VariableName);
    VariableSymbolNode* demangleRttiBaseClassDescriptorNode(NodeStore& Arena, std::string_view& MangledName);
    FunctionSymbolNode* demangleInitFiniStub(std::string_view& MangledName, bool IsDestructor);

    NamedIdentifierNode* demangleSimpleName(std::string_view& MangledName, bool Memorize);
    NamedIdentifierNode* demangleAnonymousNamespaceName(std::string_view& MangledName);
    NamedIdentifierNode* demangleLocallyScopedNamePiece(std::string_view& MangledName);
    EncodedStringLiteralNode* demangleStringLiteral(std::string_view& MangledName);
    FunctionSymbolNode* demangleVcallThunkNode(std::string_view& MangledName);

    std::string_view demangleSimpleString(std::string_view& MangledName, bool Memorize);

    FuncClass demangleFunctionClass(std::string_view& MangledName);
    CallingConv demangleCallingConvention(std::string_view& MangledName);
    StorageClass demangleVariableStorageClass(std::string_view& MangledName);
    bool demangleThrowSpecification(std::string_view& MangledName);
    wchar_t demangleWcharLiteral(std::string_view& MangledName);
    uint8_t demangleCharLiteral(std::string_view& MangledName);

    std::pair<Qualifiers, bool> demangleQualifiers(std::string_view& MangledName);

    // Each parsing call charges work and depth; the entry point also limits input.
    class ParseScope {
    public:
        explicit ParseScope(Demangler& D)
            : Parser(D) {
            Active = !D.Error && D.Depth < MaxParseDepth && D.Steps < MaxParseSteps && D.Arena.nodeCount() < MaxNodes;
            if (Active) {
                ++D.Depth;
                ++D.Steps;
            }
            else {
                D.Error = true;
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

inline bool startsWithDigit(std::string_view S) {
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

inline bool Demangler::isMemberPointer(std::string_view MangledName, bool& Error) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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
        Error = true;
        return {};
    }

    // If it starts with a number, then 6 indicates a non-member function
    // pointer, and 8 indicates a member function pointer.
    if (startsWithDigit(MangledName)) {
        if (MangledName[0] != '6' && MangledName[0] != '8') {
            Error = true;
            return false;
        }
        return (MangledName[0] == '8');
    }

    // Remove ext qualifiers since those can appear on either type and are
    // therefore not indicative.
    consumeFront(MangledName, 'E'); // 64-bit
    consumeFront(MangledName, 'I'); // restrict
    consumeFront(MangledName, 'F'); // unaligned
    demanglePointerAuthQualifier(MangledName);

    if (MangledName.empty()) {
        Error = true;
        return false;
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
        Error = true;
        return false;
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
        return std::make_pair(Qualifiers(Q_Const | Q_Volatile), PointerAffinity::Pointer);
    }
    // This function is only called if isPointerType() returns true,
    // and it only returns true for the six cases listed above.
    return {};
}

inline std::string_view Demangler::copyString(std::string_view Borrowed) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (Borrowed.size() > MaxOutputBytes - SavedBytes) {
        Error = true;
        return {};
    }
    SavedBytes += Borrowed.size();
    return Arena.save(Borrowed);
}

inline SpecialTableSymbolNode* Demangler::demangleSpecialTableSymbolNode(std::string_view& MangledName,
                                                                         SpecialIntrinsicKind K) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    NamedIdentifierNode* NI = Arena.make<NamedIdentifierNode>();
    switch (K) {
    case SpecialIntrinsicKind::Vftable:
        NI->Name = "`vftable'";
        break;
    case SpecialIntrinsicKind::Vbtable:
        NI->Name = "`vbtable'";
        break;
    case SpecialIntrinsicKind::LocalVftable:
        NI->Name = "`local vftable'";
        break;
    case SpecialIntrinsicKind::RttiCompleteObjLocator:
        NI->Name = "`RTTI Complete Object Locator'";
        break;
    default:
        Error = true;
        return {};
    }
    QualifiedNameNode* QN = demangleNameScopeChain(MangledName, NI);
    SpecialTableSymbolNode* STSN = Arena.make<SpecialTableSymbolNode>();
    STSN->Name = QN;
    bool IsMember = false;
    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }
    char Front = MangledName.front();
    MangledName.remove_prefix(1);
    if (Front != '6' && Front != '7') {
        Error = true;
        return nullptr;
    }

    std::tie(STSN->Quals, IsMember) = demangleQualifiers(MangledName);

    std::vector<Node*> Targets;
    while (!consumeFront(MangledName, '@')) {
        QualifiedNameNode* QN = demangleFullyQualifiedTypeName(MangledName);
        if (Error)
            return nullptr;
        if (!(QN)) {
            Error = true;
            return {};
        }
        Targets.push_back(QN);
    }

    if (!Targets.empty()) {
        STSN->TargetNames = Arena.make<NodeArrayNode>();
        STSN->TargetNames->Nodes = std::move(Targets);
    }

    return STSN;
}

inline LocalStaticGuardVariableNode* Demangler::demangleLocalStaticGuard(std::string_view& MangledName, bool IsThread) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    LocalStaticGuardIdentifierNode* LSGI = Arena.make<LocalStaticGuardIdentifierNode>();
    LSGI->IsThread = IsThread;
    QualifiedNameNode* QN = demangleNameScopeChain(MangledName, LSGI);
    LocalStaticGuardVariableNode* LSGVN = Arena.make<LocalStaticGuardVariableNode>();
    LSGVN->Name = QN;

    if (consumeFront(MangledName, "4IA"))
        LSGVN->IsVisible = false;
    else if (consumeFront(MangledName, "5"))
        LSGVN->IsVisible = true;
    else {
        Error = true;
        return nullptr;
    }

    if (!MangledName.empty())
        LSGI->ScopeIndex = demangleUnsigned(MangledName);
    return LSGVN;
}

inline NamedIdentifierNode* synthesizeNamedIdentifier(NodeStore& Arena, std::string_view Name) {
    NamedIdentifierNode* Id = Arena.make<NamedIdentifierNode>();
    Id->Name = Name;
    return Id;
}

inline QualifiedNameNode* synthesizeQualifiedName(NodeStore& Arena, IdentifierNode* Identifier) {
    QualifiedNameNode* QN = Arena.make<QualifiedNameNode>();
    QN->Components = Arena.make<NodeArrayNode>();
    QN->Components->Nodes.push_back(Identifier);
    return QN;
}

inline QualifiedNameNode* synthesizeQualifiedName(NodeStore& Arena, std::string_view Name) {
    NamedIdentifierNode* Id = synthesizeNamedIdentifier(Arena, Name);
    return synthesizeQualifiedName(Arena, Id);
}

inline VariableSymbolNode* synthesizeType(NodeStore& Arena, TypeNode* Type, std::string_view Description) {
    TypeSymbolNode* VSN = Arena.make<TypeSymbolNode>();
    VSN->Type = Type;
    VSN->Name = synthesizeQualifiedName(Arena, Description);
    return VSN;
}

inline VariableSymbolNode* Demangler::demangleUntypedVariable(NodeStore& Arena, std::string_view& MangledName,
                                                              std::string_view VariableName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    NamedIdentifierNode* NI = synthesizeNamedIdentifier(Arena, VariableName);
    QualifiedNameNode* QN = demangleNameScopeChain(MangledName, NI);
    VariableSymbolNode* VSN = Arena.make<VariableSymbolNode>();
    VSN->Name = QN;
    if (consumeFront(MangledName, "8"))
        return VSN;

    Error = true;
    return nullptr;
}

inline VariableSymbolNode* Demangler::demangleRttiBaseClassDescriptorNode(NodeStore& Arena,
                                                                          std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    RttiBaseClassDescriptorNode* RBCDN = Arena.make<RttiBaseClassDescriptorNode>();
    RBCDN->NVOffset = demangleUnsigned(MangledName);
    RBCDN->VBPtrOffset = demangleSigned(MangledName);
    RBCDN->VBTableOffset = demangleUnsigned(MangledName);
    RBCDN->Flags = demangleUnsigned(MangledName);
    if (Error)
        return nullptr;

    VariableSymbolNode* VSN = Arena.make<VariableSymbolNode>();
    VSN->Name = demangleNameScopeChain(MangledName, RBCDN);
    if (!consumeFront(MangledName, '8')) {
        Error = true;
        return nullptr;
    }
    return VSN;
}

inline FunctionSymbolNode* Demangler::demangleInitFiniStub(std::string_view& MangledName, bool IsDestructor) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    DynamicStructorIdentifierNode* DSIN = Arena.make<DynamicStructorIdentifierNode>();
    DSIN->IsDestructor = IsDestructor;

    bool IsKnownStaticDataMember = false;
    if (consumeFront(MangledName, '?'))
        IsKnownStaticDataMember = true;

    SymbolNode* Symbol = demangleDeclarator(MangledName);
    if (Error)
        return nullptr;

    FunctionSymbolNode* FSN = nullptr;

    if (Symbol->kind() == NodeKind::VariableSymbol) {
        DSIN->Variable = static_cast<VariableSymbolNode*>(Symbol);

        // Older versions of clang mangled this type of symbol incorrectly.  They
        // would omit the leading ? and they would only emit a single @ at the end.
        // The correct mangling is a leading ? and 2 trailing @ signs.  Handle
        // both cases.
        int AtCount = IsKnownStaticDataMember ? 2 : 1;
        for (int I = 0; I < AtCount; ++I) {
            if (consumeFront(MangledName, '@'))
                continue;
            Error = true;
            return nullptr;
        }

        FSN = demangleFunctionEncoding(MangledName);
        if (FSN)
            FSN->Name = synthesizeQualifiedName(Arena, DSIN);
    }
    else {
        if (IsKnownStaticDataMember) {
            // This was supposed to be a static data member, but we got a function.
            Error = true;
            return nullptr;
        }

        FSN = static_cast<FunctionSymbolNode*>(Symbol);
        DSIN->Name = Symbol->Name;
        FSN->Name = synthesizeQualifiedName(Arena, DSIN);
    }

    return FSN;
}

inline SymbolNode* Demangler::demangleSpecialIntrinsic(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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
        TypeNode* T = demangleType(MangledName, QualifierMangleMode::Result);
        if (Error)
            break;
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
        Error = true;
        return {}; // Never returned by consumeSpecialIntrinsicKind.
    }
    Error = true;
    return nullptr;
}

inline IdentifierNode* Demangler::demangleFunctionIdentifierCode(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, '?'))) {
        Error = true;
        return {};
    }
    MangledName.remove_prefix(1);
    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }

    if (consumeFront(MangledName, "__"))
        return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::DoubleUnder);
    if (consumeFront(MangledName, "_"))
        return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::Under);
    return demangleFunctionIdentifierCode(MangledName, FunctionIdentifierCodeGroup::Basic);
}

inline StructorIdentifierNode* Demangler::demangleStructorIdentifier(std::string_view&, bool IsDestructor) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    StructorIdentifierNode* N = Arena.make<StructorIdentifierNode>();
    N->IsDestructor = IsDestructor;
    return N;
}

inline ConversionOperatorIdentifierNode* Demangler::demangleConversionOperatorIdentifier(std::string_view&) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    ConversionOperatorIdentifierNode* N = Arena.make<ConversionOperatorIdentifierNode>();
    return N;
}

inline LiteralOperatorIdentifierNode* Demangler::demangleLiteralOperatorIdentifier(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    LiteralOperatorIdentifierNode* N = Arena.make<LiteralOperatorIdentifierNode>();
    N->Name = demangleSimpleString(MangledName, /*Memorize=*/false);
    return N;
}

inline IntrinsicFunctionKind Demangler::translateIntrinsicFunctionCode(char CH, FunctionIdentifierCodeGroup Group) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    using IFK = IntrinsicFunctionKind;
    if (!(CH >= '0' && CH <= '9') && !(CH >= 'A' && CH <= 'Z')) {
        Error = true;
        return IFK::None;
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
    Error = true;
    return {};
}

inline IdentifierNode* Demangler::demangleFunctionIdentifierCode(std::string_view& MangledName,
                                                                 FunctionIdentifierCodeGroup Group) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }
    const char CH = MangledName.front();
    switch (Group) {
    case FunctionIdentifierCodeGroup::Basic:
        MangledName.remove_prefix(1);
        switch (CH) {
        case '0':
        case '1':
            return demangleStructorIdentifier(MangledName, CH == '1');
        case 'B':
            return demangleConversionOperatorIdentifier(MangledName);
        default:
            return Arena.make<IntrinsicFunctionIdentifierNode>(translateIntrinsicFunctionCode(CH, Group));
        }
    case FunctionIdentifierCodeGroup::Under:
        MangledName.remove_prefix(1);
        return Arena.make<IntrinsicFunctionIdentifierNode>(translateIntrinsicFunctionCode(CH, Group));
    case FunctionIdentifierCodeGroup::DoubleUnder:
        MangledName.remove_prefix(1);
        switch (CH) {
        case 'K':
            return demangleLiteralOperatorIdentifier(MangledName);
        default:
            return Arena.make<IntrinsicFunctionIdentifierNode>(translateIntrinsicFunctionCode(CH, Group));
        }
    }

    Error = true;
    return {};
}

inline SymbolNode* Demangler::demangleEncodedSymbol(std::string_view& MangledName, QualifiedNameNode* Name) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }

    // ARM64EC inserts its hybrid marker after the complete name.
    consumeFront(MangledName, "$$h");
    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }

    // Read a variable.
    switch (MangledName.front()) {
    case '0':
    case '1':
    case '2':
    case '3':
    case '4': {
        StorageClass SC = demangleVariableStorageClass(MangledName);
        return demangleVariableEncoding(MangledName, SC);
    }
    }
    FunctionSymbolNode* FSN = demangleFunctionEncoding(MangledName);

    IdentifierNode* UQN = Name->getUnqualifiedIdentifier();
    if (UQN->kind() == NodeKind::ConversionOperatorIdentifier) {
        ConversionOperatorIdentifierNode* COIN = static_cast<ConversionOperatorIdentifierNode*>(UQN);
        if (FSN)
            COIN->TargetType = FSN->Signature->ReturnType;
    }
    return FSN;
}

inline SymbolNode* Demangler::demangleDeclarator(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    // What follows is a main symbol name. This may include namespaces or class
    // back references.
    QualifiedNameNode* QN = demangleFullyQualifiedSymbolName(MangledName);
    if (Error)
        return nullptr;

    SymbolNode* Symbol = demangleEncodedSymbol(MangledName, QN);
    if (Error)
        return nullptr;
    Symbol->Name = QN;

    IdentifierNode* UQN = QN->getUnqualifiedIdentifier();
    if (UQN->kind() == NodeKind::ConversionOperatorIdentifier) {
        ConversionOperatorIdentifierNode* COIN = static_cast<ConversionOperatorIdentifierNode*>(UQN);
        if (!COIN->TargetType) {
            Error = true;
            return nullptr;
        }
    }
    return Symbol;
}

inline SymbolNode* Demangler::demangleMD5Name(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, "??@"))) {
        Error = true;
        return {};
    }
    // This is an MD5 mangled name.  We can't demangle it, just return the
    // mangled name.
    // An MD5 mangled name is ??@ followed by 32 characters and a terminating @.
    size_t MD5Last = MangledName.find('@', std::string_view("??@").size());
    if (MD5Last == std::string_view::npos) {
        Error = true;
        return nullptr;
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
        Error = true;
        return {};
    }
    const size_t Count = StartSize - MangledName.size();
    std::string_view MD5(Start, Count);
    SymbolNode* S = Arena.make<SymbolNode>(NodeKind::Md5Symbol);
    S->Name = synthesizeQualifiedName(Arena, MD5);

    return S;
}

inline SymbolNode* Demangler::demangleTypeinfoName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, '.'))) {
        Error = true;
        return {};
    }
    consumeFront(MangledName, '.');

    TypeNode* T = demangleType(MangledName, QualifierMangleMode::Result);
    if (Error || !MangledName.empty()) {
        Error = true;
        return nullptr;
    }
    return synthesizeType(Arena, T, "`RTTI Type Descriptor Name'");
}

// Parser entry point.
inline SymbolNode* Demangler::parse(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    // Typeinfo names are strings stored in RTTI data. They're not symbol names.
    // It's still useful to demangle them. They're the only demangled entity
    // that doesn't start with a "?" but a ".".
    if (startsWith(MangledName, '.'))
        return demangleTypeinfoName(MangledName);

    if (startsWith(MangledName, "??@"))
        return demangleMD5Name(MangledName);

    // MSVC-style mangled symbols must start with '?'.
    if (!startsWith(MangledName, '?')) {
        Error = true;
        return nullptr;
    }

    consumeFront(MangledName, '?');

    // ?$ is a template instantiation, but all other names that start with ? are
    // operators / special names.
    if (SymbolNode* SI = demangleSpecialIntrinsic(MangledName))
        return SI;

    return demangleDeclarator(MangledName);
}

// <type-encoding> ::= <storage-class> <variable-type>
// <storage-class> ::= 0  # private static member
//                 ::= 1  # protected static member
//                 ::= 2  # public static member
//                 ::= 3  # global
//                 ::= 4  # static local

inline VariableSymbolNode* Demangler::demangleVariableEncoding(std::string_view& MangledName, StorageClass SC) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    VariableSymbolNode* VSN = Arena.make<VariableSymbolNode>();

    VSN->Type = demangleType(MangledName, QualifierMangleMode::Drop);
    VSN->SC = SC;

    if (Error)
        return nullptr;

    // <variable-type> ::= <type> <cvr-qualifiers>
    //                 ::= <type> <pointee-cvr-qualifiers> # pointers, references
    switch (VSN->Type->kind()) {
    case NodeKind::PointerType: {
        PointerTypeNode* PTN = static_cast<PointerTypeNode*>(VSN->Type);

        Qualifiers ExtraChildQuals = Q_None;
        PTN->Quals = Qualifiers(VSN->Type->Quals | demanglePointerExtQualifiers(MangledName));

        bool IsMember = false;
        std::tie(ExtraChildQuals, IsMember) = demangleQualifiers(MangledName);

        if (PTN->ClassParent) {
            QualifiedNameNode* BackRefName = demangleFullyQualifiedTypeName(MangledName);
            (void)BackRefName;
        }
        PTN->Pointee->Quals = Qualifiers(PTN->Pointee->Quals | ExtraChildQuals);

        break;
    }
    default:
        VSN->Type->Quals = demangleQualifiers(MangledName).first;
        break;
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
inline std::pair<uint64_t, bool> Demangler::demangleNumber(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    bool IsNegative = consumeFront(MangledName, '?');

    if (startsWithDigit(MangledName)) {
        uint64_t Ret = MangledName[0] - '0' + 1;
        MangledName.remove_prefix(1);
        return {Ret, IsNegative};
    }

    uint64_t Ret = 0;
    for (size_t i = 0; i < MangledName.size(); ++i) {
        char C = MangledName[i];
        if (C == '@') {
            MangledName.remove_prefix(i + 1);
            return {Ret, IsNegative};
        }
        if ('A' <= C && C <= 'P') {
            if (Ret > (std::numeric_limits<uint64_t>::max() >> 4)) {
                Error = true;
                return {};
            }
            Ret = (Ret << 4) + static_cast<uint64_t>(C - 'A');
            continue;
        }
        break;
    }

    Error = true;
    return {0ULL, false};
}

inline uint64_t Demangler::demangleUnsigned(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    bool IsNegative = false;
    uint64_t Number = 0;
    std::tie(Number, IsNegative) = demangleNumber(MangledName);
    if (IsNegative)
        Error = true;
    return Number;
}

inline int64_t Demangler::demangleSigned(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    bool IsNegative = false;
    uint64_t Number = 0;
    std::tie(Number, IsNegative) = demangleNumber(MangledName);
    constexpr auto SignedMax = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
    if (Error || Number > SignedMax + static_cast<uint64_t>(IsNegative)) {
        Error = true;
        return 0;
    }
    if (IsNegative && Number == SignedMax + 1)
        return std::numeric_limits<int64_t>::min();
    auto const I = static_cast<int64_t>(Number);
    return IsNegative ? -I : I;
}

// First 10 strings can be referenced by special BackReferences ?0, ?1, ..., ?9.
// Memorize it.
inline void Demangler::memorizeString(std::string_view S) {
    ParseScope Scope(*this);
    if (!Scope)
        return;
    if (Backrefs.NamesCount >= BackrefContext::Max)
        return;
    for (size_t i = 0; i < Backrefs.NamesCount; ++i)
        if (S == Backrefs.Names[i]->Name)
            return;
    NamedIdentifierNode* N = Arena.make<NamedIdentifierNode>();
    N->Name = S;
    Backrefs.Names[Backrefs.NamesCount++] = N;
}

inline NamedIdentifierNode* Demangler::demangleBackRefName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWithDigit(MangledName))) {
        Error = true;
        return {};
    }

    size_t I = MangledName[0] - '0';
    if (I >= Backrefs.NamesCount) {
        Error = true;
        return nullptr;
    }

    MangledName.remove_prefix(1);
    return Backrefs.Names[I];
}

inline void Demangler::memorizeIdentifier(IdentifierNode* Identifier) {
    ParseScope Scope(*this);
    if (!Scope)
        return;
    // Render this class template name into a string buffer so that we can
    // memorize it for the purpose of back-referencing.
    OutputBuffer OB;
    Identifier->output(OB, OF_Default);
    std::string_view Owned = copyString(OB);
    memorizeString(Owned);
    if (OB.failed())
        Error = true;
}

inline IdentifierNode* Demangler::demangleTemplateInstantiationName(std::string_view& MangledName,
                                                                    NameBackrefBehavior NBB) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, "?$"))) {
        Error = true;
        return {};
    }
    consumeFront(MangledName, "?$");

    BackrefContext OuterContext;
    std::swap(OuterContext, Backrefs);

    IdentifierNode* Identifier = demangleUnqualifiedSymbolName(MangledName, NBB_Simple);
    if (!Error)
        Identifier->TemplateParams = demangleTemplateParameterList(MangledName);

    std::swap(OuterContext, Backrefs);
    if (Error)
        return nullptr;

    if (NBB & NBB_Template) {
        // NBB_Template is only set for types and non-leaf names ("a::" in "a::b").
        // Structors and conversion operators only makes sense in a leaf name, so
        // reject them in NBB_Template contexts.
        if (Identifier->kind() == NodeKind::ConversionOperatorIdentifier ||
            Identifier->kind() == NodeKind::StructorIdentifier) {
            Error = true;
            return nullptr;
        }

        memorizeIdentifier(Identifier);
    }

    return Identifier;
}

inline NamedIdentifierNode* Demangler::demangleSimpleName(std::string_view& MangledName, bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    std::string_view S = demangleSimpleString(MangledName, Memorize);
    if (Error)
        return nullptr;

    NamedIdentifierNode* Name = Arena.make<NamedIdentifierNode>();
    Name->Name = S;
    return Name;
}

inline bool isRebasedHexDigit(char C) {
    return (C >= 'A' && C <= 'P');
}

inline uint8_t rebasedHexDigitToNumber(char C) {
    return (C <= 'J') ? (C - 'A') : (10 + C - 'K');
}

inline uint8_t Demangler::demangleCharLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(!MangledName.empty())) {
        Error = true;
        return {};
    }
    if (!startsWith(MangledName, '?')) {
        const uint8_t F = MangledName.front();
        MangledName.remove_prefix(1);
        return F;
    }

    MangledName.remove_prefix(1);
    if (MangledName.empty())
        goto CharLiteralError;

    if (consumeFront(MangledName, '$')) {
        // Two hex digits
        if (MangledName.size() < 2)
            goto CharLiteralError;
        std::string_view Nibbles = MangledName.substr(0, 2);
        if (!isRebasedHexDigit(Nibbles[0]) || !isRebasedHexDigit(Nibbles[1]))
            goto CharLiteralError;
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

CharLiteralError:
    Error = true;
    return '\0';
}

inline wchar_t Demangler::demangleWcharLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    uint8_t C1, C2;

    C1 = demangleCharLiteral(MangledName);
    if (Error || MangledName.empty())
        goto WCharLiteralError;
    C2 = demangleCharLiteral(MangledName);
    if (Error)
        goto WCharLiteralError;

    return ((wchar_t)C1 << 8) | (wchar_t)C2;

WCharLiteralError:
    Error = true;
    return L'\0';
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

inline FunctionSymbolNode* Demangler::demangleVcallThunkNode(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    FunctionSymbolNode* FSN = Arena.make<FunctionSymbolNode>();
    VcallThunkIdentifierNode* VTIN = Arena.make<VcallThunkIdentifierNode>();
    FSN->Signature = Arena.make<ThunkSignatureNode>();
    FSN->Signature->FunctionClass = FC_NoParameterList;

    FSN->Name = demangleNameScopeChain(MangledName, VTIN);
    if (!Error)
        Error = !consumeFront(MangledName, "$B");
    if (!Error)
        VTIN->OffsetInVTable = demangleUnsigned(MangledName);
    if (!Error)
        Error = !consumeFront(MangledName, 'A');
    if (!Error)
        FSN->Signature->CallConvention = demangleCallingConvention(MangledName);
    return (Error) ? nullptr : FSN;
}

inline EncodedStringLiteralNode* Demangler::demangleStringLiteral(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    // This function uses goto, so declare all variables up front.
    OutputBuffer OB;
    std::string_view CRC;
    uint64_t StringByteSize;
    bool IsWcharT = false;
    bool IsNegative = false;
    size_t CrcEndPos = 0;
    char F;

    EncodedStringLiteralNode* Result = Arena.make<EncodedStringLiteralNode>();

    // Prefix indicating the beginning of a string literal
    if (!consumeFront(MangledName, "@_"))
        goto StringLiteralError;
    if (MangledName.empty())
        goto StringLiteralError;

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
        goto StringLiteralError;
    }

    // Encoded Length
    std::tie(StringByteSize, IsNegative) = demangleNumber(MangledName);
    if (Error || IsNegative || StringByteSize < (IsWcharT ? 2 : 1))
        goto StringLiteralError;

    // CRC 32 (always 8 characters plus a terminator)
    CrcEndPos = MangledName.find('@');
    if (CrcEndPos == std::string_view::npos)
        goto StringLiteralError;
    CRC = MangledName.substr(0, CrcEndPos);
    MangledName.remove_prefix(CrcEndPos + 1);
    if (MangledName.empty())
        goto StringLiteralError;

    if (IsWcharT) {
        Result->Char = CharKind::Wchar;
        if (StringByteSize > 64)
            Result->IsTruncated = true;

        while (!consumeFront(MangledName, '@')) {
            // For a wide string StringByteSize has to have an even length.
            if (StringByteSize % 2 != 0)
                goto StringLiteralError;
            if (StringByteSize == 0)
                goto StringLiteralError;
            if (MangledName.size() < 2)
                goto StringLiteralError;
            wchar_t W = demangleWcharLiteral(MangledName);
            if (StringByteSize != 2 || Result->IsTruncated)
                outputEscapedChar(OB, W);
            StringByteSize -= 2;
            if (Error)
                goto StringLiteralError;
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
                goto StringLiteralError;
            StringBytes[BytesDecoded++] = demangleCharLiteral(MangledName);
        }

        if (StringByteSize > BytesDecoded)
            Result->IsTruncated = true;

        unsigned CharBytes = guessCharByteSize(StringBytes, BytesDecoded, StringByteSize);
        if (!(StringByteSize % CharBytes == 0)) {
            Error = true;
            return {};
        }
        switch (CharBytes) {
        case 1:
            Result->Char = CharKind::Char;
            break;
        case 2:
            Result->Char = CharKind::Char16;
            break;
        case 4:
            Result->Char = CharKind::Char32;
            break;
        default:
            Error = true;
            return {};
        }
        const unsigned NumChars = BytesDecoded / CharBytes;
        for (unsigned CharIndex = 0; CharIndex < NumChars; ++CharIndex) {
            unsigned NextChar = decodeMultiByteChar(StringBytes, CharIndex, CharBytes);
            if (CharIndex + 1 < NumChars || Result->IsTruncated)
                outputEscapedChar(OB, NextChar);
        }
    }

    Result->DecodedString = copyString(OB);
    if (OB.failed())
        Error = true;
    return Result;

StringLiteralError:
    Error = true;
    if (OB.failed())
        Error = true;
    return nullptr;
}

// Returns MangledName's prefix before the first '@', or an error if
// MangledName contains no '@' or the prefix has length 0.
inline std::string_view Demangler::demangleSimpleString(std::string_view& MangledName, bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    std::string_view S;
    for (size_t i = 0; i < MangledName.size(); ++i) {
        if (MangledName[i] != '@')
            continue;
        if (i == 0)
            break;
        S = MangledName.substr(0, i);
        MangledName.remove_prefix(i + 1);

        if (Memorize)
            memorizeString(S);
        return S;
    }

    Error = true;
    return {};
}

inline NamedIdentifierNode* Demangler::demangleAnonymousNamespaceName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, "?A"))) {
        Error = true;
        return {};
    }
    consumeFront(MangledName, "?A");

    NamedIdentifierNode* Node = Arena.make<NamedIdentifierNode>();
    Node->Name = "`anonymous namespace'";
    size_t EndPos = MangledName.find('@');
    if (EndPos == std::string_view::npos) {
        Error = true;
        return nullptr;
    }
    std::string_view NamespaceKey = MangledName.substr(0, EndPos);
    memorizeString(NamespaceKey);
    MangledName = MangledName.substr(EndPos + 1);
    return Node;
}

inline NamedIdentifierNode* Demangler::demangleLocallyScopedNamePiece(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWithLocalScopePattern(MangledName))) {
        Error = true;
        return {};
    }

    NamedIdentifierNode* Identifier = Arena.make<NamedIdentifierNode>();
    consumeFront(MangledName, '?');
    uint64_t Number = 0;
    bool IsNegative = false;
    std::tie(Number, IsNegative) = demangleNumber(MangledName);
    if (!(!IsNegative)) {
        Error = true;
        return {};
    }

    // One ? to terminate the number
    consumeFront(MangledName, '?');

    if (!(!Error)) {
        Error = true;
        return {};
    }
    Node* ParentScope = parse(MangledName);
    if (Error || !ParentScope)
        return nullptr;

    // Render the parent symbol's name into a buffer.
    OutputBuffer OB;
    OB << '`';
    ParentScope->output(OB, OF_Default);
    OB << '\'';
    OB << "::`" << Number << "'";

    Identifier->Name = copyString(OB);
    if (OB.failed())
        Error = true;
    return Identifier;
}

// Parses a type name in the form of A@B@C@@ which represents C::B::A.
inline QualifiedNameNode* Demangler::demangleFullyQualifiedTypeName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    IdentifierNode* Identifier = demangleUnqualifiedTypeName(MangledName, /*Memorize=*/true);
    if (Error)
        return nullptr;
    if (!(Identifier)) {
        Error = true;
        return {};
    }

    QualifiedNameNode* QN = demangleNameScopeChain(MangledName, Identifier);
    if (Error)
        return nullptr;
    if (!(QN)) {
        Error = true;
        return {};
    }
    return QN;
}

// Parses a symbol name in the form of A@B@C@@ which represents C::B::A.
// Symbol names have slightly different rules regarding what can appear
// so we separate out the implementations for flexibility.
inline QualifiedNameNode* Demangler::demangleFullyQualifiedSymbolName(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    // This is the final component of a symbol name (i.e. the leftmost component
    // of a mangled name.  Since the only possible template instantiation that
    // can appear in this context is a function template, and since those are
    // not saved for the purposes of name backreferences, only backref simple
    // names.
    IdentifierNode* Identifier = demangleUnqualifiedSymbolName(MangledName, NBB_Simple);
    if (Error)
        return nullptr;

    QualifiedNameNode* QN = demangleNameScopeChain(MangledName, Identifier);
    if (Error)
        return nullptr;

    if (Identifier->kind() == NodeKind::StructorIdentifier) {
        if (QN->Components->Nodes.size() < 2) {
            Error = true;
            return nullptr;
        }
        StructorIdentifierNode* SIN = static_cast<StructorIdentifierNode*>(Identifier);
        Node* ClassNode = QN->Components->Nodes[QN->Components->Nodes.size() - 2];
        SIN->Class = static_cast<IdentifierNode*>(ClassNode);
    }
    if (!(QN)) {
        Error = true;
        return {};
    }
    return QN;
}

inline IdentifierNode* Demangler::demangleUnqualifiedTypeName(std::string_view& MangledName, bool Memorize) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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

inline IdentifierNode* Demangler::demangleUnqualifiedSymbolName(std::string_view& MangledName,
                                                                NameBackrefBehavior NBB) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (startsWithDigit(MangledName))
        return demangleBackRefName(MangledName);
    if (startsWith(MangledName, "?$"))
        return demangleTemplateInstantiationName(MangledName, NBB);
    if (startsWith(MangledName, '?'))
        return demangleFunctionIdentifierCode(MangledName);
    return demangleSimpleName(MangledName, /*Memorize=*/(NBB & NBB_Simple) != 0);
}

inline IdentifierNode* Demangler::demangleNameScopePiece(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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

inline QualifiedNameNode* Demangler::demangleNameScopeChain(std::string_view& MangledName,
                                                            IdentifierNode* UnqualifiedName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    std::vector<Node*> Components{UnqualifiedName};
    while (!consumeFront(MangledName, '@')) {
        if (MangledName.empty()) {
            Error = true;
            return nullptr;
        }
        IdentifierNode* Elem = demangleNameScopePiece(MangledName);
        if (Error)
            return nullptr;
        Components.push_back(Elem);
    }
    std::reverse(Components.begin(), Components.end());

    QualifiedNameNode* QN = Arena.make<QualifiedNameNode>();
    QN->Components = Arena.make<NodeArrayNode>();
    QN->Components->Nodes = std::move(Components);
    return QN;
}

inline FuncClass Demangler::demangleFunctionClass(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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

    Error = true;
    return FC_Public;
}

inline CallingConv Demangler::demangleCallingConvention(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (MangledName.empty()) {
        Error = true;
        return CallingConv::None;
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

    Error = true;
    return CallingConv::None;
}

inline StorageClass Demangler::demangleVariableStorageClass(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (MangledName.empty() || !(MangledName.front() >= '0' && MangledName.front() <= '4')) {
        Error = true;
        return {};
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
    Error = true;
    return {};
}

inline std::pair<Qualifiers, bool> Demangler::demangleQualifiers(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (MangledName.empty()) {
        Error = true;
        return std::make_pair(Q_None, false);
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
        return std::make_pair(Qualifiers(Q_Const | Q_Volatile), true);
    // Non-Member qualifiers
    case 'A':
        return std::make_pair(Q_None, false);
    case 'B':
        return std::make_pair(Q_Const, false);
    case 'C':
        return std::make_pair(Q_Volatile, false);
    case 'D':
        return std::make_pair(Qualifiers(Q_Const | Q_Volatile), false);
    }
    Error = true;
    return std::make_pair(Q_None, false);
}

// <variable-type> ::= <type> <cvr-qualifiers>
//                 ::= <type> <pointee-cvr-qualifiers> # pointers, references
inline TypeNode* Demangler::demangleType(std::string_view& MangledName, QualifierMangleMode QMM) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    Qualifiers Quals = Q_None;
    bool IsMember = false;
    if (QMM == QualifierMangleMode::Mangle) {
        std::tie(Quals, IsMember) = demangleQualifiers(MangledName);
    }
    else if (QMM == QualifierMangleMode::Result) {
        if (consumeFront(MangledName, '?'))
            std::tie(Quals, IsMember) = demangleQualifiers(MangledName);
    }

    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }

    TypeNode* Ty = nullptr;
    if (isTagType(MangledName))
        Ty = demangleClassType(MangledName);
    else if (isPointerType(MangledName)) {
        if (isMemberPointer(MangledName, Error))
            Ty = demangleMemberPointerType(MangledName);
        else if (!Error)
            Ty = demanglePointerType(MangledName);
        else
            return nullptr;
    }
    else if (isArrayType(MangledName))
        Ty = demangleArrayType(MangledName);
    else if (isFunctionType(MangledName)) {
        if (consumeFront(MangledName, "$$A8@@"))
            Ty = demangleFunctionType(MangledName, true);
        else {
            if (!(startsWith(MangledName, "$$A6"))) {
                Error = true;
                return {};
            }
            consumeFront(MangledName, "$$A6");
            Ty = demangleFunctionType(MangledName, false);
        }
    }
    else if (isCustomType(MangledName)) {
        Ty = demangleCustomType(MangledName);
    }
    else {
        Ty = demanglePrimitiveType(MangledName);
    }

    if (!Ty || Error)
        return Ty;
    Ty->Quals = Qualifiers(Ty->Quals | Quals);
    return Ty;
}

inline bool Demangler::demangleThrowSpecification(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (consumeFront(MangledName, "_E"))
        return true;
    if (consumeFront(MangledName, 'Z'))
        return false;

    Error = true;
    return false;
}

inline FunctionSignatureNode* Demangler::demangleFunctionType(std::string_view& MangledName, bool HasThisQuals) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    FunctionSignatureNode* FTy = Arena.make<FunctionSignatureNode>();

    if (HasThisQuals) {
        FTy->Quals = demanglePointerExtQualifiers(MangledName);
        FTy->RefQualifier = demangleFunctionRefQualifier(MangledName);
        FTy->Quals = Qualifiers(FTy->Quals | demangleQualifiers(MangledName).first);
    }

    // Fields that appear on both member and non-member functions.
    FTy->CallConvention = demangleCallingConvention(MangledName);

    // <return-type> ::= <type>
    //               ::= @ # structors (they have no declared return type)
    bool IsStructor = consumeFront(MangledName, '@');
    if (!IsStructor)
        FTy->ReturnType = demangleType(MangledName, QualifierMangleMode::Result);

    FTy->Params = demangleFunctionParameterList(MangledName, FTy->IsVariadic);

    FTy->IsNoexcept = demangleThrowSpecification(MangledName);

    return FTy;
}

inline FunctionSymbolNode* Demangler::demangleFunctionEncoding(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    FuncClass ExtraFlags = FC_None;
    if (consumeFront(MangledName, "$$J0"))
        ExtraFlags = FC_ExternC;

    if (MangledName.empty()) {
        Error = true;
        return nullptr;
    }

    FuncClass FC = demangleFunctionClass(MangledName);
    FC = FuncClass(ExtraFlags | FC);

    FunctionSignatureNode* FSN = nullptr;
    ThunkSignatureNode* TTN = nullptr;
    if (FC & FC_StaticThisAdjust) {
        TTN = Arena.make<ThunkSignatureNode>();
        TTN->ThisAdjust.StaticOffset = demangleSigned(MangledName);
    }
    else if (FC & FC_VirtualThisAdjust) {
        TTN = Arena.make<ThunkSignatureNode>();
        if (FC & FC_VirtualThisAdjustEx) {
            TTN->ThisAdjust.VBPtrOffset = demangleSigned(MangledName);
            TTN->ThisAdjust.VBOffsetOffset = demangleSigned(MangledName);
        }
        TTN->ThisAdjust.VtordispOffset = demangleSigned(MangledName);
        TTN->ThisAdjust.StaticOffset = demangleSigned(MangledName);
    }

    if (FC & FC_NoParameterList) {
        // This is an extern "C" function whose full signature hasn't been mangled.
        // This happens when we need to mangle a local symbol inside of an extern
        // "C" function.
        FSN = Arena.make<FunctionSignatureNode>();
    }
    else {
        bool HasThisQuals = !(FC & (FC_Global | FC_Static));
        FSN = demangleFunctionType(MangledName, HasThisQuals);
    }

    if (Error)
        return nullptr;

    if (TTN) {
        *static_cast<FunctionSignatureNode*>(TTN) = *FSN;
        FSN = TTN;
    }
    FSN->FunctionClass = FC;

    FunctionSymbolNode* Symbol = Arena.make<FunctionSymbolNode>();
    Symbol->Signature = FSN;
    return Symbol;
}

inline CustomTypeNode* Demangler::demangleCustomType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(startsWith(MangledName, '?'))) {
        Error = true;
        return {};
    }
    MangledName.remove_prefix(1);

    CustomTypeNode* CTN = Arena.make<CustomTypeNode>();
    CTN->Identifier = demangleUnqualifiedTypeName(MangledName, /*Memorize=*/true);
    if (!consumeFront(MangledName, '@'))
        Error = true;
    if (Error)
        return nullptr;
    return CTN;
}

// Reads a primitive type.
inline PrimitiveTypeNode* Demangler::demanglePrimitiveType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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
            Error = true;
            return nullptr;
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
    Error = true;
    return nullptr;
}

inline TagTypeNode* Demangler::demangleClassType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    TagTypeNode* TT = nullptr;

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
            Error = true;
            return nullptr;
        }
        TT = Arena.make<TagTypeNode>(TagKind::Enum);
        break;
    default:
        if (!(false)) {
            Error = true;
            return {};
        }
    }

    TT->QualifiedName = demangleFullyQualifiedTypeName(MangledName);
    return TT;
}

// <pointer-type> ::= E? <pointer-cvr-qualifiers> <ext-qualifiers> <type>
//                       # the E is required for 64-bit non-static pointers
inline PointerTypeNode* Demangler::demanglePointerType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    PointerTypeNode* Pointer = Arena.make<PointerTypeNode>();

    std::tie(Pointer->Quals, Pointer->Affinity) = demanglePointerCVQualifiers(MangledName);

    if (consumeFront(MangledName, "6")) {
        Pointer->Pointee = demangleFunctionType(MangledName, false);
        return Pointer;
    }

    Qualifiers ExtQuals = demanglePointerExtQualifiers(MangledName);
    Pointer->Quals = Qualifiers(Pointer->Quals | ExtQuals);

    Pointer->PointerAuthQualifier = createPointerAuthQualifier(MangledName);

    Pointer->Pointee = demangleType(MangledName, QualifierMangleMode::Mangle);
    return Pointer;
}

inline PointerTypeNode* Demangler::demangleMemberPointerType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    PointerTypeNode* Pointer = Arena.make<PointerTypeNode>();

    std::tie(Pointer->Quals, Pointer->Affinity) = demanglePointerCVQualifiers(MangledName);
    if (!(Pointer->Affinity == PointerAffinity::Pointer)) {
        Error = true;
        return {};
    }

    Qualifiers ExtQuals = demanglePointerExtQualifiers(MangledName);
    Pointer->Quals = Qualifiers(Pointer->Quals | ExtQuals);

    // isMemberPointer() only returns true if there is at least one character
    // after the qualifiers.
    if (consumeFront(MangledName, "8")) {
        Pointer->ClassParent = demangleFullyQualifiedTypeName(MangledName);
        Pointer->Pointee = demangleFunctionType(MangledName, true);
    }
    else {
        Qualifiers PointeeQuals = Q_None;
        bool IsMember = false;
        std::tie(PointeeQuals, IsMember) = demangleQualifiers(MangledName);
        if (!(IsMember || Error)) {
            Error = true;
            return {};
        }
        Pointer->ClassParent = demangleFullyQualifiedTypeName(MangledName);

        Pointer->Pointee = demangleType(MangledName, QualifierMangleMode::Drop);
        if (Pointer->Pointee)
            Pointer->Pointee->Quals = PointeeQuals;
    }

    return Pointer;
}

inline Qualifiers Demangler::demanglePointerExtQualifiers(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    Qualifiers Quals = Q_None;
    if (consumeFront(MangledName, 'E'))
        Quals = Qualifiers(Quals | Q_Pointer64);
    if (consumeFront(MangledName, 'I'))
        Quals = Qualifiers(Quals | Q_Restrict);
    if (consumeFront(MangledName, 'F'))
        Quals = Qualifiers(Quals | Q_Unaligned);

    return Quals;
}

inline std::optional<PointerAuthQualifierNode::ArgArray> Demangler::demanglePointerAuthQualifier(
    std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!consumeFront(MangledName, "__ptrauth"))
        return std::nullopt;

    constexpr unsigned NumArgs = PointerAuthQualifierNode::NumArgs;
    PointerAuthQualifierNode::ArgArray Array;

    for (unsigned I = 0; I < NumArgs; ++I) {
        bool IsNegative = false;
        uint64_t Value = 0;
        std::tie(Value, IsNegative) = demangleNumber(MangledName);
        if (Error || IsNegative) {
            Error = true;
            return std::nullopt;
        }

        Array[I] = Value;
    }

    return Array;
}

inline PointerAuthQualifierNode* Demangler::createPointerAuthQualifier(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    constexpr unsigned NumArgs = PointerAuthQualifierNode::NumArgs;
    std::optional<PointerAuthQualifierNode::ArgArray> Vals = demanglePointerAuthQualifier(MangledName);

    if (!Vals)
        return nullptr;

    PointerAuthQualifierNode* PtrAuthQual = Arena.make<PointerAuthQualifierNode>();
    NodeArrayNode* Array = Arena.make<NodeArrayNode>();
    PtrAuthQual->Components = Array;
    Array->Nodes.resize(NumArgs);

    for (unsigned I = 0; I < NumArgs; ++I)
        Array->Nodes[I] = Arena.make<IntegerLiteralNode>((*Vals)[I], false);

    return PtrAuthQual;
}

inline ArrayTypeNode* Demangler::demangleArrayType(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    if (!(MangledName.starts_with('Y'))) {
        Error = true;
        return {};
    }
    MangledName.remove_prefix(1);

    uint64_t Rank = 0;
    bool IsNegative = false;
    std::tie(Rank, IsNegative) = demangleNumber(MangledName);
    if (Error || IsNegative || Rank == 0 || Rank > MangledName.size()) {
        Error = true;
        return nullptr;
    }

    ArrayTypeNode* ATy = Arena.make<ArrayTypeNode>();
    auto* Dimensions = Arena.make<NodeArrayNode>();

    for (uint64_t I = 0; I < Rank; ++I) {
        uint64_t D = 0;
        std::tie(D, IsNegative) = demangleNumber(MangledName);
        if (Error || IsNegative) {
            Error = true;
            return nullptr;
        }
        Dimensions->Nodes.push_back(Arena.make<IntegerLiteralNode>(D, IsNegative));
    }
    ATy->Dimensions = Dimensions;

    if (consumeFront(MangledName, "$$C")) {
        bool IsMember = false;
        std::tie(ATy->Quals, IsMember) = demangleQualifiers(MangledName);
        if (IsMember) {
            Error = true;
            return nullptr;
        }
    }

    ATy->ElementType = demangleType(MangledName, QualifierMangleMode::Drop);
    return ATy;
}

// Reads a function's parameters.
inline NodeArrayNode* Demangler::demangleFunctionParameterList(std::string_view& MangledName, bool& IsVariadic) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
    // Empty parameter list.
    if (consumeFront(MangledName, 'X'))
        return nullptr;

    std::vector<Node*> Params;
    while (!Error && !startsWith(MangledName, '@') && !startsWith(MangledName, 'Z')) {
        if (startsWithDigit(MangledName)) {
            size_t N = MangledName[0] - '0';
            if (N >= Backrefs.FunctionParamCount) {
                Error = true;
                return nullptr;
            }
            MangledName.remove_prefix(1);

            Params.push_back(Backrefs.FunctionParams[N]);
            continue;
        }

        size_t OldSize = MangledName.size();

        TypeNode* TN = demangleType(MangledName, QualifierMangleMode::Drop);
        if (!TN || Error)
            return nullptr;

        Params.push_back(TN);

        size_t CharsConsumed = OldSize - MangledName.size();
        if (!(CharsConsumed != 0)) {
            Error = true;
            return {};
        }

        // Single-letter types are ignored for backreferences because memorizing
        // them doesn't save anything.
        if (Backrefs.FunctionParamCount <= 9 && CharsConsumed > 1)
            Backrefs.FunctionParams[Backrefs.FunctionParamCount++] = TN;
    }

    if (Error)
        return nullptr;

    NodeArrayNode* NA = Arena.make<NodeArrayNode>();
    NA->Nodes = std::move(Params);
    // A non-empty parameter list is terminated by either 'Z' (variadic) parameter
    // list or '@' (non variadic).  Careful not to consume "@Z", as in that case
    // the following Z could be a throw specifier.
    if (consumeFront(MangledName, '@'))
        return NA;

    if (consumeFront(MangledName, 'Z')) {
        IsVariadic = true;
        return NA;
    }

    Error = true;
    return {};
}

inline NodeArrayNode* Demangler::demangleTemplateParameterList(std::string_view& MangledName) {
    ParseScope Scope(*this);
    if (!Scope)
        return {};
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
            (void)demangleType(MangledName, QualifierMangleMode::Drop);
            if (Error)
                return nullptr;
        }

        TemplateParameterReferenceNode* TPRN = nullptr;
        if (consumeFront(MangledName, "$$Y")) {
            // Template alias
            TP = demangleFullyQualifiedTypeName(MangledName);
        }
        else if (consumeFront(MangledName, "$$B")) {
            // Array
            TP = demangleType(MangledName, QualifierMangleMode::Drop);
        }
        else if (consumeFront(MangledName, "$$C")) {
            // Type has qualifiers.
            TP = demangleType(MangledName, QualifierMangleMode::Mangle);
        }
        else if (startsWith(MangledName, "$1", "1", !IsAutoNTTP) || startsWith(MangledName, "$H", "H", !IsAutoNTTP) ||
                 startsWith(MangledName, "$I", "I", !IsAutoNTTP) || startsWith(MangledName, "$J", "J", !IsAutoNTTP)) {
            // Pointer to member
            TP = TPRN = Arena.make<TemplateParameterReferenceNode>();
            TPRN->IsMemberPointer = true;

            if (!IsAutoNTTP)
                MangledName.remove_prefix(1); // Remove leading '$'

            // 1 - single inheritance       <name>
            // H - multiple inheritance     <name> <number>
            // I - virtual inheritance      <name> <number> <number>
            // J - unspecified inheritance  <name> <number> <number> <number>
            char InheritanceSpecifier = MangledName.front();
            MangledName.remove_prefix(1);
            SymbolNode* S = nullptr;
            if (startsWith(MangledName, '?')) {
                S = parse(MangledName);
                if (Error || !S->Name) {
                    Error = true;
                    return nullptr;
                }
                memorizeIdentifier(S->Name->getUnqualifiedIdentifier());
            }

            switch (InheritanceSpecifier) {
            case 'J':
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                [[fallthrough]];
            case 'I':
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                [[fallthrough]];
            case 'H':
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                [[fallthrough]];
            case '1':
                break;
            default:
                Error = true;
                return {};
            }
            TPRN->Affinity = PointerAffinity::Pointer;
            TPRN->Symbol = S;
        }
        else if (startsWith(MangledName, "$E?")) {
            consumeFront(MangledName, "$E");
            // Reference to symbol
            TP = TPRN = Arena.make<TemplateParameterReferenceNode>();
            TPRN->Symbol = parse(MangledName);
            TPRN->Affinity = PointerAffinity::Reference;
        }
        else if (startsWith(MangledName, "$F", "F", !IsAutoNTTP) || startsWith(MangledName, "$G", "G", !IsAutoNTTP)) {
            TP = TPRN = Arena.make<TemplateParameterReferenceNode>();

            // Data member pointer.
            if (!IsAutoNTTP)
                MangledName.remove_prefix(1); // Remove leading '$'
            char InheritanceSpecifier = MangledName.front();
            MangledName.remove_prefix(1);

            switch (InheritanceSpecifier) {
            case 'G':
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                [[fallthrough]];
            case 'F':
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                TPRN->ThunkOffsets[TPRN->ThunkOffsetCount++] = demangleSigned(MangledName);
                break;
            default:
                Error = true;
                return {};
            }
            TPRN->IsMemberPointer = true;
        }
        else if (consumeFront(MangledName, "$0", "0", !IsAutoNTTP)) {
            // Integral non-type template parameter
            bool IsNegative = false;
            uint64_t Value = 0;
            std::tie(Value, IsNegative) = demangleNumber(MangledName);

            TP = Arena.make<IntegerLiteralNode>(Value, IsNegative);
        }
        else {
            TP = demangleType(MangledName, QualifierMangleMode::Drop);
        }
        if (Error)
            return nullptr;

        Params.push_back(TP);
    }

    // The loop above returns nullptr on Error.
    if (!(!Error)) {
        Error = true;
        return {};
    }

    // Template parameter lists cannot be variadic, so it can only be terminated
    // by @ (as opposed to 'Z' in the function parameter case).
    if (!(startsWith(MangledName, '@'))) {
        Error = true;
        return {};
    } // The above loop exits only on '@'.
    consumeFront(MangledName, '@');
    auto* Result = Arena.make<NodeArrayNode>();
    Result->Nodes = std::move(Params);
    return Result;
}

} // namespace cxxdemangle::detail::msvc
