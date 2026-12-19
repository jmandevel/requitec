#include <rq/context.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallPtrSet.h>

#include <tuple>

namespace rq {

[[nodiscard]] bool Generator::resolveTree(rq::SymbolTable &host,
                                          rq::Expression &expression) {
  RQ_ASSERT(expression.getIsGenerated(), "not generated");
  using K = rq::Keyword;
  switch (expression.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

  // LITERALS
  case K::INTEGER_LITERAL:
    return true;
  case K::FLOAT_LITERAL:
    return true;
  case K::STRING_LITERAL:
    return true;
  case K::CODEUNIT_LITERAL:
    return true;
  case K::IDENTIFIER_LITERAL:
    return this->resolveIdentifierLiteral(host, expression);
  case K::REFLECT_LITERAL:
    RQ_UNREACHABLE();
  case K::STORAGE_LITERAL:
    RQ_UNREACHABLE();
  case K::TEMPORARY_LITERAL:
    RQ_UNREACHABLE();

  // ERRORS
  case K::ERROR:
    RQ_UNREACHABLE();

  // SITUATIONAL
  case K::PARENTHESIS_GROUP:
    RQ_UNREACHABLE();
  case K::EQUAL_OPERATOR:
    RQ_UNREACHABLE();
  case K::TRAIN:
    RQ_UNREACHABLE();

  // LOGICAL
  case K::LOGICAL_AND:
    [[fallthrough]];
  case K::LOGICAL_OR:
    [[fallthrough]];
  case K::LOGICAL_COMPLEMENT:
    [[fallthrough]];

  // COMPARISON
  case K::GREATER:
    [[fallthrough]];
  case K::GREATER_EQUAL:
    [[fallthrough]];
  case K::LESS:
    [[fallthrough]];
  case K::LESS_EQUAL:
    [[fallthrough]];
  case K::EQUAL:
    [[fallthrough]];
  case K::NOT_EQUAL:
    return this->resolveBranches(host, expression);

  // APPLY
  case K::EXTEND:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_EXTENSION_TYPE:
    return this->resolveExtension(host, expression);
  case K::INSTANTIATE_CONFORMITY:
    return this->resolveConformity(host, expression);
  case K::INSTANTIATE_REALIZATION:
    return this->resolveRealization(host, expression);
  case K::BINDING:
    RQ_UNREACHABLE();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    RQ_UNREACHABLE();
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    return this->resolveModifierAttachment(host, expression);
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return this->resolveQualifierAttachment(host, expression);
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF:
    return this->resolveAsIdentifier(host, expression);

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return this->resolveBranches(host, expression);
  case K::INSTANTIATE_JUXT:
    return this->resolveBranches(host, expression);
  case K::INSTANTIATE_JUXT_TYPE:
    return this->resolveJuxtType(host, expression);
  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::INSTANTIATE_TRIP:
    return this->resolveBranches(host, expression);
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    return this->resolveBranches(host, expression);

  // ARITHMETIC
  case K::ADD:
    [[fallthrough]];
  case K::SUBTRACT:
    [[fallthrough]];
  case K::MULTIPLY:
    [[fallthrough]];
  case K::DIVIDE:
    [[fallthrough]];
  case K::MODULUS:
    [[fallthrough]];
  case K::WRAPPING_ADD:
    [[fallthrough]];
  case K::WRAPPING_SUBTRACT:
    [[fallthrough]];
  case K::WRAPPING_MULTIPLY:
    [[fallthrough]];
  case K::SATURATING_ADD:
    [[fallthrough]];
  case K::SATURATING_SUBTRACT:
    [[fallthrough]];
  case K::SATURATING_MULTIPLY:
    [[fallthrough]];
  case K::NEGATE:
    return this->resolveBranches(host, expression);

  // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    return this->resolveBranches(host, expression);
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    return this->resolveBranches(host, expression);
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    return this->resolveBranches(host, expression);
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    return this->resolveBranches(host, expression);
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    return this->resolveBranches(host, expression);

  // BITWISE
  case K::BITWISE_OR:
    [[fallthrough]];
  case K::BITWISE_AND:
    [[fallthrough]];
  case K::BITWISE_XOR:
    [[fallthrough]];
  case K::BITWISE_COMPLEMENT:
    [[fallthrough]];
  case K::BITWISE_SHIFT_LEFT:
    [[fallthrough]];
  case K::BITWISE_SHIFT_RIGHT:
    [[fallthrough]];
  case K::BITWISE_ROTATE_LEFT:
    [[fallthrough]];
  case K::BITWISE_ROTATE_RIGHT:
    return this->resolveBranches(host, expression);

  // MEMORY
  case K::ASSIGN:
    RQ_UNREACHABLE();
  case K::INDETERMINATE_ASSIGN:
    RQ_UNREACHABLE();
  case K::SPLIT:
    RQ_UNREACHABLE();
  case K::RVALUE_LABEL:
    RQ_UNREACHABLE();
  case K::CONTENT:
    RQ_UNREACHABLE();
  case K::CONTENT_OF:
    return this->resolveBranches(host, expression);
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    return this->resolveBranches(host, expression);
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    return this->resolveBranches(host, expression);
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    return this->resolveBranches(host, expression);
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    return this->resolveBranches(host, expression);
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    return this->resolveBranches(host, expression);
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    return this->resolveBranches(host, expression);
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    return this->resolveBranches(host, expression);
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_UNREACHABLE();
  case K::CALL:
    return this->resolveCall(host, expression);
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    return this->resolveBranches(host, expression);
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    return this->resolveBranches(host, expression);
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    return this->resolveBranches(host, expression);
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    return this->resolveBranches(host, expression);
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    return this->resolveBranches(host, expression);
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    return this->resolveBranches(host, expression);
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    return this->resolveBranches(host, expression);
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    return this->resolveBranches(host, expression);

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    return this->resolveBranches(host, expression);
  case K::INSTANTIATE_ARRAY: {
    rq::Array &array = this->getContext().acquireArray();
    rq::ignore_nullptr = expression.resolveReflection(array);
    return true;
  }
  case K::INSTANTIATE_REF: {
    rq::Ref &ref = this->getContext().acquireRef();
    rq::ignore_nullptr = expression.resolveReflection(ref);
    return true;
  }
  case K::INSTANTIATE_PTR: {
    rq::Ptr &ptr = this->getContext().acquirePtr();
    rq::ignore_nullptr = expression.resolveReflection(ptr);
    return true;
  }
  case K::INSTANTIATE_SLICE: {
    rq::Slice &slice = this->getContext().acquireSlice();
    rq::ignore_nullptr = expression.resolveReflection(slice);
    return true;
  }
  case K::INSTANTIATE_SPLIT: {
    rq::Split &split = this->getContext().acquireSplit();
    rq::ignore_nullptr = expression.resolveReflection(split);
    return true;
  }
  case K::INSTANTIATE_GENERIC: {
    rq::Generic &generic = this->getContext().acquireGeneric();
    rq::ignore_nullptr = expression.resolveReflection(generic);
    return true;
  }
  case K::INSTANTIATE_COMPOSITION: {
    rq::Composition &composition = this->getContext().acquireComposition();
    rq::ignore_nullptr = expression.resolveReflection(composition);
    return true;
  }
  case K::INSTANTIATE_ADAPTION: {
    rq::Adaption &adaption = this->getContext().acquireAdaption();
    rq::ignore_nullptr = expression.resolveReflection(adaption);
    return true;
  }

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return this->resolveBranches(host, expression);
  case K::NAMED_ELEMENT:
    return this->resolveBranches(host, expression);
  case K::INSTANTIATE_LAYOUT:
    return this->instantiateLayout(host, expression);
  case K::SPECIALIZE:
    return this->instantiateSpecialize(host, expression);

  // PROCS
  case K::NAMED_ARGUMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SIGNATURE:
    return this->resolveSignature(host, expression);
  case K::INSTANTIATE_PLACEMENT:
    return this->resolvePlacement(host, expression);
  case K::INSTANTIATE_PARAMETER:
    RQ_UNREACHABLE();
  case K::DEFAULT_VALUE_PARAMETER:
    RQ_UNREACHABLE();
  case K::PROC:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPLEMENT_PROC:
    return this->resolveProc(host, expression);
  case K::USE_PROC:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR:
    RQ_UNREACHABLE();
  case K::LAYOUT_CONSTRUCTOR:
    RQ_UNREACHABLE();

  // CONTROL FLOW
  case K::RETURN:
    RQ_UNREACHABLE();

  // DECLARED TYPES
  case K::CLASS:
    RQ_UNREACHABLE();
  case K::ENUM:
    RQ_UNREACHABLE();
  case K::INTERFACE:
    RQ_UNREACHABLE();
  case K::ADAPTER:
    RQ_UNREACHABLE();
  case K::VARIANT:
    RQ_UNREACHABLE();

  // VALUES
  case K::ARRAY:
    return this->resolveBranches(host, expression);
  case K::TRUE:
    return true;
  case K::FALSE:
    return true;
  case K::CALLSITE:
    return true;

  // BUILTIN TYPES
  case K::INTEGER_LITERAL_TYPE: {
    rq::IntegerLiteralType &type =
        this->getContext().acquireIntegerLiteralType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::FLOAT_LITERAL_TYPE: {
    rq::FloatLiteralType &type = this->getContext().acquireFloatLiteralType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::STRING_LITERAL_TYPE: {
    rq::StringLiteralType &type = this->getContext().acquireStringLiteralType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::CODEUNIT_LITERAL_TYPE: {
    rq::CodeunitLiteralType &type =
        this->getContext().acquireCodeunitLiteralType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::UNKNOWN: {
    rq::UnknownType &type = this->getContext().acquireUnknownType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::INFERENCE: {
    rq::InferenceType &type = this->getContext().acquireInferenceType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::EXPRESSION: {
    rq::ExpressionType &type = this->getContext().acquireExpressionType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::EXPRESSION_RANGE_TYPE: {
    rq::ExpressionRangeType &type =
        this->getContext().acquireExpressionRangeType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::SYMBOL_RANGE_TYPE: {
    rq::SymbolRangeType &type = this->getContext().acquireSymbolRangeType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::VOID: {
    rq::VoidType &type = this->getContext().acquireVoidType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::NO_RETURN: {
    rq::NoReturnType &type = this->getContext().acquireNoReturnType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BOOL: {
    rq::BooleanType &type = this->getContext().acquireBooleanType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::HALF: {
    rq::HalfType &type = this->getContext().acquireHalfType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::SINGLE: {
    rq::SingleType &type = this->getContext().acquireSingleType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::DOUBLE: {
    rq::DoubleType &type = this->getContext().acquireDoubleType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::QUADRUPLE: {
    rq::QuadrupleType &type = this->getContext().acquireQuadrupleType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BINARY16: {
    rq::Binary16Type &type = this->getContext().acquireBinary16Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BINARY32: {
    rq::Binary32Type &type = this->getContext().acquireBinary32Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BINARY64: {
    rq::Binary64Type &type = this->getContext().acquireBinary64Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BINARY128: {
    rq::Binary128Type &type = this->getContext().acquireBinary128Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::BFLOAT16: {
    rq::BFloat16Type &type = this->getContext().acquireBFloat16Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::SINT: {
    rq::SIntType &type = this->getContext().acquireSIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::UINT: {
    rq::UIntType &type = this->getContext().acquireUIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::FSINT: {
    rq::FittingFSIntType &type = this->getContext().acquireFittingFSIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::FUINT: {
    rq::FittingFUIntType &type = this->getContext().acquireFittingFUIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::LSINT: {
    rq::FittingLSIntType &type = this->getContext().acquireFittingLSIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::LUINT: {
    rq::FittingLUIntType &type = this->getContext().acquireFittingLUIntType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::SSIZE: {
    rq::SSizeType &type = this->getContext().acquireSSizeType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::USIZE: {
    rq::USizeType &type = this->getContext().acquireUSizeType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::SINDEX: {
    rq::SIndexType &type = this->getContext().acquireSIndexType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::UINDEX: {
    rq::UIndexType &type = this->getContext().acquireUIndexType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::CHAR: {
    rq::CharType &type = this->getContext().acquireCharType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::ASCII: {
    rq::AsciiType &type = this->getContext().acquireAsciiType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::UTF8: {
    rq::Utf8Type &type = this->getContext().acquireUtf8Type();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE: {
    rq::VariadicArgumentsType &type =
        this->getContext().acquireVariadicArgumentsType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::FIRST_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    return this->resolveBranches(host, expression);
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    return this->resolveBranches(host, expression);

  // SCOPES
  case K::IF:
    RQ_UNREACHABLE();
  case K::ELSE_IF:
    RQ_UNREACHABLE();
  case K::ELSE:
    RQ_UNREACHABLE();
  case K::SWITCH:
    RQ_UNREACHABLE();
  case K::CASE:
    RQ_UNREACHABLE();
  case K::MATCH:
    RQ_UNREACHABLE()
  case K::ARM:
    RQ_UNREACHABLE();
  case K::TRY:
    RQ_UNREACHABLE();
  case K::CATCH:
    RQ_UNREACHABLE();
  case K::FOR:
    RQ_UNREACHABLE();
  case K::WHILE:
    RQ_UNREACHABLE();
  case K::SCOPE:
    RQ_TODO_IMPLEMENTATION();
  case K::FOLD:
    RQ_UNREACHABLE();
  case K::CHECK_GLOBAL:
    return true;
  case K::CHECK_FRAME:
    return true;
  case K::VALIDATE:
    return true;
  case K::BREAK:
    RQ_UNREACHABLE();
  case K::BREAK_OF:
    return this->resolveBranches(host, expression);
  case K::CONTINUE:
    RQ_UNREACHABLE();
  case K::CONTINUE_OF:
    return this->resolveBranches(host, expression);

  // RANGES
  case K::INSTANTIATE_SEQUENCE_TYPE:
    return this->resolveSequenceType(host, expression);
  case K::WHILST_TYPE: {
    rq::WhilstType &type = this->getContext().acquireWhilstType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::DO_TYPE: {
    rq::DoType &type = this->getContext().acquireDoType();
    rq::ignore_nullptr = expression.resolveReflection(type);
    return true;
  }
  case K::INSTANTIATE_SEQUENCE:
    return this->resolveSequence(host, expression);
  case K::SEQUENCE_CONDITION_LESS:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONDITION_GREATER:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONDITION_LESS_EQUAL:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONDITION_GREATER_EQUAL:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONDITION_EQUAL:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONDITION_NOT_EQUAL:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_ADD:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_SUBTRACT:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_MULTIPLY:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_DIVIDE:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_MODULUS:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_WRAPPING_ADD:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_WRAPPING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_WRAPPING_MULTIPLY:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_SATURATING_ADD:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_SATURATING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::SEQUENCE_STEP_SATURATING_MULTIPLY:
    RQ_UNREACHABLE();

  // ENTITY GRAPH
  case K::IMPORT:
    RQ_UNREACHABLE();
  case K::IMPORT_OF:
    return this->resolveImport(host, expression);
  case K::NAMESPACE:
    RQ_UNREACHABLE();
  case K::C: {
    rq::CTable &c = this->getContext().acquireCTable();
    rq::ignore_nullptr = expression.resolveReflection(c);
    return true;
  }

  // HINTS
  case K::DEV_PRINT:
    RQ_UNREACHABLE();
  case K::DEBUG_BREAK:
    RQ_UNREACHABLE();
  case K::ABORT:
    RQ_UNREACHABLE();
  case K::ASSERT:
    RQ_UNREACHABLE();
  case K::UNREACHABLE:
    RQ_UNREACHABLE();
  case K::ASSUME:
    RQ_UNREACHABLE();

  // MODIFIERS
  case K::NO_MODIFIER: {
    rq::NoModifier &modifier = this->getContext().acquireNoModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::ANCHOR: {
    rq::AnchorModifier &modifier = this->getContext().acquireAnchorModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::INITS: {
    rq::InitsModifier &modifier = this->getContext().acquireInitsModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::RESIDENT: {
    rq::ResidentModifier &modifier =
        this->getContext().acquireResidentModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::FLANK: {
    rq::FlankModifier &modifier = this->getContext().acquireFlankModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::TRANSPARENT: {
    rq::TransparentModifier &modifier =
        this->getContext().acquireTransparentModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::OPAQUE: {
    rq::OpaqueModifier &modifier = this->getContext().acquireOpaqueModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PRIVATE: {
    rq::PrivateModifier &modifier = this->getContext().acquirePrivateModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PUBLIC: {
    rq::PublicModifier &modifier = this->getContext().acquirePublicModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::INTERNAL: {
    rq::InternalModifier &modifier =
        this->getContext().acquireInternalModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::EXPORT: {
    rq::ExportModifier &modifier = this->getContext().acquireExportModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::MUTABLE: {
    rq::MutableModifier &modifier = this->getContext().acquireMutableModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PARTIALLY_MUTABLE: {
    rq::PartiallyMutableModifier &modifier =
        this->getContext().acquirePartiallyMutableModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::CONSTANT: {
    rq::ConstantModifier &modifier =
        this->getContext().acquireConstantModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::EAGER: {
    rq::EagerModifier &modifier = this->getContext().acquireEagerModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::LAZY: {
    rq::LazyModifier &modifier = this->getContext().acquireLazyModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::POST: {
    rq::PostModifier &modifier = this->getContext().acquirePostModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PRE: {
    rq::PreModifier &modifier = this->getContext().acquirePreModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::ALIAS: {
    rq::AliasModifier &modifier = this->getContext().acquireAliasModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::ENUMERATOR: {
    rq::EnumeratorModifier &modifier =
        this->getContext().acquireEnumeratorModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::CONCEPT: {
    rq::ConceptModifier &modifier = this->getContext().acquireConceptModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::RUNTIME: {
    rq::RuntimeModifier &modifier = this->getContext().acquireRuntimeModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::COMTIME: {
    rq::ComtimeModifier &modifier = this->getContext().acquireComtimeModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::ANYTIME: {
    rq::AnytimeModifier &modifier = this->getContext().acquireAnytimeModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PRESET: {
    rq::PresetModifier &modifier = this->getContext().acquirePresetModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::SINGLETON: {
    rq::SingletonModifier &modifier =
        this->getContext().acquireSingletonModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::CAPTURE: {
    rq::CaptureModifier &modifier = this->getContext().acquireCaptureModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::LINKED: {
    rq::LinkedModifier &modifier = this->getContext().acquireLinkedModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::INLINE: {
    rq::InlineModifier &modifier = this->getContext().acquireInlineModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PURE: {
    rq::PureModifier &modifier = this->getContext().acquirePureModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::IMPURE: {
    rq::ImpureModifier &modifier = this->getContext().acquireImpureModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::STANDARD_MANGLE: {
    rq::StandardMangleModifier &modifier =
        this->getContext().acquireStandardMangleModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::MANGLE: {
    rq::MangleModifier &modifier = this->getContext().acquireMangleModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PAD: {
    rq::PadModifier &modifier = this->getContext().acquirePadModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::PACK: {
    rq::PackModifier &modifier = this->getContext().acquirePackModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::EQUIVOCAL: {
    rq::EquivocalModifier &modifier =
        this->getContext().acquireEquivocalModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::LIKELY: {
    rq::LikelyModifier &modifier = this->getContext().acquireLikelyModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::UNLIKELY: {
    rq::UnlikelyModifier &modifier =
        this->getContext().acquireUnlikelyModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::SUPPORTED: {
    rq::SupportedModifier &modifier =
        this->getContext().acquireSupportedModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::DEPRECIATED: {
    rq::DepreciatedModifier &modifier =
        this->getContext().acquireDepreciatedModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::EXPERIMENTAL: {
    rq::ExperimentalModifier &modifier =
        this->getContext().acquireExperimentalModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::MOVEABLE: {
    rq::MovableModifier &modifier = this->getContext().acquireMovableModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::COPYABLE: {
    rq::CopyableModifier &modifier =
        this->getContext().acquireCopyableModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::INVARIADIC: {
    rq::InvariadicModifier &modifier =
        this->getContext().acquireInvariadicModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::VARIADIC: {
    rq::VariadicModifier &modifier =
        this->getContext().acquireVariadicModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::POLYADIC: {
    rq::PolyadicModifier &modifier =
        this->getContext().acquirePolyadicModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::BEST_LOCATION: {
    rq::BestLocationModifier &modifier =
        this->getContext().acquireBestLocationModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::LOCATION: {
    rq::LocationModifier &modifier =
        this->getContext().acquireLocationModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::TEMPLATE: {
    rq::TemplateModifier &modifier =
        this->getContext().acquireTemplateModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::OVERLOAD: {
    rq::OverloadModifier &modifier =
        this->getContext().acquireOverloadModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::CONSTRAINT: {
    rq::ConstraintModifier &modifier =
        this->getContext().acquireConstraintModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::MANUAL: {
    rq::ManualModifier &modifier = this->getContext().acquireManualModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::AUTO: {
    rq::AutoModifier &modifier = this->getContext().acquireAutoModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::DIRECT: {
    rq::DirectModifier &modifier = this->getContext().acquireDirectModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::VIRTUAL: {
    rq::VirtualModifier &modifier = this->getContext().acquireVirtualModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::REQUIRE: {
    rq::RequireModifier &modifier = this->getContext().acquireRequireModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }
  case K::ENSURE: {
    rq::EnsureModifier &modifier = this->getContext().acquireEnsureModifier();
    rq::ignore_nullptr = expression.resolveReflection(modifier);
    return true;
  }

  // QUALIFIERS
  case K::NO_MUT: {
    rq::NoMutQualifier &qualifier = this->getContext().acquireNoMutQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::PARTIAL_MUT: {
    rq::PartialMutQualifier &qualifier =
        this->getContext().acquirePartialMutQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::MUT: {
    rq::MutQualifier &qualifier = this->getContext().acquireMutQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_VOLATILE: {
    rq::NoVolatileQualifier &qualifier =
        this->getContext().acquireNoVolatileQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::VOLATILE: {
    rq::VolatileQualifier &qualifier =
        this->getContext().acquireVolatileQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_ATOMIC: {
    rq::NoAtomicQualifier &qualifier =
        this->getContext().acquireNoAtomicQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::ATOMIC: {
    rq::AtomicQualifier &qualifier =
        this->getContext().acquireAtomicQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_NULL_TERMINATE: {
    rq::NoNullTerminateQualifier &qualifier =
        this->getContext().acquireNoNullTerminateQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NULL_TERMINATE: {
    rq::NullTerminateQualifier &qualifier =
        this->getContext().acquireNullTerminateQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_MARGIN: {
    rq::NoMarginQualifier &qualifier =
        this->getContext().acquireNoMarginQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::MARGIN: {
    rq::MarginQualifier &qualifier =
        this->getContext().acquireMarginQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_THROWS: {
    rq::NoThrowsQualifier &qualifier =
        this->getContext().acquireNoThrowsQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::THROWS: {
    rq::ThrowsQualifier &qualifier =
        this->getContext().acquireThrowsQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::NO_UNINIT: {
    rq::NoUninitQualifier &qualifier =
        this->getContext().acquireNoUninitQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }
  case K::UNINIT: {
    rq::UninitQualifier &qualifier =
        this->getContext().acquireUninitQualifier();
    rq::ignore_nullptr = expression.resolveReflection(qualifier);
    return true;
  }

  // REFLECTIONS
  case K::MODULE:
    RQ_UNREACHABLE();
  case K::MODULE_OF:
    return this->resolveModuleOf(host, expression);
  case K::MEMBER_OF:
    return this->resolveMemberOf(host, expression);
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF:
    return this->resolveBranches(host, expression);
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    return this->resolveBranches(host, expression);
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    return this->resolveBranches(host, expression);
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    return this->resolveBranches(host, expression);
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    return this->resolveBranches(host, expression);
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    return this->resolveBranches(host, expression);
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    return this->resolveBranches(host, expression);
  case K::LINE:
    return true;
  case K::LINE_OF:
    return this->resolveBranches(host, expression);
  case K::COLUMN:
    return true;
  case K::COLUMN_OF:
    return this->resolveBranches(host, expression);
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    return this->resolveBranches(host, expression);
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    return this->resolveBranches(host, expression);
  case K::TYPE:
    RQ_UNREACHABLE();
  case K::TYPE_OF:
    return this->resolveBranches(host, expression);
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    return this->resolveBranches(host, expression);
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    return this->resolveBranches(host, expression);
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    return this->resolveBranches(host, expression);
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    return this->resolveBranches(host, expression);
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    return this->resolveBranches(host, expression);
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    return this->resolveBranches(host, expression);
  case K::DESTRUCTOR:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTRUCTOR_OF:
    return this->resolveBranches(host, expression);
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    return this->resolveBranches(host, expression);
  case K::PEEKER:
    RQ_TODO_IMPLEMENTATION();
  case K::PEEKER_OF:
    return this->resolveBranches(host, expression);
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    return this->resolveBranches(host, expression);
  case K::CONSUMER:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSUMER_OF:
    return this->resolveBranches(host, expression);
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    return this->resolveBranches(host, expression);
  case K::PROBER:
    RQ_TODO_IMPLEMENTATION();
  case K::PROBER_OF:
    return this->resolveBranches(host, expression);
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    return this->resolveBranches(host, expression);
  case K::ITERATOR:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATOR_OF:
    return this->resolveBranches(host, expression);
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    return this->resolveBranches(host, expression);
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    return this->resolveBranches(host, expression);
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    return this->resolveBranches(host, expression);
  case K::THROW:
    RQ_UNREACHABLE();
  case K::THROW_OF:
    return this->resolveBranches(host, expression);
  case K::PASS:
    RQ_UNREACHABLE();
  case K::PASS_OF:
    return this->resolveBranches(host, expression);
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF: {
    if (!this->resolveBranches(host, expression)) {
      return false;
    }
    rq::Expression &operand = expression.getBranch();
    if (operand.getHasStorage()) {
      this->getContext().discardExpressionForest(
          expression.resolveReflection(operand.getStorage()));
    }
    return true;
  }
  case K::STORAGE:
    RQ_UNREACHABLE();
  case K::STORAGE_OF: {
    if (!this->resolveBranches(host, expression)) {
      return false;
    }
    rq::Expression &operand = expression.getBranch();
    if (operand.getHasReflection()) {
      rq::Entity &reflection = operand.getReflection();
      if (llvm::isa<rq::EagerVariable, rq::LazyVariable>(reflection)) {
        this->getContext().discardExpressionForest(
            expression.resolveStorage(reflection));
      }
    }
    return true;
  }
  case K::EAGER_OF:
    return this->resolveBranches(host, expression);
  case K::OVERLOAD_OF:
    return this->resolveBranches(host, expression);
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    return this->resolveBranches(host, expression);
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    return this->resolveBranches(host, expression);
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    return this->resolveBranches(host, expression);
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::TEMPLATE_OF:
    return this->resolveBranches(host, expression);
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    return this->resolveBranches(host, expression);
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    return this->resolveBranches(host, expression);
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    return this->resolveBranches(host, expression);
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    return this->resolveBranches(host, expression);

  // BUILTIN CONCEPTS
  case K::ANY_CONCEPT: {
    rq::AnyConcept &builtin_concept = this->getContext().acquireAnyConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::TYPE_CONCEPT: {
    rq::TypeConcept &builtin_concept = this->getContext().acquireTypeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::COMTIME_CONCEPT: {
    rq::ComtimeConcept &builtin_concept =
        this->getContext().acquireComtimeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::RUNTIME_CONCEPT: {
    rq::RuntimeConcept &builtin_concept =
        this->getContext().acquireRuntimeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ANYTIME_CONCEPT: {
    rq::AnytimeConcept &builtin_concept =
        this->getContext().acquireAnytimeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ITERATOR_CONCEPT: {
    rq::IteratorConcept &builtin_concept =
        this->getContext().acquireIteratorConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ROUTE_CONCEPT: {
    rq::RouteConcept &builtin_concept =
        this->getContext().acquireRouteConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FIGURATIVE_CONCEPT: {
    rq::FigurativeConcept &builtin_concept =
        this->getContext().acquireFigurativeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::REFLECTION_CONCEPT: {
    rq::ReflectionConcept &builtin_concept =
        this->getContext().acquireReflectionConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PRIMITIVE_CONCEPT: {
    rq::PrimitiveConcept &builtin_concept =
        this->getContext().acquirePrimitiveConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FITTING_PRIMITIVE_CONCEPT: {
    rq::FittingPrimitiveConcept &builtin_concept =
        this->getContext().acquireFittingPrimitiveConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PLATFORM_PRIMITIVE_CONCEPT: {
    rq::PlatformPrimitiveConcept &builtin_concept =
        this->getContext().acquirePlatformPrimitiveConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::STANDARD_PRIMITIVE_CONCEPT: {
    rq::StandardPrimitiveConcept &builtin_concept =
        this->getContext().acquireStandardPrimitiveConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SCALED_PRIMITIVE_CONCEPT: {
    rq::ScaledPrimitiveConcept &builtin_concept =
        this->getContext().acquireScaledPrimitiveConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SIGNED_CONCEPT: {
    rq::SignedConcept &builtin_concept =
        this->getContext().acquireSignedConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::UNSIGNED_CONCEPT: {
    rq::UnsignedConcept &builtin_concept =
        this->getContext().acquireUnsignedConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INT_CONCEPT: {
    rq::IntConcept &builtin_concept = this->getContext().acquireIntConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::EXACT_INT_CONCEPT: {
    rq::ExactIntConcept &builtin_concept =
        this->getContext().acquireExactIntConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FAST_INT_CONCEPT: {
    rq::FastIntConcept &builtin_concept =
        this->getContext().acquireFastIntConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LEAST_INT_CONCEPT: {
    rq::LeastIntConcept &builtin_concept =
        this->getContext().acquireLeastIntConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FLOAT_CONCEPT: {
    rq::FloatConcept &builtin_concept =
        this->getContext().acquireFloatConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::BINARY_CONCEPT: {
    rq::BinaryConcept &builtin_concept =
        this->getContext().acquireBinaryConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::BFLOAT_CONCEPT: {
    rq::BFloatConcept &builtin_concept =
        this->getContext().acquireBFloatConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONCEPT_CONCEPT: {
    rq::ConceptConcept &builtin_concept =
        this->getContext().acquireConceptConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SUBSYMBOL_CONCEPT: {
    rq::SubsymbolConcept &builtin_concept =
        this->getContext().acquireSubsymbolConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ARRAY_CONCEPT: {
    rq::ArrayConcept &builtin_concept =
        this->getContext().acquireArrayConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::REF_CONCEPT: {
    rq::RefConcept &builtin_concept = this->getContext().acquireRefConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PTR_CONCEPT: {
    rq::PtrConcept &builtin_concept = this->getContext().acquirePtrConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SLICE_CONCEPT: {
    rq::SliceConcept &builtin_concept =
        this->getContext().acquireSliceConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SPLIT_CONCEPT: {
    rq::SplitConcept &builtin_concept =
        this->getContext().acquireSplitConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::COMPOSITION_CONCEPT: {
    rq::CompositionConcept &builtin_concept =
        this->getContext().acquireCompositionConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ADAPTION_CONCEPT: {
    rq::AdaptionConcept &builtin_concept =
        this->getContext().acquireAdaptionConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MODULE_CONCEPT: {
    rq::ModuleConcept &builtin_concept =
        this->getContext().acquireModuleConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::IMPORT_CONCEPT: {
    rq::ImportConcept &builtin_concept =
        this->getContext().acquireImportConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PORTAL_CONCEPT: {
    rq::PortalConcept &builtin_concept =
        this->getContext().acquirePortalConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::REALIZATION_CONCEPT: {
    rq::RealizationConcept &builtin_concept =
        this->getContext().acquireRealizationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONFORMITY_CONCEPT: {
    rq::ConformityConcept &builtin_concept =
        this->getContext().acquireConformityConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::TRIP_CONCEPT: {
    rq::TripConcept &builtin_concept = this->getContext().acquireTripConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::JUXT_CONCEPT: {
    rq::JuxtConcept &builtin_concept = this->getContext().acquireJuxtConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SEQUENCE_CONCEPT: {
    rq::SequenceConcept &builtin_concept =
        this->getContext().acquireSequenceConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INTERVAL_CONCEPT: {
    rq::IntervalConcept &builtin_concept =
        this->getContext().acquireIntervalConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INFINITE_SEQUENCE_CONCEPT: {
    rq::InfiniteSequenceConcept &builtin_concept =
        this->getContext().acquireInfiniteSequenceConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FINITE_SEQUENCE_CONCEPT: {
    rq::FiniteSequenceConcept &builtin_concept =
        this->getContext().acquireFiniteSequenceConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::EAGER_DECLARATION_CONCEPT: {
    rq::EagerDeclarationConcept &builtin_concept =
        this->getContext().acquireEagerDeclarationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ANCHOR_CONCEPT: {
    rq::AnchorConcept &builtin_concept =
        this->getContext().acquireAnchorConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENUMERATOR_CONCEPT: {
    rq::EnumeratorConcept &builtin_concept =
        this->getContext().acquireEnumeratorConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIABLE_CONCEPT: {
    rq::VariableConcept &builtin_concept =
        this->getContext().acquireVariableConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::EAGER_VARIABLE_CONCEPT: {
    rq::EagerVariableConcept &builtin_concept =
        this->getContext().acquireEagerVariableConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::POST_EAGER_VARIABLE_CONCEPT: {
    rq::PostEagerVariableConcept &builtin_concept =
        this->getContext().acquirePostEagerVariableConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PRE_EAGER_VARIABLE_CONCEPT: {
    rq::PreEagerVariableConcept &builtin_concept =
        this->getContext().acquirePreEagerVariableConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PARAMETER_CONCEPT: {
    rq::ParameterConcept &builtin_concept =
        this->getContext().acquireParameterConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SIGNATURE_PARAMETER_CONCEPT: {
    rq::SignatureParameterConcept &builtin_concept =
        this->getContext().acquireSignatureParameterConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAYOUT_PARAMETER_CONCEPT: {
    rq::LayoutParameterConcept &builtin_concept =
        this->getContext().acquireLayoutParameterConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PARAMETER_LIST_CONCEPT: {
    rq::ParameterListConcept &builtin_concept =
        this->getContext().acquireParameterListConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SIGNATURE_CONCEPT: {
    rq::SignatureConcept &builtin_concept =
        this->getContext().acquireSignatureConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAYOUT_CONCEPT: {
    rq::LayoutConcept &builtin_concept =
        this->getContext().acquireLayoutConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PLACEMENT_CONCEPT: {
    rq::PlacementConcept &builtin_concept =
        this->getContext().acquirePlacementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SYNONYM_CONCEPT: {
    rq::SynonymConcept &builtin_concept =
        this->getContext().acquireSynonymConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SYMBOL_TABLE_CONCEPT: {
    rq::SymbolTableConcept &builtin_concept =
        this->getContext().acquireSymbolTableConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::NAMESPACE_CONCEPT: {
    rq::NamespaceConcept &builtin_concept =
        this->getContext().acquireNamespaceConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::EAGER_SCOPING_STATEMENT_CONCEPT: {
    rq::EagerScopingStatementConcept &builtin_concept =
        this->getContext().acquireEagerScopingStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::IF_STATEMENT_CONCEPT: {
    rq::IfStatementConcept &builtin_concept =
        this->getContext().acquireIfStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ELSE_IF_STATEMENT_CONCEPT: {
    rq::ElseIfStatementConcept &builtin_concept =
        this->getContext().acquireElseIfStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ELSE_STATEMENT_CONCEPT: {
    rq::ElseStatementConcept &builtin_concept =
        this->getContext().acquireElseStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SWITCH_STATEMENT_CONCEPT: {
    rq::SwitchStatementConcept &builtin_concept =
        this->getContext().acquireSwitchStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CASE_STATEMENT_CONCEPT: {
    rq::CaseStatementConcept &builtin_concept =
        this->getContext().acquireCaseStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FOR_STATEMENT_CONCEPT: {
    rq::ForStatementConcept &builtin_concept =
        this->getContext().acquireForStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::WHILE_STATEMENT_CONCEPT: {
    rq::WhileStatementConcept &builtin_concept =
        this->getContext().acquireWhileStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SCOPE_STATEMENT_CONCEPT: {
    rq::ScopeStatementConcept &builtin_concept =
        this->getContext().acquireScopeStatementConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::IMPLEMENTATION_CONCEPT: {
    rq::ImplementationConcept &builtin_concept =
        this->getContext().acquireImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::OVERLOAD_CONCEPT: {
    rq::OverloadConcept &builtin_concept =
        this->getContext().acquireOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SPECIALIZATION_CONCEPT: {
    rq::SpecializationConcept &builtin_concept =
        this->getContext().acquireSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::TEMPLATE_CONCEPT: {
    rq::TemplateConcept &builtin_concept =
        this->getContext().acquireTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CLASS_IMPLEMENTATION_CONCEPT: {
    rq::ClassImplementationConcept &builtin_concept =
        this->getContext().acquireClassImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CLASS_OVERLOAD_CONCEPT: {
    rq::ClassOverloadConcept &builtin_concept =
        this->getContext().acquireClassOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CLASS_SPECIALIZATION_CONCEPT: {
    rq::ClassSpecializationConcept &builtin_concept =
        this->getContext().acquireClassSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CLASS_TEMPLATE_CONCEPT: {
    rq::ClassTemplateConcept &builtin_concept =
        this->getContext().acquireClassTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENUM_IMPLEMENTATION_CONCEPT: {
    rq::EnumImplementationConcept &builtin_concept =
        this->getContext().acquireEnumImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENUM_OVERLOAD_CONCEPT: {
    rq::EnumOverloadConcept &builtin_concept =
        this->getContext().acquireEnumOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENUM_SPECIALIZATION_CONCEPT: {
    rq::EnumSpecializationConcept &builtin_concept =
        this->getContext().acquireEnumSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENUM_TEMPLATE_CONCEPT: {
    rq::EnumTemplateConcept &builtin_concept =
        this->getContext().acquireEnumTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INTERFACE_IMPLEMENTATION_CONCEPT: {
    rq::InterfaceImplementationConcept &builtin_concept =
        this->getContext().acquireInterfaceImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INTERFACE_OVERLOAD_CONCEPT: {
    rq::InterfaceOverloadConcept &builtin_concept =
        this->getContext().acquireInterfaceOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INTERFACE_SPECIALIZATION_CONCEPT: {
    rq::InterfaceSpecializationConcept &builtin_concept =
        this->getContext().acquireInterfaceSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INTERFACE_TEMPLATE_CONCEPT: {
    rq::InterfaceTemplateConcept &builtin_concept =
        this->getContext().acquireInterfaceTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ADAPTER_IMPLEMENTATION_CONCEPT: {
    rq::AdapterImplementationConcept &builtin_concept =
        this->getContext().acquireAdapterImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ADAPTER_OVERLOAD_CONCEPT: {
    rq::AdapterOverloadConcept &builtin_concept =
        this->getContext().acquireAdapterOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ADAPTER_SPECIALIZATION_CONCEPT: {
    rq::AdapterSpecializationConcept &builtin_concept =
        this->getContext().acquireAdapterSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ADAPTER_TEMPLATE_CONCEPT: {
    rq::AdapterTemplateConcept &builtin_concept =
        this->getContext().acquireAdapterTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PROC_IMPLEMENTATION_CONCEPT: {
    rq::ProcImplementationConcept &builtin_concept =
        this->getContext().acquireProcImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PROC_OVERLOAD_CONCEPT: {
    rq::ProcOverloadConcept &builtin_concept =
        this->getContext().acquireProcOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PROC_SPECIALIZATION_CONCEPT: {
    rq::ProcSpecializationConcept &builtin_concept =
        this->getContext().acquireProcSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PROC_TEMPLATE_CONCEPT: {
    rq::ProcTemplateConcept &builtin_concept =
        this->getContext().acquireProcTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT: {
    rq::LazyVariableImplementationConcept &builtin_concept =
        this->getContext().acquireLazyVariableImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT: {
    rq::LazyVariableOverloadConcept &builtin_concept =
        this->getContext().acquireLazyVariableOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT: {
    rq::LazyVariableSpecializationConcept &builtin_concept =
        this->getContext().acquireLazyVariableSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT: {
    rq::LazyVariableTemplateConcept &builtin_concept =
        this->getContext().acquireLazyVariableTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ALIAS_IMPLEMENTATION_CONCEPT: {
    rq::AliasImplementationConcept &builtin_concept =
        this->getContext().acquireAliasImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ALIAS_OVERLOAD_CONCEPT: {
    rq::AliasOverloadConcept &builtin_concept =
        this->getContext().acquireAliasOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ALIAS_SPECIALIZATION_CONCEPT: {
    rq::AliasSpecializationConcept &builtin_concept =
        this->getContext().acquireAliasSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ALIAS_TEMPLATE_CONCEPT: {
    rq::AliasTemplateConcept &builtin_concept =
        this->getContext().acquireAliasTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONCEPT_IMPLEMENTATION_CONCEPT: {
    rq::ConceptImplementationConcept &builtin_concept =
        this->getContext().acquireConceptImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONCEPT_OVERLOAD_CONCEPT: {
    rq::ConceptOverloadConcept &builtin_concept =
        this->getContext().acquireConceptOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONCEPT_SPECIALIZATION_CONCEPT: {
    rq::ConceptSpecializationConcept &builtin_concept =
        this->getContext().acquireConceptSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONCEPT_TEMPLATE_CONCEPT: {
    rq::ConceptTemplateConcept &builtin_concept =
        this->getContext().acquireConceptTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIANT_IMPLEMENTATION_CONCEPT: {
    rq::VariantImplementationConcept &builtin_concept =
        this->getContext().acquireVariantImplementationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIANT_OVERLOAD_CONCEPT: {
    rq::VariantOverloadConcept &builtin_concept =
        this->getContext().acquireVariantOverloadConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIANT_SPECIALIZATION_CONCEPT: {
    rq::VariantSpecializationConcept &builtin_concept =
        this->getContext().acquireVariantSpecializationConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIANT_TEMPLATE_CONCEPT: {
    rq::VariantTemplateConcept &builtin_concept =
        this->getContext().acquireVariantTemplateConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ATTRIBUTE_CONCEPT: {
    rq::AttributeConcept &builtin_concept =
        this->getContext().acquireAttributeConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MODIFIER_CONCEPT: {
    rq::ModifierConcept &builtin_concept =
        this->getContext().acquireModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ANCHOR_MODIFIER_CONCEPT: {
    rq::AnchorModifierConcept &builtin_concept =
        this->getContext().acquireAnchorModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT: {
    rq::ForkedInitializationModifierConcept &builtin_concept =
        this->getContext().acquireForkedInitializationModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONTAINER_MODIFIER_CONCEPT: {
    rq::ContainerModifierConcept &builtin_concept =
        this->getContext().acquireContainerModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VISIBILITY_MODIFIER_CONCEPT: {
    rq::VisibilityModifierConcept &builtin_concept =
        this->getContext().acquireVisibilityModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ACCESS_MODIFIER_CONCEPT: {
    rq::AccessModifierConcept &builtin_concept =
        this->getContext().acquireAccessModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MUTABILITY_MODIFIER_CONCEPT: {
    rq::MutabilityModifierConcept &builtin_concept =
        this->getContext().acquireMutabilityModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::EVALUATION_TIME_MODIFIER_CONCEPT: {
    rq::EvaluationTimeModifierConcept &builtin_concept =
        this->getContext().acquireEvaluationTimeModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::DIALECT_MODIFIER_CONCEPT: {
    rq::DialectModifierConcept &builtin_concept =
        this->getContext().acquireDialectModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::TENURE_MODIFIER_CONCEPT: {
    rq::TenureModifierConcept &builtin_concept =
        this->getContext().acquireTenureModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT: {
    rq::InitializationTimeModifierConcept &builtin_concept =
        this->getContext().acquireInitializationTimeModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CLOSURE_MODIFIER_CONCEPT: {
    rq::ClosureModifierConcept &builtin_concept =
        this->getContext().acquireClosureModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LINKAGE_MODIFIER_CONCEPT: {
    rq::LinkageModifierConcept &builtin_concept =
        this->getContext().acquireLinkageModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT: {
    rq::SideEffectsModifierConcept &builtin_concept =
        this->getContext().acquireSideEffectsModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MANGLE_MODIFIER_CONCEPT: {
    rq::MangleModifierConcept &builtin_concept =
        this->getContext().acquireMangleModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::PACK_MODIFIER_CONCEPT: {
    rq::PackModifierConcept &builtin_concept =
        this->getContext().acquirePackModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::BRANCH_TREND_MODIFIER_CONCEPT: {
    rq::BranchTrendModifierConcept &builtin_concept =
        this->getContext().acquireBranchTrendModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT: {
    rq::SupportNoticeModifierConcept &builtin_concept =
        this->getContext().acquireSupportNoticeModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MOVABLE_MODIFIER_CONCEPT: {
    rq::MovableModifierConcept &builtin_concept =
        this->getContext().acquireMovableModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::COPYABLE_MODIFIER_CONCEPT: {
    rq::CopyableModifierConcept &builtin_concept =
        this->getContext().acquireCopyableModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VARIADIC_MODIFIER_CONCEPT: {
    rq::VariadicModifierConcept &builtin_concept =
        this->getContext().acquireVariadicModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::POLYADIC_MODIFIER_CONCEPT: {
    rq::PolyadicModifierConcept &builtin_concept =
        this->getContext().acquirePolyadicModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::OFFSET_MODIFIER_CONCEPT: {
    rq::OffsetModifierConcept &builtin_concept =
        this->getContext().acquireOffsetModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT: {
    rq::LazyDeclarationModifierConcept &builtin_concept =
        this->getContext().acquireLazyDeclarationModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::CONSTRAINT_MODIFIER_CONCEPT: {
    rq::ConstraintModifierConcept &builtin_concept =
        this->getContext().acquireConstraintModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::DEDUCTION_MODIFIER_CONCEPT: {
    rq::DeductionModifierConcept &builtin_concept =
        this->getContext().acquireDeductionModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VIRTUALITY_MODIFIER_CONCEPT: {
    rq::VirtualityModifierConcept &builtin_concept =
        this->getContext().acquireVirtualityModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::REQUIRE_MODIFIER_CONCEPT: {
    rq::RequireModifierConcept &builtin_concept =
        this->getContext().acquireRequireModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ENSURE_MODIFIER_CONCEPT: {
    rq::EnsureModifierConcept &builtin_concept =
        this->getContext().acquireEnsureModifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::QUALIFIER_CONCEPT: {
    rq::QualifierConcept &builtin_concept =
        this->getContext().acquireQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MUT_QUALIFIER_CONCEPT: {
    rq::MutQualifierConcept &builtin_concept =
        this->getContext().acquireMutQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::VOLATILE_QUALIFIER_CONCEPT: {
    rq::VolatileQualifierConcept &builtin_concept =
        this->getContext().acquireVolatileQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::ATOMIC_QUALIFIER_CONCEPT: {
    rq::AtomicQualifierConcept &builtin_concept =
        this->getContext().acquireAtomicQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT: {
    rq::NullTerminateQualifierConcept &builtin_concept =
        this->getContext().acquireNullTerminateQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::MARGIN_QUALIFIER_CONCEPT: {
    rq::MarginQualifierConcept &builtin_concept =
        this->getContext().acquireMarginQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }
  case K::THROWS_QUALIFIER_CONCEPT: {
    rq::ThrowsQualifierConcept &builtin_concept =
        this->getContext().acquireThrowsQualifierConcept();
    rq::ignore_nullptr = expression.resolveReflection(builtin_concept);
    return true;
  }

  case K::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] bool
Generator::resolveIdentifierLiteral(rq::SymbolTable &host,
                                    rq::Expression &expression) {
  RQ_ASSERT(expression.getKeyword() == rq::Keyword::IDENTIFIER_LITERAL,
            "not identifier literal");
  rq::PathComponent component(expression.getLiteralText(), rq::Keyword::NONE,
                              expression);
  llvm::SmallPtrSet<rq::Entity *, 1> candidates;
  this->lookup(host, {component}, candidates);
  rq::Entity *found_ptr = nullptr;
  for (rq::Entity *candidate_ptr : candidates) {
    if (found_ptr != nullptr) {
      RQ_UNHANDLED_ERROR("name collision");
      return false;
    }
    found_ptr = candidate_ptr;
  }
  if (found_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("no symbol found with name");
    return false;
  }
  rq::Entity &member = rq::dereferencePtr(found_ptr);
  RQ_ASSERT(llvm::isa<rq::EagerVariable>(member), "not supported yet");
  rq::ignore_nullptr = expression.resolveStorage(member);
  // TODO reflections
  return true;
}

[[nodiscard]] bool Generator::resolveBranches(rq::SymbolTable &host,
                                              rq::Expression &expression) {
  bool is_ok = true;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    if (!this->resolveTree(host, branch)) {
      is_ok = false;
    }
  }
  return is_ok;
}

} // namespace rq
