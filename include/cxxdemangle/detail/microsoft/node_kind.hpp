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

#include <cstdint>

namespace cxxdemangle::detail::msvc {
// Storage classes
enum Qualifiers : uint8_t {
    Q_None = 0,
    Q_Const = 1 << 0,
    Q_Volatile = 1 << 1,
    Q_ConstVolatile = Q_Const | Q_Volatile,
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

enum class NodeKind : std::uint8_t {
    PrimitiveType,
    FunctionSignature,
    VcallThunkIdentifier,
    DynamicStructorIdentifier,
    NamedIdentifier,
    IntrinsicFunctionIdentifier,
    LiteralOperatorIdentifier,
    LocalStaticGuardIdentifier,
    ConversionOperatorIdentifier,
    StructorIdentifier,
    ThunkSignature,
    PointerType,
    TagType,
    ArrayType,
    Custom,
    NodeArray,
    QualifiedName,
    TemplateParameterReference,
    IntegerLiteral,
    RttiBaseClassDescriptor,
    SpecialTableSymbol,
    LocalStaticGuardVariable,
    EncodedStringLiteral,
    VariableSymbol,
    FunctionSymbol,
    PointerAuthQualifier,
    Md5Symbol,
};
} // namespace cxxdemangle::detail::msvc
