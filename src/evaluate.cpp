#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/literals.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APSInt.h>

#include <cstddef>
#include <utility>

namespace rq {

[[nodiscard]] rq::EvaluationResult
Generator::evaluateValue(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  RQ_ASSERT(expression.getIsGenerated(), "not generated");
  std::ignore = host;
  using K = rq::Keyword;
  using ER = rq::EvaluationResult;
  switch (expression.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

  // LITERALS
  case K::INTEGER_LITERAL: {
    return this->evaluateIntegerLiteral(expression, qtype, dest);
  case K::FLOAT_LITERAL: {
    return this->evaluateFloatLiteral(expression, qtype, dest);
  case K::STRING_LITERAL: {
    return this->evaluateStringLiteral(host, expression, qtype, dest);
  case K::GLYPH_LITERAL: {
    return this->evaluateGlyphLiteral(host, expression, qtype, dest);
  case K::IDENTIFIER_LITERAL:
    return this->evaluateReflectLiteral(host, expression, qtype, dest);
  case K::REFLECT_LITERAL: {
    return this->evaluateReflectLiteral(host, expression, qtype, dest);
  case K::STORAGE_LITERAL: {
    return this->evaluateStorageLiteral(host, expression, qtype, dest);
  case K::TEMPORARY_LITERAL: {
    return this->evaluateTemporaryLiteral(host, expression, qtype, dest);

  // ERRORS
  case K::ERROR:
    RQ_UNREACHABLE();

  // SITUATIONAL
  case K::PARENTHESIS_GROUP:
    RQ_UNREACHABLE();
  case K::TRAIN:
    RQ_UNREACHABLE();

  // LOGICAL
  case K::LOGICAL_AND:
    return this->evaluateLogicalAnd(host, expression, qtype, dest);
  case K::LOGICAL_OR:
    return this->evaluateLogicalOr(host, expression, qtype, dest);
  case K::LOGICAL_COMPLEMENT:
    return this->evaluateLogicalComplement(host, expression, qtype, dest);

  // COMPARISON
  case K::GREATER:
    return this->evaluateGreater(host, expression, qtype, dest);
  case K::GREATER_EQUAL:
    return this->evaluateGreaterEqual(host, expression, qtype, dest);
  case K::LESS:
    return this->evaluateLess(host, expression, qtype, dest);
  case K::LESS_EQUAL:
    return this->evaluateLessEqual(host, expression, qtype, dest);
  case K::EQUAL:
    return this->evaluateEqual(host, expression, qtype, dest);
  case K::NOT_EQUAL:
    return this->evaluateNotEqual(host, expression, qtype, dest);

  // APPLY
  case K::EXTEND:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_EXTENSION_TYPE:
    return this->evaluateInstantiateExtensionType(host, expression, qtype,
                                                  dest);
  case K::INSTANTIATE_CONFORMITY:
    return this->evaluateInstantiateConformity(host, expression, qtype, dest);
  case K::INSTANTIATE_REALIZATION:
    return this->evaluateInstantiateRealization(host, expression, qtype, dest);
  case K::BINDING:
    RQ_UNREACHABLE();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    return this->evaluateAscribeQualifier(host, expression, qtype, dest);
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    return this->evaluateInstantiateModifierAttachment(host, expression, qtype,
                                                       dest);
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return this->evaluateInstantiateQualifierAttachment(host, expression, qtype,
                                                        dest);
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF:
    return this->evaluateAsIdentifierOf(host, expression, type, dest);

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return this->evaluateConcatenate(host, expression, type, dest);
  case K::INSTANTIATE_JUXT:
    return this->evaluateInstantiateJuxt(host, expression, type, dest);
  case K::INSTANTIATE_JUXT_TYPE:
    return this->evaluateJuxtType(host, expression, type, dest);

  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    return this->evaluateJuxtRangeOf(expression, type, dest);
  case K::INSTANTIATE_TRIP:
    return this->evaluateInstantiateTrip(expression, type, dest);
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    return this->evaluateTripRangeOf(expression, type, dest);

  // ARITHMETIC
  case K::ADD:
    return this->evaluateAdd(expression, type, dest);
  case K::SUBTRACT:
    return this->evaluateSubtract(expression, type, dest);
  case K::MULTIPLY:
    return this->evaluateMultiply(expression, type, dest);
  case K::DIVIDE:
    return this->evaluateDivide(expression, type, dest);
  case K::MODULUS:
    return this->evaluateModulus(expression, type, dest);
  case K::WRAPPING_ADD:
    return this->evaluateWrappingAdd(expression, type, dest);
  case K::WRAPPING_SUBTRACT:
    return this->evaluateWrappingSubtract(expression, type, dest);
  case K::WRAPPING_MULTIPLY:
    return this->evaluateWrappingMultiply(expression, type, dest);
  case K::SATURATING_ADD:
    return this->evaluateSaturatingAdd(expression, type, dest);
  case K::SATURATING_SUBTRACT:
    return this->evaluateSaturatingSubtract(expression, type, dest);
  case K::SATURATING_MULTIPLY:
    return this->evaluateSaturatingMultiply(expression, type, dest);
  case K::NEGATE:
    return this->evaluateNegate(expression, type, dest);

  // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    return this->evaluateAsOf(expression, type, dest);
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    return this->evaluateOfOf(exxpression, type, dest);
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    return this->evaluateCastOf(expression, type, dest);
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    return this->evaluateBitwiseCastOf(expression, type, dest);
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    return this->evaluateSignatureCastOf(expression, type, dest);

  // BITWISE
  case K::BITWISE_OR:
    return this->evaluateBitwiseOr(expression, type, dest);
  case K::BITWISE_AND:
    return this->evaluateBitwiseAnd(expression, type, dest);
  case K::BITWISE_XOR:
    return this->evaluateBitwiseXor(expression, type, dest);
  case K::BITWISE_COMPLEMENT:
    return this->evaluateBitwiseComplement(expression, type, dest);
  case K::BITWISE_SHIFT_LEFT:
    return this->evaluateBitwiseShiftLeft(expression, type, dest);
  case K::BITWISE_SHIFT_RIGHT:
    return this->evaluateBitwiseShiftRight(expression, type, dest);
  case K::BITWISE_ROTATE_LEFT:
    return this->evaluateBitwiseRotateLeft(expression, type, dest);
  case K::BITWISE_ROTATE_RIGHT:
    return this->evaluateBitwiseRotateRight(expression, type, dest);

  // MEMORY
  case K::ASSIGN:
    RQ_UNREACHABLE();
  case K::UNINIT_ASSIGN:
    RQ_UNREACHABLE();
  case K::SPLIT:
    RQ_UNREACHABLE();
  case K::RVALUE_LABEL:
    RQ_UNREACHABLE();
  case K::CONTENT:
    RQ_UNREACHABLE();
  case K::CONTENT_OF:
    return this->evaluateContentOf(expression, type, dest);
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    return this->evaluatePtrOf(expression, type, dest);
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    return this->evaluateSliceOf(expression, type, dest);
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    return this->evaluateProcPtrOf(expression, type, dest);
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    return this->evaluateRefOf(expression, type, dest);
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    return this->evaluateDataPtrOf(expression, type, dest);
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    return this->evaluateMoveOf(expression, type, dest);
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    return this->evaluateTakeOf(expression, type, dest);
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_UNREACHABLE();
  case K::CALL:
    return this->evaluateCall(expression, type, dest);
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    return this->evaluateEmplaceOf(expression, type, dest);
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    return this->evaluateInvokeOf(expression, type, dest);
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    return this->evaluateComposeOf(expression, type, dest);
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    return this->evaluateDecomposeOf(expression, type, dest);
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    return this->evaluateAdaptOf(expression, type, dest);
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    return this->evaluateInitOf(expression, type, dest);
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    return this->evaluateInplaceDestroyOf(expression, type, dest);
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    return this->evaluateInplaceInitOf(expression, type, dest);

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    return this->evaluateInstantiateWrap(expression, type, dest);
  case K::INSTANTIATE_ARRAY:
    return this->evaluateInstantiateArray(expression, type, dest);
  case K::INSTANTIATE_STACK_ARRAY:
    return this->evaluateInstantiateStackArray(expression, type, dest);
  case K::INSTANTIATE_REF:
    return this->evaluateInstantiateRef(expression, type, dest);
  case K::INSTANTIATE_PTR:
    return this->evaluateInstantiatePtr(expression, type, dest);
  case K::INSTANTIATE_SLICE:
    return this->evaluateInstantiateSlice(expression, type, dest);
  case K::INSTANTIATE_SPLIT:
    return this->evaluateInstantiateSplit(expression, type, dest);
  case K::INSTANTIATE_GENERIC:
    return this->evaluateInstantiateGeneric(expression, type, dest);
  case K::INSTANTIATE_COMPOSITION:
    return this->evaluateInstantiateComposition(expression, type, dest);
  case K::INSTANTIATE_ADAPTION:
    return this->evaluateInstantiateAdaption(expression, type, dest);

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return this->evaluateInstantiateTuple(expression, type, dest);
  case K::INSTANTIATE_LAYOUT:
    return this->evaluateInstantiateLayout(expression, type, dest);
  case K::SPECIALIZE:
    return this->evaluateSpecialize(expression, type, dest);

  // PROCS
  case K::INSTANTIATE_SIGNATURE:
    return this->evaluateInstantiateSignature(expression, type, dest);
  case K::INSTANTIATE_PLACEMENT:
    return this->evaluateInstantiatePlacement(expression, type, dest);
  case K::INSTANTIATE_PARAMETER:
    return this->evaluateInstantiateParameter(expression, type, dest);
  case K::PROC:
    return this->evaluateProc(expression, type, dest);
  case K::IMPLEMENT_PROC:
    RQ_UNREACHABLE();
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
    return this->evaluateArray(host, expression, qtype, dest);
  case K::STACK_ARRAY:
    return this->evaluateStackArray(host, expression, qtype, dest);
  case K::TRUE:
    return this->evaluateTrue(host, expression, qtype, dest);
  case K::FALSE:
    return this->evaluateFalse(host, expression, qtype, dest);
  case K::MAX_ALIGN:
    return this->evaluateMaxAlign(host, expression, qtype, dest);
  case K::CALLSITE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case K::INTEGER_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::FLOAT_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::STRING_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::GLYPH_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::RANDOM_SYMBOL_TYPE:
    RQ_UNREACHABLE();
  case K::UNINIT_TYPE:
    RQ_UNREACHABLE();
  case K::INDETERMINATE_TYPE:
    RQ_UNREACHABLE();

    // BUILTIN TYPES
  case K::UNKNOWN:
    return this->evaluateUnknown(host, expression, qtype, dest);
  case K::INFERENCE:
    RQ_UNREACHABLE();
  case K::EXPRESSION:
    RQ_UNREACHABLE();
  case K::EXPRESSION_RANGE_TYPE:
    RQ_UNREACHABLE();
  case K::SYMBOL_RANGE_TYPE:
    RQ_UNREACHABLE();
  case K::VOID:
    RQ_UNREACHABLE();
  case K::NO_RETURN:
    RQ_UNREACHABLE();
  case K::BOOL:
    RQ_UNREACHABLE();
  case K::HALF:
    RQ_UNREACHABLE();
  case K::SINGLE:
    RQ_UNREACHABLE();
  case K::DOUBLE:
    RQ_UNREACHABLE();
  case K::QUADRUPLE:
    RQ_UNREACHABLE();
  case K::BINARY16:
    RQ_UNREACHABLE();
  case K::BINARY32:
    RQ_UNREACHABLE();
  case K::BINARY64:
    RQ_UNREACHABLE();
  case K::BINARY128:
    RQ_UNREACHABLE();
  case K::BFLOAT16:
    RQ_UNREACHABLE();
  case K::SINT:
    RQ_UNREACHABLE();
  case K::UINT:
    RQ_UNREACHABLE();
  case K::FSINT:
    RQ_UNREACHABLE();
  case K::FUINT:
    RQ_UNREACHABLE();
  case K::LSINT:
    RQ_UNREACHABLE();
  case K::LUINT:
    RQ_UNREACHABLE();
  case K::SSIZE:
    RQ_UNREACHABLE();
  case K::USIZE:
    RQ_UNREACHABLE();
  case K::SINDEX:
    RQ_UNREACHABLE();
  case K::UINDEX:
    RQ_UNREACHABLE();
  case K::CHAR:
    RQ_UNREACHABLE();
  case K::ASCII:
    RQ_UNREACHABLE();
  case K::UTF8:
    RQ_UNREACHABLE();
  case K::UTF32:
    RQ_UNREACHABLE();

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    RQ_UNREACHABLE();
  case K::START_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::START_VARIADIC_ARGUMENT_OF:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    RQ_UNREACHABLE();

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
    RQ_UNREACHABLE();
  case K::ARM:
    RQ_UNREACHABLE();
  case K::FOR:
    RQ_UNREACHABLE();
  case K::WHILE:
    RQ_UNREACHABLE();
  case K::SCOPE:
    RQ_UNREACHABLE();
  case K::FOLD:
    RQ_UNREACHABLE();
  case K::CHECK_GLOBAL:
    RQ_UNREACHABLE();
  case K::CHECK_FRAME:
    RQ_UNREACHABLE();
  case K::VALIDATE:
    RQ_UNREACHABLE();
  case K::BREAK:
    RQ_UNREACHABLE();
  case K::BREAK_OF:
    RQ_UNREACHABLE();
  case K::CONTINUE:
    RQ_UNREACHABLE();
  case K::CONTINUE_OF:
    RQ_UNREACHABLE();

  // RANGES
  case K::INSTANTIATE_SEQUENCE_TYPE:
    RQ_UNREACHABLE();
  case K::WHILST_TYPE:
    RQ_UNREACHABLE();
  case K::DO_TYPE:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SEQUENCE:
    RQ_UNREACHABLE();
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
    RQ_UNREACHABLE();
  case K::NAMESPACE:
    RQ_UNREACHABLE();
  case K::C:
    RQ_UNREACHABLE();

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
  case K::NO_MODIFIER:
    RQ_UNREACHABLE();
  case K::ANCHOR:
    RQ_UNREACHABLE();
  case K::INITS:
    RQ_UNREACHABLE();
  case K::FLANK:
    RQ_UNREACHABLE();
  case K::OPAQUE:
    RQ_UNREACHABLE();
  case K::PUBLIC:
    RQ_UNREACHABLE();
  case K::EXPORT:
    RQ_UNREACHABLE();
  case K::PARTIALLY_MUTABLE:
    RQ_UNREACHABLE();
  case K::EAGER:
    RQ_UNREACHABLE();
  case K::LAZY:
    RQ_UNREACHABLE();
  case K::POST:
    RQ_UNREACHABLE();
  case K::PRE:
    RQ_UNREACHABLE();
  case K::ALIAS:
    RQ_UNREACHABLE();
  case K::ENUMERATOR:
    RQ_UNREACHABLE();
  case K::CONCEPT:
    RQ_UNREACHABLE();
  case K::RUNTIME:
    RQ_UNREACHABLE();
  case K::COMTIME:
    RQ_UNREACHABLE();
  case K::ANYTIME:
    RQ_UNREACHABLE();
  case K::STARTUP:
    RQ_UNREACHABLE();
  case K::SINGLETON:
    RQ_UNREACHABLE();
  case K::CAPTURE:
    RQ_UNREACHABLE();
  case K::INLINE:
    RQ_UNREACHABLE();
  case K::PURE:
    RQ_UNREACHABLE();
  case K::MANGLE:
    RQ_UNREACHABLE();
  case K::PACK:
    RQ_UNREACHABLE();
  case K::LIKELY:
    RQ_UNREACHABLE();
  case K::UNLIKELY:
    RQ_UNREACHABLE();
  case K::DEPRECIATED:
    RQ_UNREACHABLE();
  case K::EXPERIMENTAL:
    RQ_UNREACHABLE();
  case K::MOVEABLE:
    RQ_UNREACHABLE();
  case K::COPYABLE:
    RQ_UNREACHABLE();
  case K::VARIADIC:
    RQ_UNREACHABLE();
  case K::POLYADIC:
    RQ_UNREACHABLE();
  case K::LOCATION:
    RQ_UNREACHABLE();
  case K::TEMPLATE:
    RQ_UNREACHABLE();
  case K::CONSTRAINT:
    RQ_UNREACHABLE();
  case K::AUTO:
    RQ_UNREACHABLE();
  case K::VIRTUAL:
    RQ_UNREACHABLE();
  case K::REQUIRE:
    RQ_UNREACHABLE();
  case K::ENSURE:
    RQ_UNREACHABLE();
  case K::INHERENT_ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::INHERENT_AT:
    RQ_UNREACHABLE();
  case K::INHERENT_SLICE:
    RQ_UNREACHABLE();
  case K::INHERENT_DESTROY:
    RQ_UNREACHABLE();
  case K::INHERENT_PEEK:
    RQ_UNREACHABLE();
  case K::INHERENT_CONSUME:
    RQ_UNREACHABLE();
  case K::INHERENT_PROBE:
    RQ_UNREACHABLE();
  case K::INHERENT_ITERATE:
    RQ_UNREACHABLE();

  // QUALIFIERS
  case K::NO_MUT:
    RQ_UNREACHABLE();
  case K::PARTIAL_MUT:
    RQ_UNREACHABLE();
  case K::MUT:
    RQ_UNREACHABLE();
  case K::NO_BOUND:
    RQ_UNREACHABLE();
  case K::BOUND:
    RQ_UNREACHABLE();
  case K::NO_ALIGN:
    RQ_UNREACHABLE();
  case K::ALIGN:
    RQ_UNREACHABLE();
  case K::NO_UNINIT:
    RQ_UNREACHABLE();
  case K::UNINIT:
    RQ_UNREACHABLE();
  case K::NO_TEXTUAL:
    RQ_UNREACHABLE();
  case K::TEXTUAL:
    RQ_UNREACHABLE();

  // REFLECTIONS
  case K::MODULE:
    RQ_UNREACHABLE();
  case K::MODULE_OF:
    RQ_UNREACHABLE();
  case K::MEMBER_OF:
    RQ_UNREACHABLE();
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF:
    RQ_UNREACHABLE();
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    RQ_UNREACHABLE();
  case K::BOUND_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIGN_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    RQ_UNREACHABLE();
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    RQ_UNREACHABLE();
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    RQ_UNREACHABLE();
  case K::LINE:
    RQ_UNREACHABLE();
  case K::LINE_OF:
    RQ_UNREACHABLE();
  case K::COLUMN:
    RQ_UNREACHABLE();
  case K::COLUMN_OF:
    RQ_UNREACHABLE();
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    RQ_UNREACHABLE();
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    RQ_UNREACHABLE();
  case K::TYPE:
    RQ_UNREACHABLE();
  case K::TYPE_OF:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    RQ_UNREACHABLE();
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    RQ_UNREACHABLE();
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    RQ_UNREACHABLE();
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    RQ_UNREACHABLE();
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    RQ_UNREACHABLE();
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    RQ_UNREACHABLE();
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    RQ_UNREACHABLE();
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    RQ_UNREACHABLE();
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    RQ_UNREACHABLE();
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF:
    RQ_UNREACHABLE();
  case K::STORAGE:
    RQ_UNREACHABLE();
  case K::STORAGE_OF:
    RQ_UNREACHABLE();
  case K::EAGER_OF:
    RQ_UNREACHABLE();
  case K::OVERLOAD:
    RQ_UNREACHABLE();
  case K::OVERLOAD_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_ELEMENT_COUNT_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_AT_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_SLICE_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_DESTROY_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_PEEK_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_CONSUME_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_PROBE_OF:
    RQ_UNREACHABLE();
  case K::INHERENT_ITERATE_OF:
    RQ_UNREACHABLE();
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    RQ_UNREACHABLE();
  case K::TEMPLATE_OF:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    RQ_UNREACHABLE();

  // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    RQ_UNREACHABLE();
  case K::TYPE_CONCEPT:
    RQ_UNREACHABLE();
  case K::COMTIME_CONCEPT:
    RQ_UNREACHABLE();
  case K::RUNTIME_CONCEPT:
    RQ_UNREACHABLE();
  case K::ANYTIME_CONCEPT:
    RQ_UNREACHABLE();
  case K::ITERATOR_CONCEPT:
    RQ_UNREACHABLE();
  case K::ROUTE_CONCEPT:
    RQ_UNREACHABLE();
  case K::FIGURATIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::REFLECTION_CONCEPT:
    RQ_UNREACHABLE();
  case K::PRIMITIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::FITTING_PRIMITIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::STANDARD_PRIMITIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::SCALED_PRIMITIVE_CONCEPT:
    RQ_UNREACHABLE();
  case K::SIGNED_CONCEPT:
    RQ_UNREACHABLE();
  case K::UNSIGNED_CONCEPT:
    RQ_UNREACHABLE();
  case K::INT_CONCEPT:
    RQ_UNREACHABLE();
  case K::EXACT_INT_CONCEPT:
    RQ_UNREACHABLE();
  case K::FAST_INT_CONCEPT:
    RQ_UNREACHABLE();
  case K::LEAST_INT_CONCEPT:
    RQ_UNREACHABLE();
  case K::FLOAT_CONCEPT:
    RQ_UNREACHABLE();
  case K::BINARY_CONCEPT:
    RQ_UNREACHABLE();
  case K::BFLOAT_CONCEPT:
    RQ_UNREACHABLE();
  case K::GLYPH_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONCEPT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SUBSYMBOL_CONCEPT:
    RQ_UNREACHABLE();
  case K::ARRAY_CONCEPT:
    RQ_UNREACHABLE();
  case K::STACK_ARRAY_CONCEPT:
    RQ_UNREACHABLE();
  case K::REF_CONCEPT:
    RQ_UNREACHABLE();
  case K::PTR_CONCEPT:
    RQ_UNREACHABLE();
  case K::SLICE_CONCEPT:
    RQ_UNREACHABLE();
  case K::SPLIT_CONCEPT:
    RQ_UNREACHABLE();
  case K::COMPOSITION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ADAPTION_CONCEPT:
    RQ_UNREACHABLE();
  case K::MODULE_CONCEPT:
    RQ_UNREACHABLE();
  case K::IMPORT_CONCEPT:
    RQ_UNREACHABLE();
  case K::PORTAL_CONCEPT:
    RQ_UNREACHABLE();
  case K::REALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONFORMITY_CONCEPT:
    RQ_UNREACHABLE();
  case K::TRIP_CONCEPT:
    RQ_UNREACHABLE();
  case K::JUXT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SEQUENCE_CONCEPT:
    RQ_UNREACHABLE();
  case K::INTERVAL_CONCEPT:
    RQ_UNREACHABLE();
  case K::INFINITE_SEQUENCE_CONCEPT:
    RQ_UNREACHABLE();
  case K::FINITE_SEQUENCE_CONCEPT:
    RQ_UNREACHABLE();
  case K::EAGER_DECLARATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ANCHOR_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENUMERATOR_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIABLE_CONCEPT:
    RQ_UNREACHABLE();
  case K::EAGER_VARIABLE_CONCEPT:
    RQ_UNREACHABLE();
  case K::POST_EAGER_VARIABLE_CONCEPT:
    RQ_UNREACHABLE();
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    RQ_UNREACHABLE();
  case K::PARAMETER_CONCEPT:
    RQ_UNREACHABLE();
  case K::SIGNATURE_PARAMETER_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAYOUT_PARAMETER_CONCEPT:
    RQ_UNREACHABLE();
  case K::PARAMETER_LIST_CONCEPT:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAYOUT_CONCEPT:
    RQ_UNREACHABLE();
  case K::PLACEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SYNONYM_CONCEPT:
    RQ_UNREACHABLE();
  case K::SYMBOL_TABLE_CONCEPT:
    RQ_UNREACHABLE();
  case K::NAMESPACE_CONCEPT:
    RQ_UNREACHABLE();
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::IF_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::ELSE_IF_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::ELSE_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SWITCH_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::CASE_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::FOR_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::WHILE_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SCOPE_STATEMENT_CONCEPT:
    RQ_UNREACHABLE();
  case K::IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::CLASS_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::CLASS_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::CLASS_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENUM_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENUM_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENUM_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::INTERFACE_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::INTERFACE_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ADAPTER_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ADAPTER_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::PROC_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::PROC_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::PROC_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::PROC_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ALIAS_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::ALIAS_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONCEPT_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONCEPT_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIANT_OVERLOAD_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIANT_TEMPLATE_CONCEPT:
    RQ_UNREACHABLE();
  case K::ATTRIBUTE_CONCEPT:
    RQ_UNREACHABLE();
  case K::MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::ANCHOR_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONTAINER_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::VISIBILITY_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::ACCESS_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MUTABILITY_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::DIALECT_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::TENURE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::CLOSURE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::LINKAGE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MANGLE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::PACK_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MOVABLE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::COPYABLE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::VARIADIC_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::POLYADIC_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::OFFSET_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::DEDUCTION_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::REQUIRE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::ENSURE_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::INHERENT_MODIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MUT_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::BOUND_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::ALIGN_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::UNINIT_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::TEXTUAL_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::LAST:
    RQ_UNREACHABLE();
  }
    return is_ok;
  }

    [[nodiscard]] rq::EvaluationResult Generator::evaluateIntegerLiteral(
        rq::Expression & expression, rq::QualifiedType & qtype,
        rq::PreMultiHandle dest) {
      const rq::Symbol &type = qtype.getType();
      RQ_ASSERT(type.getIsNumeric() && !type.getIsContextual(),
                "integer literal requires a concrete numeric type");
      if (type.getIsFloat()) {
        return this->evaluateFloatLiteral(host, expression, qtype, dest);
      }
      std::size_t depth = this->getContext().getDepth(type);
      bool is_signed = type.getIsSigned();
      llvm::APSInt value(depth, is_signed);
      const rq::NumericResultCode code =
          rq::getNumericValue(expression.getLiteralText(), value);
      if (code != rq::NumericResultCode::OK) {
        this->getContext().logErrorNumeric(expression, code);
        return rq::EvaluationResult::ERROR;
      }
      this->storeIntegerValue(expression, qtype, dest, std::move(value));
      return rq::EvaluationResult::DETERMINATE;
    }

    [[nodiscard]] rq::EvaluationResult Generator::evaluateFloatLiteral(
        rq::Expression & expression, rq::QualifiedType & qtype,
        rq::PreMultiHandle dest) {
      const rq::Symbol &type = qtype.getType();
      RQ_ASSERT(type.getIsFloat(),
                "floating-point literal requires a floating-point type");
      const llvm::fltSemantics &semantics =
          this->getContext().getLlvmFltSemantics(type.getSymbolKind());
      rq::FloatParseResult result =
          rq::parseFloatLiteral(expression.getLiteralText(), semantics);
      if (result.code != rq::NumericResultCode::OK) {
        this->getContext().logErrorNumeric(expression, result.code);
        return rq::EvaluationResult::ERROR;
      }
      if (dest.getIsEmpty()) {
        this->createLiteralTemporary(expression, qtype)
            .construct<rq::ApFloatValue>(std::move(result.float_));
      } else {
        rq::ManualPreValue &slot = rq::dereferencePtr(dest.getItemPtr(0));
        slot.get<rq::ApFloatValue>().llvm_float = std::move(result.float_);
        this->getContext().discardExpression(expression);
      }
      return rq::EvaluationResult::DETERMINATE;
    }

    void Generator::storeIntegerValue(
        rq::Expression & expression, rq::QualifiedType & qtype,
        rq::PreMultiHandle dest, llvm::APInt value) {
      if (dest.getIsEmpty()) {
        this->createLiteralTemporary(expression, qtype)
            .construct<rq::ApIntValue>(std::move(value));
      } else {
        rq::ManualPreValue &slot = rq::dereferencePtr(dest.getItemPtr(0));
        slot.get<rq::ApIntValue>().llvm_int = std::move(value);
        this->getContext().discardExpression(expression);
      }
    }

    [[nodiscard]] rq::ManualPreValue &Generator::createLiteralTemporary(
        rq::Expression & expression, rq::QualifiedType & qtype) {
      const std::size_t temp_i = this->createTemporary(1, qtype);
      rq::ignore_nullptr = expression.resolveTemporary(temp_i);
      return this->getTemporary(temp_i).handle.constructItem(0);
    }

    [[nodiscard]] rq::QualifiedType *Generator::evaluateQtype(
        rq::SymbolTable & host, rq::Expression & expression) {
      if (expression.getKeyword() != rq::Keyword::TEMPORARY_LITERAL) {
        rq::QualifiedType &expected =
            this->getContext().acquireRandomSymbolQtype();
        if (!this->evaluateValue(host, expression, expected, {})) {
          return nullptr;
        }
        if (expression.getKeyword() != rq::Keyword::TEMPORARY_LITERAL) {
          return &this->getContext().acquireIndeterminateQtype();
        }
      }
      const rq::Temporary &temporary =
          this->getTemporary(expression.getTemporaryI());
      const rq::ManualPreValue &slot =
          rq::dereferencePtr(temporary.handle.getItemPtr(0));
      rq::Symbol *symbol_ptr = nullptr;
      switch (slot.get<rq::PreValue>().getKind()) {
      case rq::PreValueKind::ENTITY:
        symbol_ptr = llvm::dyn_cast_or_null<rq::Symbol>(
            slot.get<rq::EntityValue>().entity_ptr);
        break;
      case rq::PreValueKind::PRE_REFLECTION:
        symbol_ptr = slot.get<rq::PreReflectionValue>().getSymbolPtr();
        break;
      default:
        break;
      }
      if (symbol_ptr == nullptr) {
        RQ_UNHANDLED_ERROR("expected a type");
        return nullptr;
      }
      rq::Symbol &symbol = rq::dereferencePtr(symbol_ptr);
      if (!symbol.getIsType()) {
        RQ_UNHANDLED_ERROR("expected a type");
        return nullptr;
      }
      rq::QualifiedType &qtype =
          this->getContext().qualifyTypeIfNotQualifiedType(symbol);
      return &qtype;
    }

  } // namespace rq
