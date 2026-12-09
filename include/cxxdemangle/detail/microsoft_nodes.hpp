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
//
// This file defines the AST nodes used in the MSVC demangler.
//
//===----------------------------------------------------------------------===//

#pragma once

#include "microsoft_support.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cxxdemangle::detail::msvc {

// Storage classes
enum Qualifiers : uint8_t {
    Q_None = 0,
    Q_Const = 1 << 0,
    Q_Volatile = 1 << 1,
    Q_Far = 1 << 2,
    Q_Huge = 1 << 3,
    Q_Unaligned = 1 << 4,
    Q_Restrict = 1 << 5,
    Q_Pointer64 = 1 << 6
};

enum class StorageClass : uint8_t {
    None,
    PrivateStatic,
    ProtectedStatic,
    PublicStatic,
    Global,
    FunctionLocalStatic,
};

enum class PointerAffinity {
    None,
    Pointer,
    Reference,
    RValueReference
};
enum class FunctionRefQualifier {
    None,
    Reference,
    RValueReference
};

// Calling conventions
enum class CallingConv : uint8_t {
    None,
    Cdecl,
    Pascal,
    Thiscall,
    Stdcall,
    Fastcall,
    Clrcall,
    Eabi,
    Vectorcall,
    Regcall,
    Swift, // Clang-only
    SwiftAsync, // Clang-only
};

enum class ReferenceKind : uint8_t {
    None,
    LValueRef,
    RValueRef
};

enum OutputFlags {
    OF_Default = 0,
    OF_NoCallingConvention = 1 << 0,
    OF_NoTagSpecifier = 1 << 1,
    OF_NoAccessSpecifier = 1 << 2,
    OF_NoMemberType = 1 << 3,
    OF_NoReturnType = 1 << 4,
    OF_NoVariableType = 1 << 5,
    OF_NoVoidParameter = 1 << 6,
    OF_NoDecorativeRTTITypeDescriptor = 1 << 7,
};

// Types
enum class PrimitiveKind {
    Void,
    Bool,
    Char,
    Schar,
    Uchar,
    Char8,
    Char16,
    Char32,
    Short,
    Ushort,
    Int,
    Uint,
    Long,
    Ulong,
    Int64,
    Uint64,
    Wchar,
    Float,
    Double,
    Ldouble,
    Nullptr,
    Auto,
    DecltypeAuto,
};

enum class CharKind {
    Char,
    Char16,
    Char32,
    Wchar,
};

enum class IntrinsicFunctionKind : uint8_t {
    None,
    New, // ?2 # operator new
    Delete, // ?3 # operator delete
    Assign, // ?4 # operator=
    RightShift, // ?5 # operator>>
    LeftShift, // ?6 # operator<<
    LogicalNot, // ?7 # operator!
    Equals, // ?8 # operator==
    NotEquals, // ?9 # operator!=
    ArraySubscript, // ?A # operator[]
    Pointer, // ?C # operator->
    Dereference, // ?D # operator*
    Increment, // ?E # operator++
    Decrement, // ?F # operator--
    Minus, // ?G # operator-
    Plus, // ?H # operator+
    BitwiseAnd, // ?I # operator&
    MemberPointer, // ?J # operator->*
    Divide, // ?K # operator/
    Modulus, // ?L # operator%
    LessThan, // ?M operator<
    LessThanEqual, // ?N operator<=
    GreaterThan, // ?O operator>
    GreaterThanEqual, // ?P operator>=
    Comma, // ?Q operator,
    Parens, // ?R operator()
    BitwiseNot, // ?S operator~
    BitwiseXor, // ?T operator^
    BitwiseOr, // ?U operator|
    LogicalAnd, // ?V operator&&
    LogicalOr, // ?W operator||
    TimesEqual, // ?X operator*=
    PlusEqual, // ?Y operator+=
    MinusEqual, // ?Z operator-=
    DivEqual, // ?_0 operator/=
    ModEqual, // ?_1 operator%=
    RshEqual, // ?_2 operator>>=
    LshEqual, // ?_3 operator<<=
    BitwiseAndEqual, // ?_4 operator&=
    BitwiseOrEqual, // ?_5 operator|=
    BitwiseXorEqual, // ?_6 operator^=
    VbaseDtor, // ?_D # vbase destructor
    VecDelDtor, // ?_E # vector deleting destructor
    DefaultCtorClosure, // ?_F # default constructor closure
    ScalarDelDtor, // ?_G # scalar deleting destructor
    VecCtorIter, // ?_H # vector constructor iterator
    VecDtorIter, // ?_I # vector destructor iterator
    VecVbaseCtorIter, // ?_J # vector vbase constructor iterator
    VdispMap, // ?_K # virtual displacement map
    EHVecCtorIter, // ?_L # eh vector constructor iterator
    EHVecDtorIter, // ?_M # eh vector destructor iterator
    EHVecVbaseCtorIter, // ?_N # eh vector vbase constructor iterator
    CopyCtorClosure, // ?_O # copy constructor closure
    LocalVftableCtorClosure, // ?_T # local vftable constructor closure
    ArrayNew, // ?_U operator new[]
    ArrayDelete, // ?_V operator delete[]
    ManVectorCtorIter, // ?__A managed vector ctor iterator
    ManVectorDtorIter, // ?__B managed vector dtor iterator
    EHVectorCopyCtorIter, // ?__C EH vector copy ctor iterator
    EHVectorVbaseCopyCtorIter, // ?__D EH vector vbase copy ctor iterator
    VectorCopyCtorIter, // ?__G vector copy constructor iterator
    VectorVbaseCopyCtorIter, // ?__H vector vbase copy constructor iterator
    ManVectorVbaseCopyCtorIter, // ?__I managed vector vbase copy constructor
    CoAwait, // ?__L operator co_await
    Spaceship, // ?__M operator<=>
    MaxIntrinsic
};

enum class SpecialIntrinsicKind {
    None,
    Vftable,
    Vbtable,
    Typeof,
    VcallThunk,
    LocalStaticGuard,
    StringLiteralSymbol,
    UdtReturning,
    Unknown,
    DynamicInitializer,
    DynamicAtexitDestructor,
    RttiTypeDescriptor,
    RttiBaseClassDescriptor,
    RttiBaseClassArray,
    RttiClassHierarchyDescriptor,
    RttiCompleteObjLocator,
    LocalVftable,
    LocalStaticThreadGuard,
};

// Function classes
enum FuncClass : uint16_t {
    FC_None = 0,
    FC_Public = 1 << 0,
    FC_Protected = 1 << 1,
    FC_Private = 1 << 2,
    FC_Global = 1 << 3,
    FC_Static = 1 << 4,
    FC_Virtual = 1 << 5,
    FC_Far = 1 << 6,
    FC_ExternC = 1 << 7,
    FC_NoParameterList = 1 << 8,
    FC_VirtualThisAdjust = 1 << 9,
    FC_VirtualThisAdjustEx = 1 << 10,
    FC_StaticThisAdjust = 1 << 11,
};

enum class TagKind {
    Class,
    Struct,
    Union,
    Enum
};

enum class NodeKind {
    Unknown,

    SymbolStart,
    Md5Symbol = SymbolStart,
    EncodedStringLiteral,
    FunctionSymbol,
    LocalStaticGuardVariable,
    SpecialTableSymbol,
    VariableSymbol,
    SymbolEnd = VariableSymbol,

    IdentifierStart,
    ConversionOperatorIdentifier = IdentifierStart,
    DynamicStructorIdentifier,
    IntrinsicFunctionIdentifier,
    LiteralOperatorIdentifier,
    LocalStaticGuardIdentifier,
    NamedIdentifier,
    RttiBaseClassDescriptor,
    StructorIdentifier,
    VcallThunkIdentifier,
    IdentifierEnd = VcallThunkIdentifier,

    TypeStart,
    ArrayType = TypeStart,
    Custom,

    FunctionSignature,
    ThunkSignature,
    FunctionSignatureEnd = ThunkSignature,

    IntrinsicType,
    PointerType,
    PrimitiveType,
    TagType,
    TypeEnd = TagType,

    PointerAuthQualifier,

    IntegerLiteral,

    NodeArray,

    QualifiedName,

    TemplateParameterReference,
};

struct Node {
    explicit Node(NodeKind K)
        : Kind(K) {
    }

    virtual ~Node() = default;

    [[nodiscard]] constexpr NodeKind kind() const {
        return Kind;
    }

    virtual void output(OutputBuffer& OB, OutputFlags Flags) const = 0;

    std::string toString(OutputFlags Flags = OF_Default) const;

private:
    NodeKind Kind;
};

struct TypeNode;
struct PrimitiveTypeNode;
struct FunctionSignatureNode;
struct IdentifierNode;
struct NamedIdentifierNode;
struct VcallThunkIdentifierNode;
struct IntrinsicFunctionIdentifierNode;
struct LiteralOperatorIdentifierNode;
struct ConversionOperatorIdentifierNode;
struct StructorIdentifierNode;
struct ThunkSignatureNode;
struct PointerTypeNode;
struct ArrayTypeNode;
struct TagTypeNode;
struct NodeArrayNode;
struct QualifiedNameNode;
struct TemplateParameterReferenceNode;
struct EncodedStringLiteralNode;
struct IntegerLiteralNode;
struct RttiBaseClassDescriptorNode;
struct LocalStaticGuardVariableNode;
struct SymbolNode;
struct FunctionSymbolNode;
struct VariableSymbolNode;
struct SpecialTableSymbolNode;
struct PointerAuthQualifierNode;

struct TypeNode : public Node {
    explicit TypeNode(NodeKind K)
        : Node(K) {
    }

    virtual void outputPre(OutputBuffer& OB, OutputFlags Flags) const = 0;
    virtual void outputPost(OutputBuffer& OB, OutputFlags Flags) const = 0;

    void output(OutputBuffer& OB, OutputFlags Flags) const override {
        OutputBuffer::Scope Scope(OB);
        if (!Scope)
            return;
        outputPre(OB, Flags);
        outputPost(OB, Flags);
    }

    static bool classof(const Node* N) {
        return N->kind() >= NodeKind::TypeStart && N->kind() <= NodeKind::TypeEnd;
    }

    Qualifiers Quals = Q_None;
};

struct PrimitiveTypeNode : public TypeNode {
    explicit PrimitiveTypeNode(PrimitiveKind K)
        : TypeNode(NodeKind::PrimitiveType),
          PrimKind(K) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;

    void outputPost(OutputBuffer&, OutputFlags) const override {
    }

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::PrimitiveType;
    }

    PrimitiveKind PrimKind;
};

struct FunctionSignatureNode : public TypeNode {
    explicit FunctionSignatureNode(NodeKind K)
        : TypeNode(K) {
    }

    FunctionSignatureNode()
        : TypeNode(NodeKind::FunctionSignature) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() >= NodeKind::FunctionSignature && N->kind() <= NodeKind::FunctionSignatureEnd;
    }

    // Valid if this FunctionTypeNode is the Pointee of a PointerType or
    // MemberPointerType.
    PointerAffinity Affinity = PointerAffinity::None;

    // The function's calling convention.
    CallingConv CallConvention = CallingConv::None;

    // Function flags (global, public, etc)
    FuncClass FunctionClass = FC_Global;

    FunctionRefQualifier RefQualifier = FunctionRefQualifier::None;

    // The return type of the function.
    TypeNode* ReturnType = nullptr;

    // True if this is a C-style ... varargs function.
    bool IsVariadic = false;

    // Function parameters
    NodeArrayNode* Params = nullptr;

    // True if the function type is noexcept.
    bool IsNoexcept = false;
};

struct IdentifierNode : public Node {
    explicit IdentifierNode(NodeKind K)
        : Node(K) {
    }

    static bool classof(const Node* N) {
        return N->kind() >= NodeKind::IdentifierStart && N->kind() <= NodeKind::IdentifierEnd;
    }

    NodeArrayNode* TemplateParams = nullptr;

protected:
    void outputTemplateParameters(OutputBuffer& OB, OutputFlags Flags) const;
};

struct VcallThunkIdentifierNode : public IdentifierNode {
    VcallThunkIdentifierNode()
        : IdentifierNode(NodeKind::VcallThunkIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::VcallThunkIdentifier;
    }

    uint64_t OffsetInVTable = 0;
};

struct DynamicStructorIdentifierNode : public IdentifierNode {
    DynamicStructorIdentifierNode()
        : IdentifierNode(NodeKind::DynamicStructorIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::DynamicStructorIdentifier;
    }

    VariableSymbolNode* Variable = nullptr;
    QualifiedNameNode* Name = nullptr;
    bool IsDestructor = false;
};

struct NamedIdentifierNode : public IdentifierNode {
    NamedIdentifierNode()
        : IdentifierNode(NodeKind::NamedIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::NamedIdentifier;
    }

    std::string_view Name;
};

struct IntrinsicFunctionIdentifierNode : public IdentifierNode {
    explicit IntrinsicFunctionIdentifierNode(IntrinsicFunctionKind Operator)
        : IdentifierNode(NodeKind::IntrinsicFunctionIdentifier),
          Operator(Operator) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::IntrinsicFunctionIdentifier;
    }

    IntrinsicFunctionKind Operator;
};

struct LiteralOperatorIdentifierNode : public IdentifierNode {
    LiteralOperatorIdentifierNode()
        : IdentifierNode(NodeKind::LiteralOperatorIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::LiteralOperatorIdentifier;
    }

    std::string_view Name;
};

struct LocalStaticGuardIdentifierNode : public IdentifierNode {
    LocalStaticGuardIdentifierNode()
        : IdentifierNode(NodeKind::LocalStaticGuardIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::LocalStaticGuardIdentifier;
    }

    bool IsThread = false;
    uint32_t ScopeIndex = 0;
};

struct ConversionOperatorIdentifierNode : public IdentifierNode {
    ConversionOperatorIdentifierNode()
        : IdentifierNode(NodeKind::ConversionOperatorIdentifier) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::ConversionOperatorIdentifier;
    }

    // The type that this operator converts too.
    TypeNode* TargetType = nullptr;
};

struct StructorIdentifierNode : public IdentifierNode {
    StructorIdentifierNode()
        : IdentifierNode(NodeKind::StructorIdentifier) {
    }

    explicit StructorIdentifierNode(bool IsDestructor)
        : IdentifierNode(NodeKind::StructorIdentifier),
          IsDestructor(IsDestructor) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::StructorIdentifier;
    }

    // The name of the class that this is a structor of.
    IdentifierNode* Class = nullptr;
    bool IsDestructor = false;
};

struct ThunkSignatureNode : public FunctionSignatureNode {
    ThunkSignatureNode()
        : FunctionSignatureNode(NodeKind::ThunkSignature) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::ThunkSignature;
    }

    struct ThisAdjustor {
        uint32_t StaticOffset = 0;
        int32_t VBPtrOffset = 0;
        int32_t VBOffsetOffset = 0;
        int32_t VtordispOffset = 0;
    };

    ThisAdjustor ThisAdjust;
};

struct PointerTypeNode : public TypeNode {
    PointerTypeNode()
        : TypeNode(NodeKind::PointerType) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::PointerType;
    }

    // Is this a pointer, reference, or rvalue-reference?
    PointerAffinity Affinity = PointerAffinity::None;

    // If this is a member pointer, this is the class that the member is in.
    QualifiedNameNode* ClassParent = nullptr;

    PointerAuthQualifierNode* PointerAuthQualifier = nullptr;

    // Represents a type X in "a pointer to X", "a reference to X", or
    // "rvalue-reference to X"
    TypeNode* Pointee = nullptr;
};

struct TagTypeNode : public TypeNode {
    explicit TagTypeNode(TagKind Tag)
        : TypeNode(NodeKind::TagType),
          Tag(Tag) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::TagType;
    }

    QualifiedNameNode* QualifiedName = nullptr;
    TagKind Tag;
};

struct ArrayTypeNode : public TypeNode {
    ArrayTypeNode()
        : TypeNode(NodeKind::ArrayType) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    void outputDimensionsImpl(OutputBuffer& OB, OutputFlags Flags) const;
    void outputOneDimension(OutputBuffer& OB, OutputFlags Flags, Node* N) const;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::ArrayType;
    }

    // A list of array dimensions.  e.g. [3,4,5] in `int Foo[3][4][5]`
    NodeArrayNode* Dimensions = nullptr;

    // The type of array element.
    TypeNode* ElementType = nullptr;
};

struct IntrinsicNode : public TypeNode {
    IntrinsicNode()
        : TypeNode(NodeKind::IntrinsicType) {
    }

    void output(OutputBuffer&, OutputFlags) const override {
    }

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::IntrinsicType;
    }
};

struct CustomTypeNode : public TypeNode {
    CustomTypeNode()
        : TypeNode(NodeKind::Custom) {
    }

    void outputPre(OutputBuffer& OB, OutputFlags Flags) const override;
    void outputPost(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::Custom;
    }

    IdentifierNode* Identifier = nullptr;
};

struct NodeArrayNode : public Node {
    NodeArrayNode()
        : Node(NodeKind::NodeArray) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    void output(OutputBuffer& OB, OutputFlags Flags, std::string_view Separator) const;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::NodeArray;
    }

    std::vector<Node*> Nodes;
};

struct QualifiedNameNode : public Node {
    QualifiedNameNode()
        : Node(NodeKind::QualifiedName) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::QualifiedName;
    }

    NodeArrayNode* Components = nullptr;

    IdentifierNode* getUnqualifiedIdentifier() {
        Node* LastComponent = Components->Nodes[Components->Nodes.size() - 1];
        return static_cast<IdentifierNode*>(LastComponent);
    }
};

struct TemplateParameterReferenceNode : public Node {
    TemplateParameterReferenceNode()
        : Node(NodeKind::TemplateParameterReference) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::TemplateParameterReference;
    }

    SymbolNode* Symbol = nullptr;

    int ThunkOffsetCount = 0;
    std::array<int64_t, 3> ThunkOffsets;
    PointerAffinity Affinity = PointerAffinity::None;
    bool IsMemberPointer = false;
};

struct IntegerLiteralNode : public Node {
    IntegerLiteralNode()
        : Node(NodeKind::IntegerLiteral) {
    }

    IntegerLiteralNode(uint64_t Value, bool IsNegative)
        : Node(NodeKind::IntegerLiteral),
          Value(Value),
          IsNegative(IsNegative) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::IntegerLiteral;
    }

    uint64_t Value = 0;
    bool IsNegative = false;
};

struct RttiBaseClassDescriptorNode : public IdentifierNode {
    RttiBaseClassDescriptorNode()
        : IdentifierNode(NodeKind::RttiBaseClassDescriptor) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::RttiBaseClassDescriptor;
    }

    uint32_t NVOffset = 0;
    int32_t VBPtrOffset = 0;
    uint32_t VBTableOffset = 0;
    uint32_t Flags = 0;
};

struct SymbolNode : public Node {
    explicit SymbolNode(NodeKind K)
        : Node(K) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() >= NodeKind::SymbolStart && N->kind() <= NodeKind::SymbolEnd;
    }

    QualifiedNameNode* Name = nullptr;
};

struct SpecialTableSymbolNode : public SymbolNode {
    explicit SpecialTableSymbolNode()
        : SymbolNode(NodeKind::SpecialTableSymbol) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::SpecialTableSymbol;
    }

    NodeArrayNode* TargetNames = nullptr;
    Qualifiers Quals = Qualifiers::Q_None;
};

struct LocalStaticGuardVariableNode : public SymbolNode {
    LocalStaticGuardVariableNode()
        : SymbolNode(NodeKind::LocalStaticGuardVariable) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::LocalStaticGuardVariable;
    }

    bool IsVisible = false;
};

struct EncodedStringLiteralNode : public SymbolNode {
    EncodedStringLiteralNode()
        : SymbolNode(NodeKind::EncodedStringLiteral) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::EncodedStringLiteral;
    }

    std::string_view DecodedString;
    bool IsTruncated = false;
    CharKind Char = CharKind::Char;
};

struct VariableSymbolNode : public SymbolNode {
    VariableSymbolNode()
        : SymbolNode(NodeKind::VariableSymbol) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::VariableSymbol;
    }

    virtual bool shouldOutputName(OutputFlags) const {
        return true;
    }

    StorageClass SC = StorageClass::None;
    TypeNode* Type = nullptr;
};

struct TypeSymbolNode : public VariableSymbolNode {
    using VariableSymbolNode::VariableSymbolNode;

    bool shouldOutputName(OutputFlags Flags) const override {
        return !(Flags & OF_NoDecorativeRTTITypeDescriptor);
    }
};

struct FunctionSymbolNode : public SymbolNode {
    FunctionSymbolNode()
        : SymbolNode(NodeKind::FunctionSymbol) {
    }

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::FunctionSymbol;
    }

    FunctionSignatureNode* Signature = nullptr;
};

struct PointerAuthQualifierNode : public Node {
    PointerAuthQualifierNode()
        : Node(NodeKind::PointerAuthQualifier) {
    }

    // __ptrauth takes three arguments:
    //  - key
    //  - isAddressDiscriminated
    //  - extra discriminator
    static constexpr unsigned NumArgs = 3;
    typedef std::array<uint64_t, NumArgs> ArgArray;

    void output(OutputBuffer& OB, OutputFlags Flags) const override;

    static bool classof(const Node* N) {
        return N->kind() == NodeKind::PointerAuthQualifier;
    }

    // List of arguments.
    NodeArrayNode* Components = nullptr;
};

// Writes a space if the last token does not end with a punctuation.
inline void outputSpaceIfNecessary(OutputBuffer& OB) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (OB.empty())
        return;

    char C = OB.back();
    if (isAsciiAlnum(C) || C == '>')
        OB << " ";
}

inline void outputSingleQualifier(OutputBuffer& OB, Qualifiers Q) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Q) {
    case Q_Const:
        OB << "const";
        break;
    case Q_Volatile:
        OB << "volatile";
        break;
    case Q_Restrict:
        OB << "__restrict";
        break;
    default:
        break;
    }
}

inline bool outputQualifierIfPresent(OutputBuffer& OB, Qualifiers Q, Qualifiers Mask, bool NeedSpace) {
    if (!(Q & Mask))
        return NeedSpace;

    if (NeedSpace)
        OB << " ";

    outputSingleQualifier(OB, Mask);
    return true;
}

inline void outputQualifiers(OutputBuffer& OB, Qualifiers Q, bool SpaceBefore, bool SpaceAfter) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Q == Q_None)
        return;

    size_t Pos1 = OB.getCurrentPosition();
    SpaceBefore = outputQualifierIfPresent(OB, Q, Q_Const, SpaceBefore);
    SpaceBefore = outputQualifierIfPresent(OB, Q, Q_Volatile, SpaceBefore);
    outputQualifierIfPresent(OB, Q, Q_Restrict, SpaceBefore);
    size_t Pos2 = OB.getCurrentPosition();
    if (SpaceAfter && Pos2 > Pos1)
        OB << " ";
}

inline void outputCallingConvention(OutputBuffer& OB, CallingConv CC) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    outputSpaceIfNecessary(OB);

    switch (CC) {
    case CallingConv::Cdecl:
        OB << "__cdecl";
        break;
    case CallingConv::Fastcall:
        OB << "__fastcall";
        break;
    case CallingConv::Pascal:
        OB << "__pascal";
        break;
    case CallingConv::Regcall:
        OB << "__regcall";
        break;
    case CallingConv::Stdcall:
        OB << "__stdcall";
        break;
    case CallingConv::Thiscall:
        OB << "__thiscall";
        break;
    case CallingConv::Eabi:
        OB << "__eabi";
        break;
    case CallingConv::Vectorcall:
        OB << "__vectorcall";
        break;
    case CallingConv::Clrcall:
        OB << "__clrcall";
        break;
    case CallingConv::Swift:
        OB << "__attribute__((__swiftcall__)) ";
        break;
    case CallingConv::SwiftAsync:
        OB << "__attribute__((__swiftasynccall__)) ";
        break;
    default:
        break;
    }
}

inline std::string Node::toString(OutputFlags Flags) const {
    OutputBuffer OB;
    this->output(OB, Flags);
    return OB.take();
}

inline void PrimitiveTypeNode::outputPre(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (PrimKind) {
    case PrimitiveKind::Void:
        OB << "void";
        break;
    case PrimitiveKind::Bool:
        OB << "bool";
        break;
    case PrimitiveKind::Char:
        OB << "char";
        break;
    case PrimitiveKind::Schar:
        OB << "signed char";
        break;
    case PrimitiveKind::Uchar:
        OB << "unsigned char";
        break;
    case PrimitiveKind::Char8:
        OB << "char8_t";
        break;
    case PrimitiveKind::Char16:
        OB << "char16_t";
        break;
    case PrimitiveKind::Char32:
        OB << "char32_t";
        break;
    case PrimitiveKind::Short:
        OB << "short";
        break;
    case PrimitiveKind::Ushort:
        OB << "unsigned short";
        break;
    case PrimitiveKind::Int:
        OB << "int";
        break;
    case PrimitiveKind::Uint:
        OB << "unsigned int";
        break;
    case PrimitiveKind::Long:
        OB << "long";
        break;
    case PrimitiveKind::Ulong:
        OB << "unsigned long";
        break;
    case PrimitiveKind::Int64:
        OB << "__int64";
        break;
    case PrimitiveKind::Uint64:
        OB << "unsigned __int64";
        break;
    case PrimitiveKind::Wchar:
        OB << "wchar_t";
        break;
    case PrimitiveKind::Float:
        OB << "float";
        break;
    case PrimitiveKind::Double:
        OB << "double";
        break;
    case PrimitiveKind::Ldouble:
        OB << "long double";
        break;
    case PrimitiveKind::Nullptr:
        OB << "std::nullptr_t";
        break;
    case PrimitiveKind::Auto:
        OB << "auto";
        break;
    case PrimitiveKind::DecltypeAuto:
        OB << "decltype(auto)";
        break;
    }
    outputQualifiers(OB, Quals, true, false);
}

inline void NodeArrayNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(OB, Flags, ", ");
}

inline void NodeArrayNode::output(OutputBuffer& OB, OutputFlags Flags, std::string_view Separator) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Nodes.size() == 0)
        return;
    if (Nodes[0])
        Nodes[0]->output(OB, Flags);
    for (size_t I = 1; I < Nodes.size(); ++I) {
        OB << Separator;
        Nodes[I]->output(OB, Flags);
    }
}

inline void EncodedStringLiteralNode::output(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Char) {
    case CharKind::Wchar:
        OB << "L\"";
        break;
    case CharKind::Char:
        OB << "\"";
        break;
    case CharKind::Char16:
        OB << "u\"";
        break;
    case CharKind::Char32:
        OB << "U\"";
        break;
    }
    OB << DecodedString << "\"";
    if (IsTruncated)
        OB << "...";
}

inline void IntegerLiteralNode::output(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (IsNegative)
        OB << '-';
    OB << Value;
}

inline void TemplateParameterReferenceNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (ThunkOffsetCount > 0)
        OB << "{";
    else if (Affinity == PointerAffinity::Pointer)
        OB << "&";

    if (Symbol) {
        Symbol->output(OB, Flags);
        if (ThunkOffsetCount > 0)
            OB << ", ";
    }

    if (ThunkOffsetCount > 0)
        OB << ThunkOffsets[0];
    for (int I = 1; I < ThunkOffsetCount; ++I) {
        OB << ", " << ThunkOffsets[I];
    }
    if (ThunkOffsetCount > 0)
        OB << "}";
}

inline void IdentifierNode::outputTemplateParameters(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!TemplateParams)
        return;
    OB << "<";
    TemplateParams->output(OB, Flags);
    OB << ">";
}

inline void DynamicStructorIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (IsDestructor)
        OB << "`dynamic atexit destructor for ";
    else
        OB << "`dynamic initializer for ";

    if (Variable) {
        OB << "`";
        Variable->output(OB, Flags);
        OB << "''";
    }
    else {
        OB << "'";
        Name->output(OB, Flags);
        OB << "''";
    }
}

inline void NamedIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << Name;
    outputTemplateParameters(OB, Flags);
}

inline void IntrinsicFunctionIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Operator) {
    case IntrinsicFunctionKind::New:
        OB << "operator new";
        break;
    case IntrinsicFunctionKind::Delete:
        OB << "operator delete";
        break;
    case IntrinsicFunctionKind::Assign:
        OB << "operator=";
        break;
    case IntrinsicFunctionKind::RightShift:
        OB << "operator>>";
        break;
    case IntrinsicFunctionKind::LeftShift:
        OB << "operator<<";
        break;
    case IntrinsicFunctionKind::LogicalNot:
        OB << "operator!";
        break;
    case IntrinsicFunctionKind::Equals:
        OB << "operator==";
        break;
    case IntrinsicFunctionKind::NotEquals:
        OB << "operator!=";
        break;
    case IntrinsicFunctionKind::ArraySubscript:
        OB << "operator[]";
        break;
    case IntrinsicFunctionKind::Pointer:
        OB << "operator->";
        break;
    case IntrinsicFunctionKind::Increment:
        OB << "operator++";
        break;
    case IntrinsicFunctionKind::Decrement:
        OB << "operator--";
        break;
    case IntrinsicFunctionKind::Minus:
        OB << "operator-";
        break;
    case IntrinsicFunctionKind::Plus:
        OB << "operator+";
        break;
    case IntrinsicFunctionKind::Dereference:
        OB << "operator*";
        break;
    case IntrinsicFunctionKind::BitwiseAnd:
        OB << "operator&";
        break;
    case IntrinsicFunctionKind::MemberPointer:
        OB << "operator->*";
        break;
    case IntrinsicFunctionKind::Divide:
        OB << "operator/";
        break;
    case IntrinsicFunctionKind::Modulus:
        OB << "operator%";
        break;
    case IntrinsicFunctionKind::LessThan:
        OB << "operator<";
        break;
    case IntrinsicFunctionKind::LessThanEqual:
        OB << "operator<=";
        break;
    case IntrinsicFunctionKind::GreaterThan:
        OB << "operator>";
        break;
    case IntrinsicFunctionKind::GreaterThanEqual:
        OB << "operator>=";
        break;
    case IntrinsicFunctionKind::Comma:
        OB << "operator,";
        break;
    case IntrinsicFunctionKind::Parens:
        OB << "operator()";
        break;
    case IntrinsicFunctionKind::BitwiseNot:
        OB << "operator~";
        break;
    case IntrinsicFunctionKind::BitwiseXor:
        OB << "operator^";
        break;
    case IntrinsicFunctionKind::BitwiseOr:
        OB << "operator|";
        break;
    case IntrinsicFunctionKind::LogicalAnd:
        OB << "operator&&";
        break;
    case IntrinsicFunctionKind::LogicalOr:
        OB << "operator||";
        break;
    case IntrinsicFunctionKind::TimesEqual:
        OB << "operator*=";
        break;
    case IntrinsicFunctionKind::PlusEqual:
        OB << "operator+=";
        break;
    case IntrinsicFunctionKind::MinusEqual:
        OB << "operator-=";
        break;
    case IntrinsicFunctionKind::DivEqual:
        OB << "operator/=";
        break;
    case IntrinsicFunctionKind::ModEqual:
        OB << "operator%=";
        break;
    case IntrinsicFunctionKind::RshEqual:
        OB << "operator>>=";
        break;
    case IntrinsicFunctionKind::LshEqual:
        OB << "operator<<=";
        break;
    case IntrinsicFunctionKind::BitwiseAndEqual:
        OB << "operator&=";
        break;
    case IntrinsicFunctionKind::BitwiseOrEqual:
        OB << "operator|=";
        break;
    case IntrinsicFunctionKind::BitwiseXorEqual:
        OB << "operator^=";
        break;
    case IntrinsicFunctionKind::VbaseDtor:
        OB << "`vbase dtor'";
        break;
    case IntrinsicFunctionKind::VecDelDtor:
        OB << "`vector deleting dtor'";
        break;
    case IntrinsicFunctionKind::DefaultCtorClosure:
        OB << "`default ctor closure'";
        break;
    case IntrinsicFunctionKind::ScalarDelDtor:
        OB << "`scalar deleting dtor'";
        break;
    case IntrinsicFunctionKind::VecCtorIter:
        OB << "`vector ctor iterator'";
        break;
    case IntrinsicFunctionKind::VecDtorIter:
        OB << "`vector dtor iterator'";
        break;
    case IntrinsicFunctionKind::VecVbaseCtorIter:
        OB << "`vector vbase ctor iterator'";
        break;
    case IntrinsicFunctionKind::VdispMap:
        OB << "`virtual displacement map'";
        break;
    case IntrinsicFunctionKind::EHVecCtorIter:
        OB << "`eh vector ctor iterator'";
        break;
    case IntrinsicFunctionKind::EHVecDtorIter:
        OB << "`eh vector dtor iterator'";
        break;
    case IntrinsicFunctionKind::EHVecVbaseCtorIter:
        OB << "`eh vector vbase ctor iterator'";
        break;
    case IntrinsicFunctionKind::CopyCtorClosure:
        OB << "`copy ctor closure'";
        break;
    case IntrinsicFunctionKind::LocalVftableCtorClosure:
        OB << "`local vftable ctor closure'";
        break;
    case IntrinsicFunctionKind::ArrayNew:
        OB << "operator new[]";
        break;
    case IntrinsicFunctionKind::ArrayDelete:
        OB << "operator delete[]";
        break;
    case IntrinsicFunctionKind::ManVectorCtorIter:
        OB << "`managed vector ctor iterator'";
        break;
    case IntrinsicFunctionKind::ManVectorDtorIter:
        OB << "`managed vector dtor iterator'";
        break;
    case IntrinsicFunctionKind::EHVectorCopyCtorIter:
        OB << "`EH vector copy ctor iterator'";
        break;
    case IntrinsicFunctionKind::EHVectorVbaseCopyCtorIter:
        OB << "`EH vector vbase copy ctor iterator'";
        break;
    case IntrinsicFunctionKind::VectorCopyCtorIter:
        OB << "`vector copy ctor iterator'";
        break;
    case IntrinsicFunctionKind::VectorVbaseCopyCtorIter:
        OB << "`vector vbase copy constructor iterator'";
        break;
    case IntrinsicFunctionKind::ManVectorVbaseCopyCtorIter:
        OB << "`managed vector vbase copy constructor iterator'";
        break;
    case IntrinsicFunctionKind::CoAwait:
        OB << "operator co_await";
        break;
    case IntrinsicFunctionKind::Spaceship:
        OB << "operator<=>";
        break;
    case IntrinsicFunctionKind::MaxIntrinsic:
    case IntrinsicFunctionKind::None:
        break;
    }
    outputTemplateParameters(OB, Flags);
}

inline void LocalStaticGuardIdentifierNode::output(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (IsThread)
        OB << "`local static thread guard'";
    else
        OB << "`local static guard'";
    if (ScopeIndex > 0)
        OB << "{" << ScopeIndex << "}";
}

inline void ConversionOperatorIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "operator";
    outputTemplateParameters(OB, Flags);
    OB << " ";
    TargetType->output(OB, Flags);
}

inline void StructorIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (IsDestructor)
        OB << "~";
    Class->output(OB, Flags);
    outputTemplateParameters(OB, Flags);
}

inline void LiteralOperatorIdentifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "operator \"\"" << Name;
    outputTemplateParameters(OB, Flags);
}

inline void FunctionSignatureNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(Flags & OF_NoAccessSpecifier)) {
        if (FunctionClass & FC_Public)
            OB << "public: ";
        if (FunctionClass & FC_Protected)
            OB << "protected: ";
        if (FunctionClass & FC_Private)
            OB << "private: ";
    }

    if (!(Flags & OF_NoMemberType)) {
        if (!(FunctionClass & FC_Global)) {
            if (FunctionClass & FC_Static)
                OB << "static ";
        }
        if (FunctionClass & FC_Virtual)
            OB << "virtual ";

        if (FunctionClass & FC_ExternC)
            OB << "extern \"C\" ";
    }

    if (!(Flags & OF_NoReturnType) && ReturnType) {
        ReturnType->outputPre(OB, Flags);
        OB << " ";
    }

    if (!(Flags & OF_NoCallingConvention))
        outputCallingConvention(OB, CallConvention);
}

inline void FunctionSignatureNode::outputPost(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(FunctionClass & FC_NoParameterList)) {
        OB << "(";
        if (Params)
            Params->output(OB, Flags);
        else if (!(Flags & OF_NoVoidParameter))
            OB << "void";

        if (IsVariadic) {
            if (OB.back() != '(')
                OB << ", ";
            OB << "...";
        }
        OB << ")";
    }

    if (Quals & Q_Const)
        OB << " const";
    if (Quals & Q_Volatile)
        OB << " volatile";
    if (Quals & Q_Restrict)
        OB << " __restrict";
    if (Quals & Q_Unaligned)
        OB << " __unaligned";

    if (IsNoexcept)
        OB << " noexcept";

    if (RefQualifier == FunctionRefQualifier::Reference)
        OB << " &";
    else if (RefQualifier == FunctionRefQualifier::RValueReference)
        OB << " &&";

    if (!(Flags & OF_NoReturnType) && ReturnType)
        ReturnType->outputPost(OB, Flags);
}

inline void ThunkSignatureNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "[thunk]: ";

    FunctionSignatureNode::outputPre(OB, Flags);
}

inline void ThunkSignatureNode::outputPost(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (FunctionClass & FC_StaticThisAdjust) {
        OB << "`adjustor{" << ThisAdjust.StaticOffset << "}'";
    }
    else if (FunctionClass & FC_VirtualThisAdjust) {
        if (FunctionClass & FC_VirtualThisAdjustEx) {
            OB << "`vtordispex{" << ThisAdjust.VBPtrOffset << ", " << ThisAdjust.VBOffsetOffset << ", "
               << ThisAdjust.VtordispOffset << ", " << ThisAdjust.StaticOffset << "}'";
        }
        else {
            OB << "`vtordisp{" << ThisAdjust.VtordispOffset << ", " << ThisAdjust.StaticOffset << "}'";
        }
    }

    FunctionSignatureNode::outputPost(OB, Flags);
}

inline void PointerTypeNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Pointee->kind() == NodeKind::FunctionSignature) {
        // If this is a pointer to a function, don't output the calling convention.
        // It needs to go inside the parentheses.
        const FunctionSignatureNode* Sig = static_cast<const FunctionSignatureNode*>(Pointee);
        Sig->outputPre(OB, OF_NoCallingConvention);
    }
    else
        Pointee->outputPre(OB, Flags);

    outputSpaceIfNecessary(OB);

    if (Quals & Q_Unaligned)
        OB << "__unaligned ";

    if (Pointee->kind() == NodeKind::ArrayType) {
        OB << "(";
    }
    else if (Pointee->kind() == NodeKind::FunctionSignature) {
        OB << "(";
        const FunctionSignatureNode* Sig = static_cast<const FunctionSignatureNode*>(Pointee);
        outputCallingConvention(OB, Sig->CallConvention);
        OB << " ";
    }

    if (ClassParent) {
        ClassParent->output(OB, Flags);
        OB << "::";
    }

    switch (Affinity) {
    case PointerAffinity::Pointer:
        OB << "*";
        break;
    case PointerAffinity::Reference:
        OB << "&";
        break;
    case PointerAffinity::RValueReference:
        OB << "&&";
        break;
    default:
        if (!(false)) {
            OB.fail();
            return;
        }
    }
    outputQualifiers(OB, Quals, false, false);

    if (PointerAuthQualifier)
        PointerAuthQualifier->output(OB, Flags);
}

inline void PointerTypeNode::outputPost(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Pointee->kind() == NodeKind::ArrayType || Pointee->kind() == NodeKind::FunctionSignature)
        OB << ")";

    Pointee->outputPost(OB, Flags);
}

inline void TagTypeNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(Flags & OF_NoTagSpecifier)) {
        switch (Tag) {
        case TagKind::Class:
            OB << "class";
            break;
        case TagKind::Struct:
            OB << "struct";
            break;
        case TagKind::Union:
            OB << "union";
            break;
        case TagKind::Enum:
            OB << "enum";
            break;
        }
        OB << " ";
    }
    QualifiedName->output(OB, Flags);
    outputQualifiers(OB, Quals, true, false);
}

inline void TagTypeNode::outputPost(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
}

inline void ArrayTypeNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    ElementType->outputPre(OB, Flags);
    outputQualifiers(OB, Quals, true, false);
}

inline void ArrayTypeNode::outputOneDimension(OutputBuffer& OB, OutputFlags Flags, Node* N) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(N->kind() == NodeKind::IntegerLiteral)) {
        OB.fail();
        return;
    }
    IntegerLiteralNode* ILN = static_cast<IntegerLiteralNode*>(N);
    if (ILN->Value != 0)
        ILN->output(OB, Flags);
}

inline void ArrayTypeNode::outputDimensionsImpl(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Dimensions->Nodes.size() == 0)
        return;

    outputOneDimension(OB, Flags, Dimensions->Nodes[0]);
    for (size_t I = 1; I < Dimensions->Nodes.size(); ++I) {
        OB << "][";
        outputOneDimension(OB, Flags, Dimensions->Nodes[I]);
    }
}

inline void ArrayTypeNode::outputPost(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "[";
    outputDimensionsImpl(OB, Flags);
    OB << "]";

    ElementType->outputPost(OB, Flags);
}

inline void SymbolNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    Name->output(OB, Flags);
}

inline void FunctionSymbolNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    Signature->outputPre(OB, Flags);
    outputSpaceIfNecessary(OB);
    Name->output(OB, Flags);
    Signature->outputPost(OB, Flags);
}

inline void PointerAuthQualifierNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "__ptrauth(";
    Components->output(OB, Flags);
    OB << ")";
}

inline void VariableSymbolNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    const char* AccessSpec = nullptr;
    bool IsStatic = true;
    switch (SC) {
    case StorageClass::PrivateStatic:
        AccessSpec = "private";
        break;
    case StorageClass::PublicStatic:
        AccessSpec = "public";
        break;
    case StorageClass::ProtectedStatic:
        AccessSpec = "protected";
        break;
    default:
        IsStatic = false;
        break;
    }
    if (!(Flags & OF_NoAccessSpecifier) && AccessSpec)
        OB << AccessSpec << ": ";
    if (!(Flags & OF_NoMemberType) && IsStatic)
        OB << "static ";

    if (!(Flags & OF_NoVariableType) && Type)
        Type->outputPre(OB, Flags);
    if (shouldOutputName(Flags)) {
        outputSpaceIfNecessary(OB);
        Name->output(OB, Flags);
    }
    if (!(Flags & OF_NoVariableType) && Type)
        Type->outputPost(OB, Flags);
}

inline void CustomTypeNode::outputPre(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    Identifier->output(OB, Flags);
}

inline void CustomTypeNode::outputPost(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
}

inline void QualifiedNameNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    Components->output(OB, Flags, "::");
}

inline void RttiBaseClassDescriptorNode::output(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "`RTTI Base Class Descriptor at (";
    OB << NVOffset << ", " << VBPtrOffset << ", " << VBTableOffset << ", " << this->Flags;
    OB << ")'";
}

inline void LocalStaticGuardVariableNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    Name->output(OB, Flags);
}

inline void VcallThunkIdentifierNode::output(OutputBuffer& OB, OutputFlags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "`vcall'{" << OffsetInVTable << ", {flat}}";
}

inline void SpecialTableSymbolNode::output(OutputBuffer& OB, OutputFlags Flags) const {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    outputQualifiers(OB, Quals, false, true);
    Name->output(OB, Flags);
    if (TargetNames) {
        OB << "{for `";
        TargetNames->output(OB, Flags, "'s `");
        OB << "'}";
    }
}

} // namespace cxxdemangle::detail::msvc
