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

#include "node_kind.hpp"
#include <array>
#include <string_view>
#include <vector>

namespace cxxdemangle::detail::msvc {

// Edges borrow nodes from the store. Backreferences can share a payload.
class Node;

struct TypeInfo {
    Qualifiers Quals = Q_None;
};

struct SymbolInfo {
    Node* Name = nullptr;
};

struct IdentifierInfo {
    Node* TemplateParams = nullptr;
};

struct PrimitiveTypeNode {
    TypeInfo Spec;

    explicit constexpr PrimitiveTypeNode(PrimitiveKind Value) noexcept
        : PrimKind{Value} {
    }

    PrimitiveKind PrimKind;
};

struct FunctionSignatureNode {
    TypeInfo Spec;
    // Valid if this FunctionTypeNode is the Pointee of a PointerType or
    // MemberPointerType.
    PointerAffinity Affinity = PointerAffinity::None;

    // The function's calling convention.
    CallingConv CallConvention = CallingConv::None;

    // Function flags (global, public, etc)
    FuncClass FunctionClass = FC_Global;

    FunctionRefQualifier RefQualifier = FunctionRefQualifier::None;

    // The return type of the function.
    Node* ReturnType = nullptr;

    // True if this is a C-style ... varargs function.
    bool IsVariadic = false;

    // Function parameters
    Node* Params = nullptr;

    // True if the function type is noexcept.
    bool IsNoexcept = false;
};

struct VcallThunkIdentifierNode {
    IdentifierInfo Info;
    uint64_t OffsetInVTable = 0;
};

struct DynamicStructorIdentifierNode {
    IdentifierInfo Info;
    Node* Variable = nullptr;
    Node* Name = nullptr;
    bool IsDestructor = false;
};

struct NamedIdentifierNode {
    IdentifierInfo Info;
    std::string_view Name;
};

struct IntrinsicFunctionIdentifierNode {
    IdentifierInfo Info;

    explicit constexpr IntrinsicFunctionIdentifierNode(IntrinsicFunctionKind Value) noexcept
        : Operator{Value} {
    }

    IntrinsicFunctionKind Operator;
};

struct LiteralOperatorIdentifierNode {
    IdentifierInfo Info;
    std::string_view Name;
};

struct LocalStaticGuardIdentifierNode {
    IdentifierInfo Info;
    bool IsThread = false;
    uint32_t ScopeIndex = 0;
};

struct ConversionOperatorIdentifierNode {
    IdentifierInfo Info;
    // The type that this operator converts to.
    Node* TargetType = nullptr;
};

struct StructorIdentifierNode {
    IdentifierInfo Info;
    // The name of the class that this is a structor of.
    Node* Class = nullptr;
    bool IsDestructor = false;
};

struct ThunkSignatureNode {
    FunctionSignatureNode Signature;

    struct ThisAdjustor {
        uint32_t StaticOffset = 0;
        int32_t VBPtrOffset = 0;
        int32_t VBOffsetOffset = 0;
        int32_t VtordispOffset = 0;
    };

    ThisAdjustor ThisAdjust;
};

struct PointerTypeNode {
    TypeInfo Spec;
    // Is this a pointer, reference, or rvalue-reference?
    PointerAffinity Affinity = PointerAffinity::None;

    // If this is a member pointer, this is the class that the member is in.
    Node* ClassParent = nullptr;

    Node* PointerAuthQualifier = nullptr;

    // Represents a type X in "a pointer to X", "a reference to X", or
    // "rvalue-reference to X"
    Node* Pointee = nullptr;
};

struct TagTypeNode {
    TypeInfo Spec;

    explicit constexpr TagTypeNode(TagKind Value) noexcept
        : Tag{Value} {
    }

    Node* QualifiedName = nullptr;
    TagKind Tag;
};

struct ArrayTypeNode {
    TypeInfo Spec;
    // A list of array dimensions.  e.g. [3,4,5] in `int Foo[3][4][5]`
    Node* Dimensions = nullptr;

    // The type of array element.
    Node* ElementType = nullptr;
};

struct CustomTypeNode {
    TypeInfo Spec;
    Node* Identifier = nullptr;
};

struct NodeArrayNode {
    std::vector<Node*> Nodes;
};

struct QualifiedNameNode {
    Node* Components = nullptr;
};

struct TemplateParameterReferenceNode {
    Node* Symbol = nullptr;

    int ThunkOffsetCount = 0;
    std::array<int64_t, 3> ThunkOffsets{};
    PointerAffinity Affinity = PointerAffinity::None;
    bool IsMemberPointer = false;
};

struct IntegerLiteralNode {
    uint64_t Value = 0;
    bool IsNegative = false;
};

struct RttiBaseClassDescriptorNode {
    IdentifierInfo Info;
    uint32_t NVOffset = 0;
    int32_t VBPtrOffset = 0;
    uint32_t VBTableOffset = 0;
    uint32_t Flags = 0;
};

struct SpecialTableSymbolNode {
    SymbolInfo Info;
    Node* TargetNames = nullptr;
    Qualifiers Quals = Qualifiers::Q_None;
};

struct LocalStaticGuardVariableNode {
    SymbolInfo Info;
    bool IsVisible = false;
};

struct EncodedStringLiteralNode {
    SymbolInfo Info;
    std::string_view DecodedString;
    bool IsTruncated = false;
    CharKind Char = CharKind::Char;
};

struct VariableSymbolNode {
    SymbolInfo Info;
    StorageClass SC = StorageClass::None;
    Node* Type = nullptr;
    bool DecorativeName = false;
};

struct FunctionSymbolNode {
    SymbolInfo Info;
    Node* Signature = nullptr;
};

struct PointerAuthQualifierNode {
    // __ptrauth takes three arguments:
    //  - key
    //  - isAddressDiscriminated
    //  - extra discriminator
    static constexpr unsigned NumArgs = 3;
    typedef std::array<uint64_t, NumArgs> ArgArray;

    // List of arguments.
    Node* Components = nullptr;
};

struct Md5SymbolNode {
    SymbolInfo Info;
};

} // namespace cxxdemangle::detail::msvc
