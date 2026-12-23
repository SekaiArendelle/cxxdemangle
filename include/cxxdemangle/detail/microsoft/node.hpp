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

#include "node_payloads.hpp"
#include <cstdlib>
#include <memory>
#include <utility>

namespace cxxdemangle::detail::msvc {

union NodeStorage {
    PrimitiveTypeNode PrimitiveType;
    FunctionSignatureNode FunctionSignature;
    VcallThunkIdentifierNode VcallThunkIdentifier;
    DynamicStructorIdentifierNode DynamicStructorIdentifier;
    NamedIdentifierNode NamedIdentifier;
    IntrinsicFunctionIdentifierNode IntrinsicFunctionIdentifier;
    LiteralOperatorIdentifierNode LiteralOperatorIdentifier;
    LocalStaticGuardIdentifierNode LocalStaticGuardIdentifier;
    ConversionOperatorIdentifierNode ConversionOperatorIdentifier;
    StructorIdentifierNode StructorIdentifier;
    ThunkSignatureNode ThunkSignature;
    PointerTypeNode PointerType;
    TagTypeNode TagType;
    ArrayTypeNode ArrayType;
    CustomTypeNode Custom;
    NodeArrayNode NodeArray;
    QualifiedNameNode QualifiedName;
    TemplateParameterReferenceNode TemplateParameterReference;
    IntegerLiteralNode IntegerLiteral;
    RttiBaseClassDescriptorNode RttiBaseClassDescriptor;
    SpecialTableSymbolNode SpecialTableSymbol;
    LocalStaticGuardVariableNode LocalStaticGuardVariable;
    EncodedStringLiteralNode EncodedStringLiteral;
    VariableSymbolNode VariableSymbol;
    FunctionSymbolNode FunctionSymbol;
    PointerAuthQualifierNode PointerAuthQualifier;
    Md5SymbolNode Md5Symbol;

    constexpr NodeStorage() noexcept {
    }

    constexpr ~NodeStorage() noexcept {
    }
};

template<typename T>
struct NodeTraits;

template<>
struct NodeTraits<PrimitiveTypeNode> {
    static constexpr auto kind = NodeKind::PrimitiveType;
    static constexpr auto member = &NodeStorage::PrimitiveType;
};

template<>
struct NodeTraits<FunctionSignatureNode> {
    static constexpr auto kind = NodeKind::FunctionSignature;
    static constexpr auto member = &NodeStorage::FunctionSignature;
};

template<>
struct NodeTraits<VcallThunkIdentifierNode> {
    static constexpr auto kind = NodeKind::VcallThunkIdentifier;
    static constexpr auto member = &NodeStorage::VcallThunkIdentifier;
};

template<>
struct NodeTraits<DynamicStructorIdentifierNode> {
    static constexpr auto kind = NodeKind::DynamicStructorIdentifier;
    static constexpr auto member = &NodeStorage::DynamicStructorIdentifier;
};

template<>
struct NodeTraits<NamedIdentifierNode> {
    static constexpr auto kind = NodeKind::NamedIdentifier;
    static constexpr auto member = &NodeStorage::NamedIdentifier;
};

template<>
struct NodeTraits<IntrinsicFunctionIdentifierNode> {
    static constexpr auto kind = NodeKind::IntrinsicFunctionIdentifier;
    static constexpr auto member = &NodeStorage::IntrinsicFunctionIdentifier;
};

template<>
struct NodeTraits<LiteralOperatorIdentifierNode> {
    static constexpr auto kind = NodeKind::LiteralOperatorIdentifier;
    static constexpr auto member = &NodeStorage::LiteralOperatorIdentifier;
};

template<>
struct NodeTraits<LocalStaticGuardIdentifierNode> {
    static constexpr auto kind = NodeKind::LocalStaticGuardIdentifier;
    static constexpr auto member = &NodeStorage::LocalStaticGuardIdentifier;
};

template<>
struct NodeTraits<ConversionOperatorIdentifierNode> {
    static constexpr auto kind = NodeKind::ConversionOperatorIdentifier;
    static constexpr auto member = &NodeStorage::ConversionOperatorIdentifier;
};

template<>
struct NodeTraits<StructorIdentifierNode> {
    static constexpr auto kind = NodeKind::StructorIdentifier;
    static constexpr auto member = &NodeStorage::StructorIdentifier;
};

template<>
struct NodeTraits<ThunkSignatureNode> {
    static constexpr auto kind = NodeKind::ThunkSignature;
    static constexpr auto member = &NodeStorage::ThunkSignature;
};

template<>
struct NodeTraits<PointerTypeNode> {
    static constexpr auto kind = NodeKind::PointerType;
    static constexpr auto member = &NodeStorage::PointerType;
};

template<>
struct NodeTraits<TagTypeNode> {
    static constexpr auto kind = NodeKind::TagType;
    static constexpr auto member = &NodeStorage::TagType;
};

template<>
struct NodeTraits<ArrayTypeNode> {
    static constexpr auto kind = NodeKind::ArrayType;
    static constexpr auto member = &NodeStorage::ArrayType;
};

template<>
struct NodeTraits<CustomTypeNode> {
    static constexpr auto kind = NodeKind::Custom;
    static constexpr auto member = &NodeStorage::Custom;
};

template<>
struct NodeTraits<NodeArrayNode> {
    static constexpr auto kind = NodeKind::NodeArray;
    static constexpr auto member = &NodeStorage::NodeArray;
};

template<>
struct NodeTraits<QualifiedNameNode> {
    static constexpr auto kind = NodeKind::QualifiedName;
    static constexpr auto member = &NodeStorage::QualifiedName;
};

template<>
struct NodeTraits<TemplateParameterReferenceNode> {
    static constexpr auto kind = NodeKind::TemplateParameterReference;
    static constexpr auto member = &NodeStorage::TemplateParameterReference;
};

template<>
struct NodeTraits<IntegerLiteralNode> {
    static constexpr auto kind = NodeKind::IntegerLiteral;
    static constexpr auto member = &NodeStorage::IntegerLiteral;
};

template<>
struct NodeTraits<RttiBaseClassDescriptorNode> {
    static constexpr auto kind = NodeKind::RttiBaseClassDescriptor;
    static constexpr auto member = &NodeStorage::RttiBaseClassDescriptor;
};

template<>
struct NodeTraits<SpecialTableSymbolNode> {
    static constexpr auto kind = NodeKind::SpecialTableSymbol;
    static constexpr auto member = &NodeStorage::SpecialTableSymbol;
};

template<>
struct NodeTraits<LocalStaticGuardVariableNode> {
    static constexpr auto kind = NodeKind::LocalStaticGuardVariable;
    static constexpr auto member = &NodeStorage::LocalStaticGuardVariable;
};

template<>
struct NodeTraits<EncodedStringLiteralNode> {
    static constexpr auto kind = NodeKind::EncodedStringLiteral;
    static constexpr auto member = &NodeStorage::EncodedStringLiteral;
};

template<>
struct NodeTraits<VariableSymbolNode> {
    static constexpr auto kind = NodeKind::VariableSymbol;
    static constexpr auto member = &NodeStorage::VariableSymbol;
};

template<>
struct NodeTraits<FunctionSymbolNode> {
    static constexpr auto kind = NodeKind::FunctionSymbol;
    static constexpr auto member = &NodeStorage::FunctionSymbol;
};

template<>
struct NodeTraits<PointerAuthQualifierNode> {
    static constexpr auto kind = NodeKind::PointerAuthQualifier;
    static constexpr auto member = &NodeStorage::PointerAuthQualifier;
};

template<>
struct NodeTraits<Md5SymbolNode> {
    static constexpr auto kind = NodeKind::Md5Symbol;
    static constexpr auto member = &NodeStorage::Md5Symbol;
};

// The tag never changes. Construction and destruction select the same member.
class Node {
    NodeStorage Storage;
    NodeKind const Kind;

public:
    template<typename T, typename... Args>
    explicit constexpr Node(std::in_place_type_t<T>, Args&&... args) noexcept
        : Kind{NodeTraits<T>::kind} {
        std::construct_at(std::addressof(Storage.*NodeTraits<T>::member), std::forward<Args>(args)...);
    }

    Node(Node const&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node const&) = delete;
    Node& operator=(Node&&) = delete;

    constexpr ~Node() noexcept {
        switch (Kind) {
        case NodeKind::PrimitiveType:
            std::destroy_at(&Storage.PrimitiveType);
            break;
        case NodeKind::FunctionSignature:
            std::destroy_at(&Storage.FunctionSignature);
            break;
        case NodeKind::VcallThunkIdentifier:
            std::destroy_at(&Storage.VcallThunkIdentifier);
            break;
        case NodeKind::DynamicStructorIdentifier:
            std::destroy_at(&Storage.DynamicStructorIdentifier);
            break;
        case NodeKind::NamedIdentifier:
            std::destroy_at(&Storage.NamedIdentifier);
            break;
        case NodeKind::IntrinsicFunctionIdentifier:
            std::destroy_at(&Storage.IntrinsicFunctionIdentifier);
            break;
        case NodeKind::LiteralOperatorIdentifier:
            std::destroy_at(&Storage.LiteralOperatorIdentifier);
            break;
        case NodeKind::LocalStaticGuardIdentifier:
            std::destroy_at(&Storage.LocalStaticGuardIdentifier);
            break;
        case NodeKind::ConversionOperatorIdentifier:
            std::destroy_at(&Storage.ConversionOperatorIdentifier);
            break;
        case NodeKind::StructorIdentifier:
            std::destroy_at(&Storage.StructorIdentifier);
            break;
        case NodeKind::ThunkSignature:
            std::destroy_at(&Storage.ThunkSignature);
            break;
        case NodeKind::PointerType:
            std::destroy_at(&Storage.PointerType);
            break;
        case NodeKind::TagType:
            std::destroy_at(&Storage.TagType);
            break;
        case NodeKind::ArrayType:
            std::destroy_at(&Storage.ArrayType);
            break;
        case NodeKind::Custom:
            std::destroy_at(&Storage.Custom);
            break;
        case NodeKind::NodeArray:
            std::destroy_at(&Storage.NodeArray);
            break;
        case NodeKind::QualifiedName:
            std::destroy_at(&Storage.QualifiedName);
            break;
        case NodeKind::TemplateParameterReference:
            std::destroy_at(&Storage.TemplateParameterReference);
            break;
        case NodeKind::IntegerLiteral:
            std::destroy_at(&Storage.IntegerLiteral);
            break;
        case NodeKind::RttiBaseClassDescriptor:
            std::destroy_at(&Storage.RttiBaseClassDescriptor);
            break;
        case NodeKind::SpecialTableSymbol:
            std::destroy_at(&Storage.SpecialTableSymbol);
            break;
        case NodeKind::LocalStaticGuardVariable:
            std::destroy_at(&Storage.LocalStaticGuardVariable);
            break;
        case NodeKind::EncodedStringLiteral:
            std::destroy_at(&Storage.EncodedStringLiteral);
            break;
        case NodeKind::VariableSymbol:
            std::destroy_at(&Storage.VariableSymbol);
            break;
        case NodeKind::FunctionSymbol:
            std::destroy_at(&Storage.FunctionSymbol);
            break;
        case NodeKind::PointerAuthQualifier:
            std::destroy_at(&Storage.PointerAuthQualifier);
            break;
        case NodeKind::Md5Symbol:
            std::destroy_at(&Storage.Md5Symbol);
            break;
        }
    }

    [[nodiscard]] constexpr NodeKind kind() const noexcept {
        return Kind;
    }

    template<typename T>
    [[nodiscard]] constexpr T& as() noexcept {
        if (Kind != NodeTraits<T>::kind)
            std::abort();
        return Storage.*NodeTraits<T>::member;
    }

    template<typename T>
    [[nodiscard]] constexpr T const& as() const noexcept {
        if (Kind != NodeTraits<T>::kind)
            std::abort();
        return Storage.*NodeTraits<T>::member;
    }

    [[nodiscard]] constexpr FunctionSignatureNode& signature() noexcept {
        if (Kind == NodeKind::ThunkSignature)
            return Storage.ThunkSignature.Signature;
        return as<FunctionSignatureNode>();
    }

    [[nodiscard]] constexpr TypeInfo& type() noexcept {
        switch (Kind) {
        case NodeKind::PrimitiveType:
            return Storage.PrimitiveType.Spec;
        case NodeKind::FunctionSignature:
            return Storage.FunctionSignature.Spec;
        case NodeKind::ThunkSignature:
            return Storage.ThunkSignature.Signature.Spec;
        case NodeKind::PointerType:
            return Storage.PointerType.Spec;
        case NodeKind::TagType:
            return Storage.TagType.Spec;
        case NodeKind::ArrayType:
            return Storage.ArrayType.Spec;
        case NodeKind::Custom:
            return Storage.Custom.Spec;

        default:
            std::abort();
        }
    }

    [[nodiscard]] constexpr IdentifierInfo& identifier() noexcept {
        switch (Kind) {
        case NodeKind::VcallThunkIdentifier:
            return Storage.VcallThunkIdentifier.Info;
        case NodeKind::DynamicStructorIdentifier:
            return Storage.DynamicStructorIdentifier.Info;
        case NodeKind::NamedIdentifier:
            return Storage.NamedIdentifier.Info;
        case NodeKind::IntrinsicFunctionIdentifier:
            return Storage.IntrinsicFunctionIdentifier.Info;
        case NodeKind::LiteralOperatorIdentifier:
            return Storage.LiteralOperatorIdentifier.Info;
        case NodeKind::LocalStaticGuardIdentifier:
            return Storage.LocalStaticGuardIdentifier.Info;
        case NodeKind::ConversionOperatorIdentifier:
            return Storage.ConversionOperatorIdentifier.Info;
        case NodeKind::StructorIdentifier:
            return Storage.StructorIdentifier.Info;
        case NodeKind::RttiBaseClassDescriptor:
            return Storage.RttiBaseClassDescriptor.Info;

        default:
            std::abort();
        }
    }

    [[nodiscard]] constexpr SymbolInfo& symbol() noexcept {
        switch (Kind) {
        case NodeKind::SpecialTableSymbol:
            return Storage.SpecialTableSymbol.Info;
        case NodeKind::LocalStaticGuardVariable:
            return Storage.LocalStaticGuardVariable.Info;
        case NodeKind::EncodedStringLiteral:
            return Storage.EncodedStringLiteral.Info;
        case NodeKind::VariableSymbol:
            return Storage.VariableSymbol.Info;
        case NodeKind::FunctionSymbol:
            return Storage.FunctionSymbol.Info;
        case NodeKind::Md5Symbol:
            return Storage.Md5Symbol.Info;
        default:
            std::abort();
        }
    }

    [[nodiscard]] constexpr Node* getUnqualifiedIdentifier() noexcept {
        return as<QualifiedNameNode>().Components->as<NodeArrayNode>().Nodes.back();
    }
};
} // namespace cxxdemangle::detail::msvc
