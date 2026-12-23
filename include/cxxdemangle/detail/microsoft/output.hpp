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

#include "node.hpp"
#include "output_buffer.hpp"

namespace cxxdemangle::detail::msvc {

inline void output(Node const&, OutputBuffer&, OutputFlags);
inline void outputPre(Node const&, OutputBuffer&, OutputFlags);
inline void outputPost(Node const&, OutputBuffer&, OutputFlags);
inline void output(NodeArrayNode const&, OutputBuffer&, OutputFlags, std::string_view);

inline void outputPost(PrimitiveTypeNode const&, OutputBuffer&, OutputFlags) {
}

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

inline void outputPre(PrimitiveTypeNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Data.PrimKind) {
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
    outputQualifiers(OB, Data.Spec.Quals, true, false);
}

inline void output(NodeArrayNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(Data, OB, Flags, ", ");
}

inline void output(NodeArrayNode const& Data, OutputBuffer& OB, OutputFlags Flags, std::string_view Separator) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.Nodes.size() == 0)
        return;
    if (Data.Nodes[0])
        output(*Data.Nodes[0], OB, Flags);
    for (size_t I = 1; I < Data.Nodes.size(); ++I) {
        OB << Separator;
        output(*Data.Nodes[I], OB, Flags);
    }
}

inline void output(EncodedStringLiteralNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Data.Char) {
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
    OB << Data.DecodedString << "\"";
    if (Data.IsTruncated)
        OB << "...";
}

inline void output(IntegerLiteralNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.IsNegative)
        OB << '-';
    OB << Data.Value;
}

inline void output(TemplateParameterReferenceNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.ThunkOffsetCount > 0)
        OB << "{";
    else if (Data.Affinity == PointerAffinity::Pointer)
        OB << "&";

    if (Data.Symbol) {
        output(*Data.Symbol, OB, Flags);
        if (Data.ThunkOffsetCount > 0)
            OB << ", ";
    }

    if (Data.ThunkOffsetCount > 0)
        OB << Data.ThunkOffsets[0];
    for (int I = 1; I < Data.ThunkOffsetCount; ++I) {
        OB << ", " << Data.ThunkOffsets[I];
    }
    if (Data.ThunkOffsetCount > 0)
        OB << "}";
}

inline void outputTemplateParameters(IdentifierInfo const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!Data.TemplateParams)
        return;
    OB << "<";
    output(*Data.TemplateParams, OB, Flags);
    OB << ">";
}

inline void output(DynamicStructorIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.IsDestructor)
        OB << "`dynamic atexit destructor for ";
    else
        OB << "`dynamic initializer for ";

    if (Data.Variable) {
        OB << "`";
        output(*Data.Variable, OB, Flags);
        OB << "''";
    }
    else {
        OB << "'";
        output(*Data.Name, OB, Flags);
        OB << "''";
    }
}

inline void output(NamedIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << Data.Name;
    outputTemplateParameters(Data.Info, OB, Flags);
}

inline void output(IntrinsicFunctionIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    switch (Data.Operator) {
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
    outputTemplateParameters(Data.Info, OB, Flags);
}

inline void output(LocalStaticGuardIdentifierNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.IsThread)
        OB << "`local static thread guard'";
    else
        OB << "`local static guard'";
    if (Data.ScopeIndex > 0)
        OB << "{" << Data.ScopeIndex << "}";
}

inline void output(ConversionOperatorIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "operator";
    outputTemplateParameters(Data.Info, OB, Flags);
    OB << " ";
    output(*Data.TargetType, OB, Flags);
}

inline void output(StructorIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.IsDestructor)
        OB << "~";
    output(*Data.Class, OB, Flags);
    outputTemplateParameters(Data.Info, OB, Flags);
}

inline void output(LiteralOperatorIdentifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "operator \"\"" << Data.Name;
    outputTemplateParameters(Data.Info, OB, Flags);
}

inline void outputPre(FunctionSignatureNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(Flags & OF_NoAccessSpecifier)) {
        if (Data.FunctionClass & FC_Public)
            OB << "public: ";
        if (Data.FunctionClass & FC_Protected)
            OB << "protected: ";
        if (Data.FunctionClass & FC_Private)
            OB << "private: ";
    }

    if (!(Flags & OF_NoMemberType)) {
        if (!(Data.FunctionClass & FC_Global)) {
            if (Data.FunctionClass & FC_Static)
                OB << "static ";
        }
        if (Data.FunctionClass & FC_Virtual)
            OB << "virtual ";

        if (Data.FunctionClass & FC_ExternC)
            OB << "extern \"C\" ";
    }

    if (!(Flags & OF_NoReturnType) && Data.ReturnType) {
        outputPre(*Data.ReturnType, OB, Flags);
        OB << " ";
    }

    if (!(Flags & OF_NoCallingConvention))
        outputCallingConvention(OB, Data.CallConvention);
}

inline void outputPost(FunctionSignatureNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(Data.FunctionClass & FC_NoParameterList)) {
        OB << "(";
        if (Data.Params)
            output(*Data.Params, OB, Flags);
        else if (!(Flags & OF_NoVoidParameter))
            OB << "void";

        if (Data.IsVariadic) {
            if (OB.back() != '(')
                OB << ", ";
            OB << "...";
        }
        OB << ")";
    }

    if (Data.Spec.Quals & Q_Const)
        OB << " const";
    if (Data.Spec.Quals & Q_Volatile)
        OB << " volatile";
    if (Data.Spec.Quals & Q_Restrict)
        OB << " __restrict";
    if (Data.Spec.Quals & Q_Unaligned)
        OB << " __unaligned";

    if (Data.IsNoexcept)
        OB << " noexcept";

    if (Data.RefQualifier == FunctionRefQualifier::Reference)
        OB << " &";
    else if (Data.RefQualifier == FunctionRefQualifier::RValueReference)
        OB << " &&";

    if (!(Flags & OF_NoReturnType) && Data.ReturnType)
        outputPost(*Data.ReturnType, OB, Flags);
}

inline void outputPre(ThunkSignatureNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "[thunk]: ";

    outputPre(Data.Signature, OB, Flags);
}

inline void outputPost(ThunkSignatureNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.Signature.FunctionClass & FC_StaticThisAdjust) {
        OB << "`adjustor{" << Data.ThisAdjust.StaticOffset << "}'";
    }
    else if (Data.Signature.FunctionClass & FC_VirtualThisAdjust) {
        if (Data.Signature.FunctionClass & FC_VirtualThisAdjustEx) {
            OB << "`vtordispex{" << Data.ThisAdjust.VBPtrOffset << ", " << Data.ThisAdjust.VBOffsetOffset << ", "
               << Data.ThisAdjust.VtordispOffset << ", " << Data.ThisAdjust.StaticOffset << "}'";
        }
        else {
            OB << "`vtordisp{" << Data.ThisAdjust.VtordispOffset << ", " << Data.ThisAdjust.StaticOffset << "}'";
        }
    }

    outputPost(Data.Signature, OB, Flags);
}

inline void outputPre(PointerTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.Pointee->kind() == NodeKind::FunctionSignature) {
        // If this is a pointer to a function, don't output the calling convention.
        // It needs to go inside the parentheses.
        outputPre(*Data.Pointee, OB, OF_NoCallingConvention);
    }
    else
        outputPre(*Data.Pointee, OB, Flags);

    outputSpaceIfNecessary(OB);

    if (Data.Spec.Quals & Q_Unaligned)
        OB << "__unaligned ";

    if (Data.Pointee->kind() == NodeKind::ArrayType) {
        OB << "(";
    }
    else if (Data.Pointee->kind() == NodeKind::FunctionSignature) {
        OB << "(";
        outputCallingConvention(OB, Data.Pointee->as<FunctionSignatureNode>().CallConvention);
        OB << " ";
    }

    if (Data.ClassParent) {
        output(*Data.ClassParent, OB, Flags);
        OB << "::";
    }

    switch (Data.Affinity) {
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
        OB.fail();
        return;
    }
    outputQualifiers(OB, Data.Spec.Quals, false, false);

    if (Data.PointerAuthQualifier)
        output(*Data.PointerAuthQualifier, OB, Flags);
}

inline void outputPost(PointerTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (Data.Pointee->kind() == NodeKind::ArrayType || Data.Pointee->kind() == NodeKind::FunctionSignature)
        OB << ")";

    outputPost(*Data.Pointee, OB, Flags);
}

inline void outputPre(TagTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(Flags & OF_NoTagSpecifier)) {
        switch (Data.Tag) {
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
    output(*Data.QualifiedName, OB, Flags);
    outputQualifiers(OB, Data.Spec.Quals, true, false);
}

inline void outputPost(TagTypeNode const&, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
}

inline void outputPre(ArrayTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    outputPre(*Data.ElementType, OB, Flags);
    outputQualifiers(OB, Data.Spec.Quals, true, false);
}

inline void outputOneDimension(OutputBuffer& OB, OutputFlags Flags, Node* N) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    if (!(N->kind() == NodeKind::IntegerLiteral)) {
        OB.fail();
        return;
    }

    if (N->as<IntegerLiteralNode>().Value != 0)
        output(*N, OB, Flags);
}

inline void outputDimensionsImpl(ArrayTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    auto const& Dimensions = Data.Dimensions->as<NodeArrayNode>().Nodes;
    for (size_t I = 0; I < Dimensions.size(); ++I) {
        if (I != 0)
            OB << "][";
        outputOneDimension(OB, Flags, Dimensions[I]);
    }
}

inline void outputPost(ArrayTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "[";
    outputDimensionsImpl(Data, OB, Flags);
    OB << "]";

    outputPost(*Data.ElementType, OB, Flags);
}

inline void output(Md5SymbolNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(*Data.Info.Name, OB, Flags);
}

inline void output(FunctionSymbolNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    outputPre(*Data.Signature, OB, Flags);
    outputSpaceIfNecessary(OB);
    output(*Data.Info.Name, OB, Flags);
    outputPost(*Data.Signature, OB, Flags);
}

inline void output(PointerAuthQualifierNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "__ptrauth(";
    output(*Data.Components, OB, Flags);
    OB << ")";
}

inline void output(VariableSymbolNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    const char* AccessSpec = nullptr;
    bool IsStatic = true;
    switch (Data.SC) {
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

    if (!(Flags & OF_NoVariableType) && Data.Type)
        outputPre(*Data.Type, OB, Flags);
    if (!Data.DecorativeName || !(Flags & OF_NoDecorativeRTTITypeDescriptor)) {
        outputSpaceIfNecessary(OB);
        output(*Data.Info.Name, OB, Flags);
    }
    if (!(Flags & OF_NoVariableType) && Data.Type)
        outputPost(*Data.Type, OB, Flags);
}

inline void outputPre(CustomTypeNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(*Data.Identifier, OB, Flags);
}

inline void outputPost(CustomTypeNode const&, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
}

inline void output(QualifiedNameNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(Data.Components->as<NodeArrayNode>(), OB, Flags, "::");
}

inline void output(RttiBaseClassDescriptorNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "`RTTI Base Class Descriptor at (";
    OB << Data.NVOffset << ", " << Data.VBPtrOffset << ", " << Data.VBTableOffset << ", " << Data.Flags;
    OB << ")'";
}

inline void output(LocalStaticGuardVariableNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    output(*Data.Info.Name, OB, Flags);
}

inline void output(VcallThunkIdentifierNode const& Data, OutputBuffer& OB, OutputFlags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    OB << "`vcall'{" << Data.OffsetInVTable << ", {flat}}";
}

inline void output(SpecialTableSymbolNode const& Data, OutputBuffer& OB, OutputFlags Flags) {
    OutputBuffer::Scope Scope(OB);
    if (!Scope)
        return;
    outputQualifiers(OB, Data.Quals, false, true);
    output(*Data.Info.Name, OB, Flags);
    if (Data.TargetNames) {
        OB << "{for `";
        output(Data.TargetNames->as<NodeArrayNode>(), OB, Flags, "'s `");
        OB << "'}";
    }
}

inline void outputPre(Node const& N, OutputBuffer& OB, OutputFlags Flags) {
    switch (N.kind()) {
    case NodeKind::PrimitiveType:
        return outputPre(N.as<PrimitiveTypeNode>(), OB, Flags);
    case NodeKind::FunctionSignature:
        return outputPre(N.as<FunctionSignatureNode>(), OB, Flags);
    case NodeKind::ThunkSignature:
        return outputPre(N.as<ThunkSignatureNode>(), OB, Flags);
    case NodeKind::PointerType:
        return outputPre(N.as<PointerTypeNode>(), OB, Flags);
    case NodeKind::TagType:
        return outputPre(N.as<TagTypeNode>(), OB, Flags);
    case NodeKind::ArrayType:
        return outputPre(N.as<ArrayTypeNode>(), OB, Flags);
    case NodeKind::Custom:
        return outputPre(N.as<CustomTypeNode>(), OB, Flags);
    case NodeKind::VcallThunkIdentifier:
    case NodeKind::DynamicStructorIdentifier:
    case NodeKind::NamedIdentifier:
    case NodeKind::IntrinsicFunctionIdentifier:
    case NodeKind::LiteralOperatorIdentifier:
    case NodeKind::LocalStaticGuardIdentifier:
    case NodeKind::ConversionOperatorIdentifier:
    case NodeKind::StructorIdentifier:
    case NodeKind::NodeArray:
    case NodeKind::QualifiedName:
    case NodeKind::TemplateParameterReference:
    case NodeKind::IntegerLiteral:
    case NodeKind::RttiBaseClassDescriptor:
    case NodeKind::SpecialTableSymbol:
    case NodeKind::LocalStaticGuardVariable:
    case NodeKind::EncodedStringLiteral:
    case NodeKind::VariableSymbol:
    case NodeKind::FunctionSymbol:
    case NodeKind::PointerAuthQualifier:
    case NodeKind::Md5Symbol:
        OB.fail();
        return;
    }
}

inline void outputPost(Node const& N, OutputBuffer& OB, OutputFlags Flags) {
    switch (N.kind()) {
    case NodeKind::PrimitiveType:
        return outputPost(N.as<PrimitiveTypeNode>(), OB, Flags);
    case NodeKind::FunctionSignature:
        return outputPost(N.as<FunctionSignatureNode>(), OB, Flags);
    case NodeKind::ThunkSignature:
        return outputPost(N.as<ThunkSignatureNode>(), OB, Flags);
    case NodeKind::PointerType:
        return outputPost(N.as<PointerTypeNode>(), OB, Flags);
    case NodeKind::TagType:
        return outputPost(N.as<TagTypeNode>(), OB, Flags);
    case NodeKind::ArrayType:
        return outputPost(N.as<ArrayTypeNode>(), OB, Flags);
    case NodeKind::Custom:
        return outputPost(N.as<CustomTypeNode>(), OB, Flags);
    case NodeKind::VcallThunkIdentifier:
    case NodeKind::DynamicStructorIdentifier:
    case NodeKind::NamedIdentifier:
    case NodeKind::IntrinsicFunctionIdentifier:
    case NodeKind::LiteralOperatorIdentifier:
    case NodeKind::LocalStaticGuardIdentifier:
    case NodeKind::ConversionOperatorIdentifier:
    case NodeKind::StructorIdentifier:
    case NodeKind::NodeArray:
    case NodeKind::QualifiedName:
    case NodeKind::TemplateParameterReference:
    case NodeKind::IntegerLiteral:
    case NodeKind::RttiBaseClassDescriptor:
    case NodeKind::SpecialTableSymbol:
    case NodeKind::LocalStaticGuardVariable:
    case NodeKind::EncodedStringLiteral:
    case NodeKind::VariableSymbol:
    case NodeKind::FunctionSymbol:
    case NodeKind::PointerAuthQualifier:
    case NodeKind::Md5Symbol:
        OB.fail();
        return;
    }
}

inline void output(Node const& N, OutputBuffer& OB, OutputFlags Flags) {
    switch (N.kind()) {
    case NodeKind::VcallThunkIdentifier:
        return output(N.as<VcallThunkIdentifierNode>(), OB, Flags);
    case NodeKind::DynamicStructorIdentifier:
        return output(N.as<DynamicStructorIdentifierNode>(), OB, Flags);
    case NodeKind::NamedIdentifier:
        return output(N.as<NamedIdentifierNode>(), OB, Flags);
    case NodeKind::IntrinsicFunctionIdentifier:
        return output(N.as<IntrinsicFunctionIdentifierNode>(), OB, Flags);
    case NodeKind::LiteralOperatorIdentifier:
        return output(N.as<LiteralOperatorIdentifierNode>(), OB, Flags);
    case NodeKind::LocalStaticGuardIdentifier:
        return output(N.as<LocalStaticGuardIdentifierNode>(), OB, Flags);
    case NodeKind::ConversionOperatorIdentifier:
        return output(N.as<ConversionOperatorIdentifierNode>(), OB, Flags);
    case NodeKind::StructorIdentifier:
        return output(N.as<StructorIdentifierNode>(), OB, Flags);
    case NodeKind::NodeArray:
        return output(N.as<NodeArrayNode>(), OB, Flags);
    case NodeKind::QualifiedName:
        return output(N.as<QualifiedNameNode>(), OB, Flags);
    case NodeKind::TemplateParameterReference:
        return output(N.as<TemplateParameterReferenceNode>(), OB, Flags);
    case NodeKind::IntegerLiteral:
        return output(N.as<IntegerLiteralNode>(), OB, Flags);
    case NodeKind::RttiBaseClassDescriptor:
        return output(N.as<RttiBaseClassDescriptorNode>(), OB, Flags);
    case NodeKind::SpecialTableSymbol:
        return output(N.as<SpecialTableSymbolNode>(), OB, Flags);
    case NodeKind::LocalStaticGuardVariable:
        return output(N.as<LocalStaticGuardVariableNode>(), OB, Flags);
    case NodeKind::EncodedStringLiteral:
        return output(N.as<EncodedStringLiteralNode>(), OB, Flags);
    case NodeKind::VariableSymbol:
        return output(N.as<VariableSymbolNode>(), OB, Flags);
    case NodeKind::FunctionSymbol:
        return output(N.as<FunctionSymbolNode>(), OB, Flags);
    case NodeKind::PointerAuthQualifier:
        return output(N.as<PointerAuthQualifierNode>(), OB, Flags);
    case NodeKind::Md5Symbol:
        return output(N.as<Md5SymbolNode>(), OB, Flags);
    case NodeKind::PrimitiveType:
    case NodeKind::FunctionSignature:
    case NodeKind::ThunkSignature:
    case NodeKind::PointerType:
    case NodeKind::TagType:
    case NodeKind::ArrayType:
    case NodeKind::Custom: {
        OutputBuffer::Scope Scope{OB};
        if (!Scope)
            return;
        outputPre(N, OB, Flags);
        outputPost(N, OB, Flags);
        return;
    }
    }
}
} // namespace cxxdemangle::detail::msvc
