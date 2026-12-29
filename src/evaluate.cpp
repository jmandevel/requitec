#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/literals.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APSInt.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/Support/ConvertUTF.h>

#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <utility>

namespace rq {

[[nodiscard]] rq::EvaluationResult
Generator::evaluateValue(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  RQ_ASSERT(expression.getIsGenerated(), "not generated");
  using K = rq::Keyword;
  switch (expression.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

  // LITERALS
  case K::INTEGER_LITERAL:
    return this->evaluateIntegerLiteral(expression, qtype, dest);
  case K::FLOAT_LITERAL:
    return this->evaluateFloatLiteral(expression, qtype, dest);
  case K::STRING_LITERAL:
    return this->evaluateStringLiteral(host, expression, qtype, dest);
  case K::GLYPH_LITERAL:
    return this->evaluateGlyphLiteral(host, expression, qtype, dest);
  case K::IDENTIFIER_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::REFLECT_LITERAL:
    return rq::EvaluationResult::DETERMINATE;
  case K::STORAGE_LITERAL:
    return this->evaluateStorageLiteral(host, expression, qtype, dest);
  case K::TEMPORARY_LITERAL:
    return rq::EvaluationResult::DETERMINATE;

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
    RQ_UNHANDLED_ERROR("modifier attachment requires a modifier factory");
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    RQ_UNHANDLED_ERROR("qualifier attachment requires a qualifier factory");
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF:
    return this->evaluateAsIdentifierOf(host, expression, qtype, dest);

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return this->evaluateConcatenate(host, expression, qtype, dest);
  case K::INSTANTIATE_JUXT:
    return this->evaluateInstantiateJuxt(host, expression, qtype, dest);
  case K::INSTANTIATE_JUXT_TYPE:
    return this->evaluateJuxtType(host, expression, qtype, dest);

  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    return this->evaluateJuxtRangeOf(expression, qtype, dest);
  case K::INSTANTIATE_TRIP:
    return this->evaluateInstantiateTrip(host, expression, qtype, dest);
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    return this->evaluateTripRangeOf(expression, qtype, dest);

  // ARITHMETIC
  case K::ADD:
    return this->evaluateAdd(host, expression, qtype, dest);
  case K::SUBTRACT:
    return this->evaluateSubtract(host, expression, qtype, dest);
  case K::MULTIPLY:
    return this->evaluateMultiply(host, expression, qtype, dest);
  case K::DIVIDE:
    return this->evaluateDivide(host, expression, qtype, dest);
  case K::MODULUS:
    return this->evaluateModulus(host, expression, qtype, dest);
  case K::WRAPPING_ADD:
    return this->evaluateWrappingAdd(host, expression, qtype, dest);
  case K::WRAPPING_SUBTRACT:
    return this->evaluateWrappingSubtract(host, expression, qtype, dest);
  case K::WRAPPING_MULTIPLY:
    return this->evaluateWrappingMultiply(host, expression, qtype, dest);
  case K::SATURATING_ADD:
    return this->evaluateSaturatingAdd(host, expression, qtype, dest);
  case K::SATURATING_SUBTRACT:
    return this->evaluateSaturatingSubtract(host, expression, qtype, dest);
  case K::SATURATING_MULTIPLY:
    return this->evaluateSaturatingMultiply(host, expression, qtype, dest);
  case K::NEGATE:
    return this->evaluateNegate(host, expression, qtype, dest);

  // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    return this->evaluateAsOf(expression, qtype, dest);
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    return this->evaluateOfOf(expression, qtype, dest);
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    return this->evaluateCastOf(expression, qtype, dest);
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    return this->evaluateBitwiseCastOf(expression, qtype, dest);
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    return this->evaluateSignatureCastOf(expression, qtype, dest);

  // BITWISE
  case K::BITWISE_OR:
    return this->evaluateBitwiseOr(host, expression, qtype, dest);
  case K::BITWISE_AND:
    return this->evaluateBitwiseAnd(host, expression, qtype, dest);
  case K::BITWISE_XOR:
    return this->evaluateBitwiseXor(host, expression, qtype, dest);
  case K::BITWISE_COMPLEMENT:
    return this->evaluateBitwiseComplement(host, expression, qtype, dest);
  case K::BITWISE_SHIFT_LEFT:
    return this->evaluateBitwiseShiftLeft(host, expression, qtype, dest);
  case K::BITWISE_SHIFT_RIGHT:
    return this->evaluateBitwiseShiftRight(host, expression, qtype, dest);
  case K::BITWISE_ROTATE_LEFT:
    return this->evaluateBitwiseRotateLeft(host, expression, qtype, dest);
  case K::BITWISE_ROTATE_RIGHT:
    return this->evaluateBitwiseRotateRight(host, expression, qtype, dest);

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
    return this->evaluateContentOf(expression, qtype, dest);
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    return this->evaluatePtrOf(expression, qtype, dest);
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    return this->evaluateSliceOf(expression, qtype, dest);
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    return this->evaluateProcPtrOf(expression, qtype, dest);
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    return this->evaluateRefOf(expression, qtype, dest);
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    return this->evaluateDataPtrOf(expression, qtype, dest);
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    return this->evaluateMoveOf(expression, qtype, dest);
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    return this->evaluateTakeOf(expression, qtype, dest);
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_UNREACHABLE();
  case K::CALL:
    return this->evaluateCall(expression, qtype, dest);
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    return this->evaluateEmplaceOf(expression, qtype, dest);
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    return this->evaluateInvokeOf(expression, qtype, dest);
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    return this->evaluateComposeOf(expression, qtype, dest);
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    return this->evaluateDecomposeOf(expression, qtype, dest);
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    return this->evaluateAdaptOf(expression, qtype, dest);
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    return this->evaluateInitOf(expression, qtype, dest);
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    return this->evaluateInplaceDestroyOf(expression, qtype, dest);
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    return this->evaluateInplaceInitOf(expression, qtype, dest);

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    return this->evaluateInstantiateWrap(expression, qtype, dest);
  case K::INSTANTIATE_ARRAY:
    return this->evaluateInstantiateArray(expression, qtype, dest);
  case K::INSTANTIATE_STACK_ARRAY:
    return this->evaluateInstantiateStackArray(expression, qtype, dest);
  case K::INSTANTIATE_REF:
    return this->evaluateInstantiateRef(expression, qtype, dest);
  case K::INSTANTIATE_PTR:
    return this->evaluateInstantiatePtr(expression, qtype, dest);
  case K::INSTANTIATE_SLICE:
    return this->evaluateInstantiateSlice(expression, qtype, dest);
  case K::INSTANTIATE_SPLIT:
    return this->evaluateInstantiateSplit(expression, qtype, dest);
  case K::INSTANTIATE_GENERIC:
    return this->evaluateInstantiateGeneric(expression, qtype, dest);
  case K::INSTANTIATE_COMPOSITION:
    return this->evaluateInstantiateComposition(expression, qtype, dest);
  case K::INSTANTIATE_ADAPTION:
    return this->evaluateInstantiateAdaption(expression, qtype, dest);

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return this->evaluateInstantiateTuple(expression, qtype, dest);
  case K::INSTANTIATE_LAYOUT:
    return this->evaluateInstantiateLayout(expression, qtype, dest);
  case K::SPECIALIZE:
    return this->evaluateSpecialize(expression, qtype, dest);

  // PROCS
  case K::INSTANTIATE_SIGNATURE:
    return this->evaluateInstantiateSignature(host, expression, qtype, dest);
  case K::INSTANTIATE_PLACEMENT:
    return this->evaluateInstantiatePlacement(expression, qtype, dest);
  case K::INSTANTIATE_PARAMETER:
    return this->evaluateInstantiateParameter(expression, qtype, dest);
  case K::PROC:
    return this->evaluateProc(expression, qtype, dest);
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
    return this->evaluateCallsite(host, expression, qtype, dest);

  // PARTIAL TYPES
  case K::INTEGER_LITERAL_TYPE:
    return this->evaluateIntegerLiteralType(host, expression, qtype, dest);
  case K::FLOAT_LITERAL_TYPE:
    return this->evaluateFloatLiteralType(host, expression, qtype, dest);
  case K::STRING_LITERAL_TYPE:
    return this->evaluateStringLiteralType(host, expression, qtype, dest);
  case K::GLYPH_LITERAL_TYPE:
    return this->evaluateGlyphLiteralType(host, expression, qtype, dest);
  case K::RANDOM_SYMBOL_TYPE:
    return this->evaluateRandomSymbolType(host, expression, qtype, dest);
  case K::UNINIT_TYPE:
    return this->evaluateUninitType(host, expression, qtype, dest);
  case K::INDETERMINATE_TYPE:
    return this->evaluateIndeterminateType(host, expression, qtype, dest);

  // BUILTIN TYPES
  case K::UNKNOWN:
    return this->evaluateUnknown(host, expression, qtype, dest);
  case K::INFERENCE:
    return this->evaluateInferenceType(host, expression, qtype, dest);
  case K::EXPRESSION:
    return this->evaluateExpressionType(host, expression, qtype, dest);
  case K::EXPRESSION_RANGE_TYPE:
    return this->evaluateExpressionRangeType(host, expression, qtype, dest);
  case K::SYMBOL_RANGE_TYPE:
    return this->evaluateRangeType(host, expression, qtype, dest);
  case K::VOID:
    return this->evaluateVoidType(host, expression, qtype, dest);
  case K::NO_RETURN:
    return this->evaluateNoReturnType(host, expression, qtype, dest);
  case K::BOOL:
    return this->evaluateBoolType(host, expression, qtype, dest);
  case K::HALF:
    return this->evaluateHalfType(host, expression, qtype, dest);
  case K::SINGLE:
    return this->evaluateSingleType(host, expression, qtype, dest);
  case K::DOUBLE:
    return this->evaluateDoubleType(host, expression, qtype, dest);
  case K::QUADRUPLE:
    return this->evaluateQuadrupleType(host, expression, qtype, dest);
  case K::BINARY16:
    return this->evaluateBinary16Type(host, expression, qtype, dest);
  case K::BINARY32:
    return this->evaluateBinary32Type(host, expression, qtype, dest);
  case K::BINARY64:
    return this->evaluateBinary64Type(host, expression, qtype, dest);
  case K::BINARY128:
    return this->evaluateBinary128Type(host, expression, qtype, dest);
  case K::BFLOAT16:
    return this->evaluateBFloat16Type(host, expression, qtype, dest);
  case K::SINT:
    return this->evaluateSIntType(host, expression, qtype, dest);
  case K::UINT:
    return this->evaluateUIntType(host, expression, qtype, dest);
  case K::FSINT:
    return this->evaluateFSIntType(host, expression, qtype, dest);
  case K::FUINT:
    return this->evaluateFUIntType(host, expression, qtype, dest);
  case K::LSINT:
    return this->evaluateLSIntType(host, expression, qtype, dest);
  case K::LUINT:
    return this->evaluateLUIntType(host, expression, qtype, dest);
  case K::SSIZE:
    return this->evaluateSSizeType(host, expression, qtype, dest);
  case K::USIZE:
    return this->evaluateUSizeType(host, expression, qtype, dest);
  case K::SINDEX:
    return this->evaluateSIndexType(host, expression, qtype, dest);
  case K::UINDEX:
    return this->evaluateUIndexType(host, expression, qtype, dest);
  case K::CHAR:
    return this->evaluateCharType(host, expression, qtype, dest);
  case K::ASCII:
    return this->evaluateAsciiType(host, expression, qtype, dest);
  case K::UTF8:
    return this->evaluateUtf8Type(host, expression, qtype, dest);
  case K::UTF32:
    return this->evaluateUtf32Type(host, expression, qtype, dest);

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    return this->evaluateVariadicArgumentsType(host, expression, qtype, dest);
  case K::START_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::START_VARIADIC_ARGUMENT_OF:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    return this->evaluateNextVariadicArgumentOf(host, expression, qtype, dest);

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
    return this->evaluateCheckGlobal(host, expression, qtype, dest);
  case K::CHECK_FRAME:
    return this->evaluateCheckFrame(host, expression, qtype, dest);
  case K::VALIDATE:
    return this->evaluateValidate(host, expression, qtype, dest);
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
    return this->evaluateInstantiateSequenceType(host, expression, qtype, dest);
  case K::WHILST_TYPE:
    return this->evaluateWhilstType(host, expression, qtype, dest);
  case K::DO_TYPE:
    return this->evaluateDoType(host, expression, qtype, dest);
  case K::INSTANTIATE_SEQUENCE:
    return this->evaluateInstantiateSequence(host, expression, qtype, dest);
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
    return this->evaluateImportOf(host, expression, qtype, dest);
  case K::NAMESPACE:
    RQ_UNREACHABLE();
  case K::C:
    return this->evaluateC(host, expression, qtype, dest);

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
    return this->evaluateNoModifier(host, expression, qtype, dest);
  case K::ANCHOR:
    return this->evaluateAnchorModifier(host, expression, qtype, dest);
  case K::INITS:
    return this->evaluateInitsModifier(host, expression, qtype, dest);
  case K::FLANK:
    return this->evaluateFlankModifier(host, expression, qtype, dest);
  case K::OPAQUE:
    return this->evaluateOpaqueModifier(host, expression, qtype, dest);
  case K::PUBLIC:
    return this->evaluatePublicModifier(host, expression, qtype, dest);
  case K::EXPORT:
    return this->evaluateExportModifier(host, expression, qtype, dest);
  case K::PARTIALLY_MUTABLE:
    return this->evaluatePartiallyMutableModifier(host, expression, qtype,
                                                  dest);
  case K::EAGER:
    return this->evaluateEagerModifier(host, expression, qtype, dest);
  case K::LAZY:
    return this->evaluateLazyModifier(host, expression, qtype, dest);
  case K::POST:
    return this->evaluatePostModifier(host, expression, qtype, dest);
  case K::PRE:
    return this->evaluatePreModifier(host, expression, qtype, dest);
  case K::ALIAS:
    return this->evaluateAliasModifier(host, expression, qtype, dest);
  case K::ENUMERATOR:
    return this->evaluateEnumeratorModifier(host, expression, qtype, dest);
  case K::CONCEPT:
    return this->evaluateConceptModifier(host, expression, qtype, dest);
  case K::RUNTIME:
    return this->evaluateRuntimeModifier(host, expression, qtype, dest);
  case K::COMTIME:
    return this->evaluateComtimeModifier(host, expression, qtype, dest);
  case K::ANYTIME:
    return this->evaluateAnytimeModifier(host, expression, qtype, dest);
  case K::STARTUP:
    return this->evaluateStartupModifier(host, expression, qtype, dest);
  case K::SINGLETON:
    return this->evaluateSingletonModifier(host, expression, qtype, dest);
  case K::CAPTURE:
    return this->evaluateCaptureModifier(host, expression, qtype, dest);
  case K::INLINE:
    return this->evaluateInlineModifier(host, expression, qtype, dest);
  case K::PURE:
    return this->evaluatePureModifier(host, expression, qtype, dest);
  case K::MANGLE:
    return this->evaluateMangleModifier(host, expression, qtype, dest);
  case K::PACK:
    return this->evaluatePackModifier(host, expression, qtype, dest);
  case K::LIKELY:
    return this->evaluateLikelyModifier(host, expression, qtype, dest);
  case K::UNLIKELY:
    return this->evaluateUnlikelyModifier(host, expression, qtype, dest);
  case K::DEPRECIATED:
    return this->evaluateDepreciatedModifier(host, expression, qtype, dest);
  case K::EXPERIMENTAL:
    return this->evaluateExperimentalModifier(host, expression, qtype, dest);
  case K::MOVEABLE:
    return this->evaluateMovableModifier(host, expression, qtype, dest);
  case K::COPYABLE:
    return this->evaluateCopyableModifier(host, expression, qtype, dest);
  case K::VARIADIC:
    return this->evaluateVariadicModifier(host, expression, qtype, dest);
  case K::POLYADIC:
    return this->evaluatePolyadicModifier(host, expression, qtype, dest);
  case K::LOCATION:
    return this->evaluateLocationModifier(host, expression, qtype, dest);
  case K::TEMPLATE:
    return this->evaluateTemplateModifier(host, expression, qtype, dest);
  case K::CONSTRAINT:
    return this->evaluateConstraintModifier(host, expression, qtype, dest);
  case K::AUTO:
    return this->evaluateAutoModifier(host, expression, qtype, dest);
  case K::VIRTUAL:
    return this->evaluateVirtualModifier(host, expression, qtype, dest);
  case K::REQUIRE:
    return this->evaluateRequireModifier(host, expression, qtype, dest);
  case K::ENSURE:
    return this->evaluateEnsureModifier(host, expression, qtype, dest);
  case K::INHERENT_ELEMENT_COUNT:
    return this->evaluateInherentElementCountModifier(host, expression, qtype,
                                                      dest);
  case K::INHERENT_AT:
    return this->evaluateInherentAtModifier(host, expression, qtype, dest);
  case K::INHERENT_SLICE:
    return this->evaluateInherentSliceModifier(host, expression, qtype, dest);
  case K::INHERENT_DESTROY:
    return this->evaluateInherentDestroyModifier(host, expression, qtype, dest);
  case K::INHERENT_PEEK:
    return this->evaluateInherentPeekModifier(host, expression, qtype, dest);
  case K::INHERENT_CONSUME:
    return this->evaluateInherentConsumeModifier(host, expression, qtype, dest);
  case K::INHERENT_PROBE:
    return this->evaluateInherentProbeModifier(host, expression, qtype, dest);
  case K::INHERENT_ITERATE:
    return this->evaluateInherentIterateModifier(host, expression, qtype, dest);

  // QUALIFIERS
  case K::NO_MUT:
    return this->evaluateNoMutQualifier(host, expression, qtype, dest);
  case K::PARTIAL_MUT:
    return this->evaluatePartialMutQualifier(host, expression, qtype, dest);
  case K::MUT:
    return this->evaluateMutQualifier(host, expression, qtype, dest);
  case K::NO_BOUND:
    return this->evaluateNoBoundQualifier(host, expression, qtype, dest);
  case K::BOUND:
    return this->evaluateBoundQualifier(host, expression, qtype, dest);
  case K::NO_ALIGN:
    return this->evaluateNoAlignQualifier(host, expression, qtype, dest);
  case K::ALIGN:
    return this->evaluateAlignQualifier(host, expression, qtype, dest);
  case K::NO_UNINIT:
    return this->evaluateNoUninitQualifier(host, expression, qtype, dest);
  case K::UNINIT:
    return this->evaluateUninitQualifier(host, expression, qtype, dest);
  case K::NO_TEXTUAL:
    return this->evaluateNoTextualQualifier(host, expression, qtype, dest);
  case K::TEXTUAL:
    return this->evaluateTextualQualifier(host, expression, qtype, dest);

  // REFLECTIONS
  case K::MODULE:
    RQ_UNREACHABLE();
  case K::MODULE_OF:
    return this->evaluateModuleOf(host, expression, qtype, dest);
  case K::MEMBER_OF:
    return this->evaluateMemberOf(host, expression, qtype, dest);
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF:
    return this->evaluateBakeOf(host, expression, qtype, dest);
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    return this->evaluateByteSizeOf(host, expression, qtype, dest);
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    return this->evaluateBitDepthOf(host, expression, qtype, dest);
  case K::BOUND_OF:
    return this->evaluateBoundOf(host, expression, qtype, dest);
  case K::ALIGN_OF:
    return this->evaluateAlignOf(host, expression, qtype, dest);
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    return this->evaluateElementCountOf(host, expression, qtype, dest);
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    return this->evaluateSnippetOf(host, expression, qtype, dest);
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    return this->evaluateNameOf(host, expression, qtype, dest);
  case K::LINE:
    RQ_UNREACHABLE();
  case K::LINE_OF:
    return this->evaluateLineOf(host, expression, qtype, dest);
  case K::COLUMN:
    RQ_UNREACHABLE();
  case K::COLUMN_OF:
    return this->evaluateColumnOf(host, expression, qtype, dest);
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    return this->evaluateIsOf(host, expression, qtype, dest);
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    return this->evaluateHoldsOf(host, expression, qtype, dest);
  case K::TYPE:
    RQ_UNREACHABLE();
  case K::TYPE_OF:
    return this->evaluateTypeOf(host, expression, qtype, dest);
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    return this->evaluateHasMemberOf(host, expression, qtype, dest);
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    return this->evaluateHasOf(host, expression, qtype, dest);
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    return this->evaluateGetOf(host, expression, qtype, dest);
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    return this->evaluateSignatureOf(host, expression, qtype, dest);
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    return this->evaluateSynonymOf(host, expression, qtype, dest);
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    return this->evaluateAtOf(host, expression, qtype, dest);
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    return this->evaluatePeekOf(host, expression, qtype, dest);
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    return this->evaluateProbeOf(host, expression, qtype, dest);
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    return this->evaluateIterateOf(host, expression, qtype, dest);
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    return this->evaluateUnderlyingValueOf(host, expression, qtype, dest);
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    return this->evaluateUnderlyingTypeOf(host, expression, qtype, dest);
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF:
    return this->evaluateReflectOf(host, expression, qtype, dest);
  case K::STORAGE:
    RQ_UNREACHABLE();
  case K::STORAGE_OF:
    return this->evaluateStorageOf(host, expression, qtype, dest);
  case K::EAGER_OF:
    return this->evaluateEagerOf(host, expression, qtype, dest);
  case K::OVERLOAD:
    RQ_UNREACHABLE();
  case K::OVERLOAD_OF:
    return this->evaluateOverloadOf(host, expression, qtype, dest);
  case K::INHERENT_ELEMENT_COUNT_OF:
    return this->evaluateInherentElementCountOf(host, expression, qtype, dest);
  case K::INHERENT_AT_OF:
    return this->evaluateInherentAtOf(host, expression, qtype, dest);
  case K::INHERENT_SLICE_OF:
    return this->evaluateInherentSliceOf(host, expression, qtype, dest);
  case K::INHERENT_DESTROY_OF:
    return this->evaluateInherentDestroyOf(host, expression, qtype, dest);
  case K::INHERENT_PEEK_OF:
    return this->evaluateInherentPeekOf(host, expression, qtype, dest);
  case K::INHERENT_CONSUME_OF:
    return this->evaluateInherentConsumeOf(host, expression, qtype, dest);
  case K::INHERENT_PROBE_OF:
    return this->evaluateInherentProbeOf(host, expression, qtype, dest);
  case K::INHERENT_ITERATE_OF:
    return this->evaluateInherentIterateOf(host, expression, qtype, dest);
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    return this->evaluatePolymorphOf(host, expression, qtype, dest);
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    return this->evaluateSynonymWithUidOf(host, expression, qtype, dest);
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    return this->evaluateParameterRangeOf(host, expression, qtype, dest);
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    return this->evaluateNextAfterOf(host, expression, qtype, dest);
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    return this->evaluateOverloadRangeOf(host, expression, qtype, dest);
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    return this->evaluateSpecializationRangeOf(host, expression, qtype, dest);
  case K::TEMPLATE_OF:
    return this->evaluateTemplateOf(host, expression, qtype, dest);
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    return this->evaluateTemplateRangeOf(host, expression, qtype, dest);
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    return this->evaluateConstructorRangeOf(host, expression, qtype, dest);
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    return this->evaluateResolveTemplateOf(host, expression, qtype, dest);
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    return this->evaluateResolveProcOf(host, expression, qtype, dest);
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    return this->evaluateResolveAdapterOf(host, expression, qtype, dest);

  // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    return this->evaluateAnyConcept(host, expression, qtype, dest);
  case K::TYPE_CONCEPT:
    return this->evaluateTypeConcept(host, expression, qtype, dest);
  case K::COMTIME_CONCEPT:
    return this->evaluateComtimeConcept(host, expression, qtype, dest);
  case K::RUNTIME_CONCEPT:
    return this->evaluateRuntimeConcept(host, expression, qtype, dest);
  case K::ANYTIME_CONCEPT:
    return this->evaluateAnytimeConcept(host, expression, qtype, dest);
  case K::ITERATOR_CONCEPT:
    return this->evaluateIteratorConcept(host, expression, qtype, dest);
  case K::ROUTE_CONCEPT:
    return this->evaluateRouteConcept(host, expression, qtype, dest);
  case K::FIGURATIVE_CONCEPT:
    return this->evaluateFigurativeConcept(host, expression, qtype, dest);
  case K::REFLECTION_CONCEPT:
    return this->evaluateReflectionConcept(host, expression, qtype, dest);
  case K::PRIMITIVE_CONCEPT:
    return this->evaluatePrimitiveConcept(host, expression, qtype, dest);
  case K::FITTING_PRIMITIVE_CONCEPT:
    return this->evaluateFittingPrimitiveConcept(host, expression, qtype, dest);
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    return this->evaluatePlatformPrimitiveConcept(host, expression, qtype,
                                                  dest);
  case K::STANDARD_PRIMITIVE_CONCEPT:
    return this->evaluateStandardPrimitiveConcept(host, expression, qtype,
                                                  dest);
  case K::SCALED_PRIMITIVE_CONCEPT:
    return this->evaluateScaledPrimitiveConcept(host, expression, qtype, dest);
  case K::SIGNED_CONCEPT:
    return this->evaluateSignedConcept(host, expression, qtype, dest);
  case K::UNSIGNED_CONCEPT:
    return this->evaluateUnsignedConcept(host, expression, qtype, dest);
  case K::INT_CONCEPT:
    return this->evaluateIntConcept(host, expression, qtype, dest);
  case K::EXACT_INT_CONCEPT:
    return this->evaluateExactIntConcept(host, expression, qtype, dest);
  case K::FAST_INT_CONCEPT:
    return this->evaluateFastIntConcept(host, expression, qtype, dest);
  case K::LEAST_INT_CONCEPT:
    return this->evaluateLeastIntConcept(host, expression, qtype, dest);
  case K::FLOAT_CONCEPT:
    return this->evaluateFloatConcept(host, expression, qtype, dest);
  case K::BINARY_CONCEPT:
    return this->evaluateBinaryConcept(host, expression, qtype, dest);
  case K::BFLOAT_CONCEPT:
    return this->evaluateBFloatConcept(host, expression, qtype, dest);
  case K::GLYPH_CONCEPT:
    return this->evaluateGlyphConcept(host, expression, qtype, dest);
  case K::CONCEPT_CONCEPT:
    return this->evaluateConceptConcept(host, expression, qtype, dest);
  case K::SUBSYMBOL_CONCEPT:
    return this->evaluateSubsymbolConcept(host, expression, qtype, dest);
  case K::ARRAY_CONCEPT:
    return this->evaluateArrayConcept(host, expression, qtype, dest);
  case K::STACK_ARRAY_CONCEPT:
    return this->evaluateStackArrayConcept(host, expression, qtype, dest);
  case K::REF_CONCEPT:
    return this->evaluateRefConcept(host, expression, qtype, dest);
  case K::PTR_CONCEPT:
    return this->evaluatePtrConcept(host, expression, qtype, dest);
  case K::SLICE_CONCEPT:
    return this->evaluateSliceConcept(host, expression, qtype, dest);
  case K::SPLIT_CONCEPT:
    return this->evaluateSplitConcept(host, expression, qtype, dest);
  case K::COMPOSITION_CONCEPT:
    return this->evaluateCompositionConcept(host, expression, qtype, dest);
  case K::ADAPTION_CONCEPT:
    return this->evaluateAdaptionConcept(host, expression, qtype, dest);
  case K::MODULE_CONCEPT:
    return this->evaluateModuleConcept(host, expression, qtype, dest);
  case K::IMPORT_CONCEPT:
    return this->evaluateImportConcept(host, expression, qtype, dest);
  case K::PORTAL_CONCEPT:
    return this->evaluatePortalConcept(host, expression, qtype, dest);
  case K::REALIZATION_CONCEPT:
    return this->evaluateRealizationConcept(host, expression, qtype, dest);
  case K::CONFORMITY_CONCEPT:
    return this->evaluateConformityConcept(host, expression, qtype, dest);
  case K::TRIP_CONCEPT:
    return this->evaluateTripConcept(host, expression, qtype, dest);
  case K::JUXT_CONCEPT:
    return this->evaluateJuxtConcept(host, expression, qtype, dest);
  case K::SEQUENCE_CONCEPT:
    return this->evaluateSequenceConcept(host, expression, qtype, dest);
  case K::INTERVAL_CONCEPT:
    return this->evaluateIntervalConcept(host, expression, qtype, dest);
  case K::INFINITE_SEQUENCE_CONCEPT:
    return this->evaluateInfiniteSequenceConcept(host, expression, qtype, dest);
  case K::FINITE_SEQUENCE_CONCEPT:
    return this->evaluateFiniteSequenceConcept(host, expression, qtype, dest);
  case K::EAGER_DECLARATION_CONCEPT:
    return this->evaluateEagerDeclarationConcept(host, expression, qtype, dest);
  case K::ANCHOR_CONCEPT:
    return this->evaluateAnchorConcept(host, expression, qtype, dest);
  case K::ENUMERATOR_CONCEPT:
    return this->evaluateEnumeratorConcept(host, expression, qtype, dest);
  case K::VARIABLE_CONCEPT:
    return this->evaluateVariableConcept(host, expression, qtype, dest);
  case K::EAGER_VARIABLE_CONCEPT:
    return this->evaluateEagerVariableConcept(host, expression, qtype, dest);
  case K::POST_EAGER_VARIABLE_CONCEPT:
    return this->evaluatePostEagerVariableConcept(host, expression, qtype,
                                                  dest);
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    return this->evaluatePreEagerVariableConcept(host, expression, qtype, dest);
  case K::PARAMETER_CONCEPT:
    return this->evaluateParameterConcept(host, expression, qtype, dest);
  case K::SIGNATURE_PARAMETER_CONCEPT:
    return this->evaluateSignatureParameterConcept(host, expression, qtype,
                                                   dest);
  case K::LAYOUT_PARAMETER_CONCEPT:
    return this->evaluateLayoutParameterConcept(host, expression, qtype, dest);
  case K::PARAMETER_LIST_CONCEPT:
    return this->evaluateParameterListConcept(host, expression, qtype, dest);
  case K::SIGNATURE_CONCEPT:
    return this->evaluateSignatureConcept(host, expression, qtype, dest);
  case K::LAYOUT_CONCEPT:
    return this->evaluateLayoutConcept(host, expression, qtype, dest);
  case K::PLACEMENT_CONCEPT:
    return this->evaluatePlacementConcept(host, expression, qtype, dest);
  case K::SYNONYM_CONCEPT:
    return this->evaluateSynonymConcept(host, expression, qtype, dest);
  case K::SYMBOL_TABLE_CONCEPT:
    return this->evaluateSymbolTableConcept(host, expression, qtype, dest);
  case K::NAMESPACE_CONCEPT:
    return this->evaluateNamespaceConcept(host, expression, qtype, dest);
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    return this->evaluateEagerScopingStatementConcept(host, expression, qtype,
                                                      dest);
  case K::IF_STATEMENT_CONCEPT:
    return this->evaluateIfStatementConcept(host, expression, qtype, dest);
  case K::ELSE_IF_STATEMENT_CONCEPT:
    return this->evaluateElseIfStatementConcept(host, expression, qtype, dest);
  case K::ELSE_STATEMENT_CONCEPT:
    return this->evaluateElseStatementConcept(host, expression, qtype, dest);
  case K::SWITCH_STATEMENT_CONCEPT:
    return this->evaluateSwitchStatementConcept(host, expression, qtype, dest);
  case K::CASE_STATEMENT_CONCEPT:
    return this->evaluateCaseStatementConcept(host, expression, qtype, dest);
  case K::FOR_STATEMENT_CONCEPT:
    return this->evaluateForStatementConcept(host, expression, qtype, dest);
  case K::WHILE_STATEMENT_CONCEPT:
    return this->evaluateWhileStatementConcept(host, expression, qtype, dest);
  case K::SCOPE_STATEMENT_CONCEPT:
    return this->evaluateScopeStatementConcept(host, expression, qtype, dest);
  case K::IMPLEMENTATION_CONCEPT:
    return this->evaluateImplementationConcept(host, expression, qtype, dest);
  case K::OVERLOAD_CONCEPT:
    return this->evaluateOverloadConcept(host, expression, qtype, dest);
  case K::SPECIALIZATION_CONCEPT:
    return this->evaluateSpecializationConcept(host, expression, qtype, dest);
  case K::TEMPLATE_CONCEPT:
    return this->evaluateTemplateConcept(host, expression, qtype, dest);
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    return this->evaluateClassImplementationConcept(host, expression, qtype,
                                                    dest);
  case K::CLASS_OVERLOAD_CONCEPT:
    return this->evaluateClassOverloadConcept(host, expression, qtype, dest);
  case K::CLASS_SPECIALIZATION_CONCEPT:
    return this->evaluateClassSpecializationConcept(host, expression, qtype,
                                                    dest);
  case K::CLASS_TEMPLATE_CONCEPT:
    return this->evaluateClassTemplateConcept(host, expression, qtype, dest);
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    return this->evaluateEnumImplementationConcept(host, expression, qtype,
                                                   dest);
  case K::ENUM_OVERLOAD_CONCEPT:
    return this->evaluateEnumOverloadConcept(host, expression, qtype, dest);
  case K::ENUM_SPECIALIZATION_CONCEPT:
    return this->evaluateEnumSpecializationConcept(host, expression, qtype,
                                                   dest);
  case K::ENUM_TEMPLATE_CONCEPT:
    return this->evaluateEnumTemplateConcept(host, expression, qtype, dest);
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    return this->evaluateInterfaceImplementationConcept(host, expression, qtype,
                                                        dest);
  case K::INTERFACE_OVERLOAD_CONCEPT:
    return this->evaluateInterfaceOverloadConcept(host, expression, qtype,
                                                  dest);
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    return this->evaluateInterfaceSpecializationConcept(host, expression, qtype,
                                                        dest);
  case K::INTERFACE_TEMPLATE_CONCEPT:
    return this->evaluateInterfaceTemplateConcept(host, expression, qtype,
                                                  dest);
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    return this->evaluateAdapterImplementationConcept(host, expression, qtype,
                                                      dest);
  case K::ADAPTER_OVERLOAD_CONCEPT:
    return this->evaluateAdapterOverloadConcept(host, expression, qtype, dest);
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    return this->evaluateAdapterSpecializationConcept(host, expression, qtype,
                                                      dest);
  case K::ADAPTER_TEMPLATE_CONCEPT:
    return this->evaluateAdapterTemplateConcept(host, expression, qtype, dest);
  case K::PROC_IMPLEMENTATION_CONCEPT:
    return this->evaluateProcImplementationConcept(host, expression, qtype,
                                                   dest);
  case K::PROC_OVERLOAD_CONCEPT:
    return this->evaluateProcOverloadConcept(host, expression, qtype, dest);
  case K::PROC_SPECIALIZATION_CONCEPT:
    return this->evaluateProcSpecializationConcept(host, expression, qtype,
                                                   dest);
  case K::PROC_TEMPLATE_CONCEPT:
    return this->evaluateProcTemplateConcept(host, expression, qtype, dest);
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return this->evaluateLazyVariableImplementationConcept(host, expression,
                                                           qtype, dest);
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    return this->evaluateLazyVariableOverloadConcept(host, expression, qtype,
                                                     dest);
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return this->evaluateLazyVariableSpecializationConcept(host, expression,
                                                           qtype, dest);
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return this->evaluateLazyVariableTemplateConcept(host, expression, qtype,
                                                     dest);
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    return this->evaluateAliasImplementationConcept(host, expression, qtype,
                                                    dest);
  case K::ALIAS_OVERLOAD_CONCEPT:
    return this->evaluateAliasOverloadConcept(host, expression, qtype, dest);
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    return this->evaluateAliasSpecializationConcept(host, expression, qtype,
                                                    dest);
  case K::ALIAS_TEMPLATE_CONCEPT:
    return this->evaluateAliasTemplateConcept(host, expression, qtype, dest);
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    return this->evaluateConceptImplementationConcept(host, expression, qtype,
                                                      dest);
  case K::CONCEPT_OVERLOAD_CONCEPT:
    return this->evaluateConceptOverloadConcept(host, expression, qtype, dest);
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    return this->evaluateConceptSpecializationConcept(host, expression, qtype,
                                                      dest);
  case K::CONCEPT_TEMPLATE_CONCEPT:
    return this->evaluateConceptTemplateConcept(host, expression, qtype, dest);
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    return this->evaluateVariantImplementationConcept(host, expression, qtype,
                                                      dest);
  case K::VARIANT_OVERLOAD_CONCEPT:
    return this->evaluateVariantOverloadConcept(host, expression, qtype, dest);
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    return this->evaluateVariantSpecializationConcept(host, expression, qtype,
                                                      dest);
  case K::VARIANT_TEMPLATE_CONCEPT:
    return this->evaluateVariantTemplateConcept(host, expression, qtype, dest);
  case K::ATTRIBUTE_CONCEPT:
    return this->evaluateAttributeConcept(host, expression, qtype, dest);
  case K::MODIFIER_CONCEPT:
    return this->evaluateModifierConcept(host, expression, qtype, dest);
  case K::ANCHOR_MODIFIER_CONCEPT:
    return this->evaluateAnchorModifierConcept(host, expression, qtype, dest);
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    return this->evaluateForkedInitializationModifierConcept(host, expression,
                                                             qtype, dest);
  case K::CONTAINER_MODIFIER_CONCEPT:
    return this->evaluateContainerModifierConcept(host, expression, qtype,
                                                  dest);
  case K::VISIBILITY_MODIFIER_CONCEPT:
    return this->evaluateVisibilityModifierConcept(host, expression, qtype,
                                                   dest);
  case K::ACCESS_MODIFIER_CONCEPT:
    return this->evaluateAccessModifierConcept(host, expression, qtype, dest);
  case K::MUTABILITY_MODIFIER_CONCEPT:
    return this->evaluateMutabilityModifierConcept(host, expression, qtype,
                                                   dest);
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    return this->evaluateEvaluationTimeModifierConcept(host, expression, qtype,
                                                       dest);
  case K::DIALECT_MODIFIER_CONCEPT:
    return this->evaluateDialectModifierConcept(host, expression, qtype, dest);
  case K::TENURE_MODIFIER_CONCEPT:
    return this->evaluateTenureModifierConcept(host, expression, qtype, dest);
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return this->evaluateInitializationTimeModifierConcept(host, expression,
                                                           qtype, dest);
  case K::CLOSURE_MODIFIER_CONCEPT:
    return this->evaluateClosureModifierConcept(host, expression, qtype, dest);
  case K::LINKAGE_MODIFIER_CONCEPT:
    return this->evaluateLinkageModifierConcept(host, expression, qtype, dest);
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return this->evaluateSideEffectsModifierConcept(host, expression, qtype,
                                                    dest);
  case K::MANGLE_MODIFIER_CONCEPT:
    return this->evaluateMangleModifierConcept(host, expression, qtype, dest);
  case K::PACK_MODIFIER_CONCEPT:
    return this->evaluatePackModifierConcept(host, expression, qtype, dest);
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    return this->evaluateBranchTrendModifierConcept(host, expression, qtype,
                                                    dest);
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return this->evaluateSupportNoticeModifierConcept(host, expression, qtype,
                                                      dest);
  case K::MOVABLE_MODIFIER_CONCEPT:
    return this->evaluateMovableModifierConcept(host, expression, qtype, dest);
  case K::COPYABLE_MODIFIER_CONCEPT:
    return this->evaluateCopyableModifierConcept(host, expression, qtype, dest);
  case K::VARIADIC_MODIFIER_CONCEPT:
    return this->evaluateVariadicModifierConcept(host, expression, qtype, dest);
  case K::POLYADIC_MODIFIER_CONCEPT:
    return this->evaluatePolyadicModifierConcept(host, expression, qtype, dest);
  case K::OFFSET_MODIFIER_CONCEPT:
    return this->evaluateOffsetModifierConcept(host, expression, qtype, dest);
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return this->evaluateLazyDeclarationModifierConcept(host, expression, qtype,
                                                        dest);
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    return this->evaluateConstraintModifierConcept(host, expression, qtype,
                                                   dest);
  case K::DEDUCTION_MODIFIER_CONCEPT:
    return this->evaluateDeductionModifierConcept(host, expression, qtype,
                                                  dest);
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    return this->evaluateVirtualityModifierConcept(host, expression, qtype,
                                                   dest);
  case K::REQUIRE_MODIFIER_CONCEPT:
    return this->evaluateRequireModifierConcept(host, expression, qtype, dest);
  case K::ENSURE_MODIFIER_CONCEPT:
    return this->evaluateEnsureModifierConcept(host, expression, qtype, dest);
  case K::INHERENT_MODIFIER_CONCEPT:
    return this->evaluateInherentModifierConcept(host, expression, qtype, dest);
  case K::QUALIFIER_CONCEPT:
    return this->evaluateQualifierConcept(host, expression, qtype, dest);
  case K::MUT_QUALIFIER_CONCEPT:
    return this->evaluateMutQualifierConcept(host, expression, qtype, dest);
  case K::BOUND_QUALIFIER_CONCEPT:
    return this->evaluateBoundQualifierConcept(host, expression, qtype, dest);
  case K::ALIGN_QUALIFIER_CONCEPT:
    return this->evaluateAlignQualifierConcept(host, expression, qtype, dest);
  case K::UNINIT_QUALIFIER_CONCEPT:
    return this->evaluateUninitQualifierConcept(host, expression, qtype, dest);
  case K::TEXTUAL_QUALIFIER_CONCEPT:
    return this->evaluateTextualQualifierConcept(host, expression, qtype, dest);
  case K::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateIntegerLiteral(rq::Expression &expression,
                                  rq::QualifiedType &qtype,
                                  rq::PreMultiHandle dest) {
  const rq::Symbol &type = qtype.getType();
  RQ_ASSERT(type.getIsNumeric() && !type.getIsContextual(),
            "integer literal requires a concrete numeric type");
  if (type.getIsFloat()) {
    return this->evaluateFloatLiteral(expression, qtype, dest);
  }
  std::size_t depth = this->getContext().getDepth(type);
  llvm::APSInt value(depth, !type.getIsSigned());
  const rq::NumericResultCode code =
      rq::getNumericValue(expression.getLiteralText(), value);
  if (code != rq::NumericResultCode::OK) {
    this->getContext().logErrorNumeric(expression, code);
    return rq::EvaluationResult::ERROR;
  }
  this->storeIntegerValue(expression, qtype, dest, std::move(value));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateFloatLiteral(rq::Expression &expression,
                                rq::QualifiedType &qtype,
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

[[nodiscard]] rq::EvaluationResult Generator::evaluateStringLiteral(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  const rq::Symbol &type = qtype.getType();
  RQ_ASSERT(
      type.getIsWrap() && type.getIsSlice() &&
          rq::getHasAll(qtype.getFlags(), rq::QualifierFuseFlags::TEXTUAL),
      "string literal requires a textual slice");
  const rq::Symbol &element = llvm::cast<rq::Wrap>(type).getWrapped().getType();
  if (element.getSymbolKind() != rq::SymbolKind::UTF8_TYPE) {
    RQ_TODO_IMPLEMENTATION();
  }
  std::string value;
  const rq::StringResultCode code =
      rq::parseStringLiteral(expression.getLiteralText(), value);
  if (code != rq::StringResultCode::OK) {
    RQ_UNHANDLED_ERROR("invalid string literal");
  }
  auto bytes = std::make_unique<std::byte[]>(value.size() + 1);
  std::memcpy(bytes.get(), value.data(), value.size());
  if (dest.getIsEmpty()) {
    this->createLiteralTemporary(expression, qtype)
        .construct<rq::ContiguousArrayValue>(std::move(bytes), value.size());
  } else {
    rq::ManualPreValue &slot = rq::dereferencePtr(dest.getItemPtr(0));
    auto &array = slot.get<rq::ContiguousArrayValue>();
    array.uptr = std::move(bytes);
    array.size = value.size();
    this->getContext().discardExpression(expression);
  }
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateGlyphLiteral(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  const rq::Symbol &type = qtype.getType();
  RQ_ASSERT(type.getIsGlyph(), "glyph literal requires a glyph type");
  if (type.getSymbolKind() != rq::SymbolKind::UTF32_TYPE) {
    RQ_TODO_IMPLEMENTATION();
  }
  char32_t scalar = 0;
  if (rq::parseGlyphLiteral(expression.getLiteralText(), scalar) !=
      rq::StringResultCode::OK) {
    RQ_UNHANDLED_ERROR("invalid glyph literal");
  }
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(32, scalar));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateStorageLiteral(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = qtype;
  rq::Entity &storage = expression.getStorage();
  if (llvm::isa<rq::PostEagerVariable>(storage)) {
    return rq::EvaluationResult::INDETERMINATE;
  }
  auto *variable_ptr = llvm::dyn_cast<rq::PreEagerVariable>(&storage);
  if (variable_ptr == nullptr || !dest.getIsEmpty()) {
    RQ_TODO_IMPLEMENTATION();
  }
  rq::PreEagerVariable &variable = rq::dereferencePtr(variable_ptr);
  const rq::PreMultiHandle handle = variable.getValueHandle();
  if (handle.getIsEmpty() || handle.getWasRemoved()) {
    RQ_UNHANDLED_ERROR("storage has no value");
  }
  rq::QualifiedType &type = rq::dereferencePtr(variable.getQualifiedTypePtr());
  const std::size_t temp_i = this->createTemporary(handle.getCount(), type);
  rq::PreMultiHandle temporary = this->getTemporary(temp_i).handle;
  for (std::size_t i = 0; i < handle.getCount(); ++i) {
    const rq::ManualPreValue &source = rq::dereferencePtr(handle.getItemPtr(i));
    rq::ManualPreValue &target = temporary.constructItem(i);
    switch (source.get<rq::PreValue>().getKind()) {
    case rq::PreValueKind::AP_INT:
      target.construct<rq::ApIntValue>(source.get<rq::ApIntValue>().llvm_int);
      break;
    case rq::PreValueKind::AP_FLOAT:
      target.construct<rq::ApFloatValue>(
          source.get<rq::ApFloatValue>().llvm_float);
      break;
    case rq::PreValueKind::ENTITY:
      target.construct<rq::EntityValue>(source.get<rq::EntityValue>());
      break;
    case rq::PreValueKind::CONTIGUOUS_ARRAY:
      target.construct<rq::ContiguousArrayValue>(
          source.get<rq::ContiguousArrayValue>());
      break;
    case rq::PreValueKind::UNSET:
      RQ_UNHANDLED_ERROR("storage has an uninitialized value");
    default:
      RQ_TODO_IMPLEMENTATION();
    }
  }
  rq::ignore_nullptr = expression.resolveTemporary(temp_i);
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLogicalAnd(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  return this->evaluateLogicalChain(host, expression, qtype, dest, false);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLogicalOr(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  return this->evaluateLogicalChain(host, expression, qtype, dest, true);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLogicalComplement(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  bool value;
  const auto result =
      this->evaluateBooleanOperand(host, expression.getBranch(), value);
  if (result != rq::EvaluationResult::DETERMINATE) {
    return result;
  }
  this->getContext().discardExpressionForest(expression.popBranchPtr());
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(1, !value));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLogicalChain(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest, bool stop_value) {
  using ER = rq::EvaluationResult;
  bool value = !stop_value;
  ER chain_result = ER::DETERMINATE;
  for (rq::Expression &operand : expression.getBranchSubrange()) {
    bool operand_value;
    const ER result =
        this->evaluateBooleanOperand(host, operand, operand_value);
    if (result == ER::ERROR) {
      return result;
    }
    if (value == stop_value || chain_result == ER::INDETERMINATE) {
      continue;
    }
    chain_result = result;
    if (result == ER::DETERMINATE) {
      value = operand_value;
    }
  }
  if (chain_result == ER::INDETERMINATE) {
    return chain_result;
  }
  this->getContext().discardExpressionForest(expression.popBranchPtr());
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(1, value));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBooleanOperand(rq::SymbolTable &host,
                                  rq::Expression &operand, bool &out_value) {
  rq::QualifiedType &type = this->getContext().acquireBooleanQtype();
  const auto result = this->evaluateValue(host, operand, type, {});
  if (result != rq::EvaluationResult::DETERMINATE) {
    return result;
  }
  const rq::Temporary &temporary = this->getTemporary(operand.getTemporaryI());
  const rq::ManualPreValue &slot =
      rq::dereferencePtr(temporary.handle.getItemPtr(0));
  RQ_ASSERT(slot.get<rq::PreValue>().getKind() == rq::PreValueKind::AP_INT,
            "Boolean must be stored as an integer");
  out_value = !slot.get<rq::ApIntValue>().llvm_int.isZero();
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateGreater(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateGreaterEqual(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLess(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLessEqual(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateEqual(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateNotEqual(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateComparison(host, expression, qtype, dest);
}

[[nodiscard]] bool
Generator::comparisonHolds(rq::Keyword op,
                           llvm::APFloat::cmpResult order) const {
  using F = llvm::APFloat;
  using K = rq::Keyword;
  switch (op) {
  case K::GREATER:
    return order == F::cmpGreaterThan;
  case K::GREATER_EQUAL:
    return order == F::cmpGreaterThan || order == F::cmpEqual;
  case K::LESS:
    return order == F::cmpLessThan;
  case K::LESS_EQUAL:
    return order == F::cmpLessThan || order == F::cmpEqual;
  case K::EQUAL:
    return order == F::cmpEqual;
  case K::NOT_EQUAL:
    return order != F::cmpEqual;
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] llvm::APFloat::cmpResult
Generator::compareValues(const rq::ManualPreValue &lhs,
                         const rq::ManualPreValue &rhs,
                         const rq::Symbol &type) const {
  using F = llvm::APFloat;
  if (type.getIsFloat()) {
    return lhs.get<rq::ApFloatValue>().llvm_float.compare(
        rhs.get<rq::ApFloatValue>().llvm_float);
  }
  const llvm::APInt &a = lhs.get<rq::ApIntValue>().llvm_int;
  const llvm::APInt &b = rhs.get<rq::ApIntValue>().llvm_int;
  if (a == b) {
    return F::cmpEqual;
  }
  bool less;
  if (type.getIsSigned()) {
    less = a.slt(b);
  } else {
    less = a.ult(b);
  }
  if (less) {
    return F::cmpLessThan;
  }
  return F::cmpGreaterThan;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateComparison(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  rq::QualifiedType *common_ptr = nullptr;
  bool has_indeterminate_operand = false;
  for (rq::Expression &operand : expression.getBranchSubrange()) {
    rq::QualifiedType *operand_ptr = this->deduceType(host, operand);
    if (operand_ptr == nullptr) {
      return rq::EvaluationResult::ERROR;
    }
    rq::QualifiedType &operand_type = rq::dereferencePtr(operand_ptr);
    if (operand_type.getType().getSymbolKind() ==
        rq::SymbolKind::INDETERMINATE_TYPE) {
      has_indeterminate_operand = true;
      continue;
    }
    if (common_ptr == nullptr) {
      common_ptr = operand_ptr;
    } else {
      common_ptr = this->getCommonElementType(rq::dereferencePtr(common_ptr),
                                              operand_type);
      if (common_ptr == nullptr) {
        RQ_UNHANDLED_ERROR("comparison operands have incompatible types");
      }
    }
  }
  if (has_indeterminate_operand) {
    return rq::EvaluationResult::INDETERMINATE;
  }
  rq::QualifiedType *operand_type_ptr =
      this->completeQualifiedType(rq::dereferencePtr(common_ptr));
  if (operand_type_ptr == nullptr) {
    return rq::EvaluationResult::ERROR;
  }
  rq::QualifiedType &operand_type = rq::dereferencePtr(operand_type_ptr);
  const rq::Symbol &type = operand_type.getType();
  const rq::Keyword op = expression.getKeyword();
  const bool boolean_equality =
      type.getSymbolKind() == rq::SymbolKind::BOOLEAN_TYPE &&
      (op == rq::Keyword::EQUAL || op == rq::Keyword::NOT_EQUAL);
  if (!type.getIsNumeric() && !type.getIsGlyph() && !boolean_equality) {
    RQ_TODO_IMPLEMENTATION();
  }
  const rq::ManualPreValue *previous_ptr = nullptr;
  bool value = true;
  for (rq::Expression &operand : expression.getBranchSubrange()) {
    const auto result = this->evaluateValue(host, operand, operand_type, {});
    if (result != rq::EvaluationResult::DETERMINATE) {
      return result;
    }
    const rq::Temporary &temporary =
        this->getTemporary(operand.getTemporaryI());
    const rq::ManualPreValue &current =
        rq::dereferencePtr(temporary.handle.getItemPtr(0));
    if (previous_ptr != nullptr) {
      const rq::ManualPreValue &previous = rq::dereferencePtr(previous_ptr);
      if (!this->comparisonHolds(
              op, this->compareValues(previous, current, type))) {
        value = false;
        break;
      }
    }
    previous_ptr = &current;
  }
  this->getContext().discardExpressionForest(expression.popBranchPtr());
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(1, value));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateExtensionType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using S = rq::SymbolKind;
  rq::Context &context = this->getContext();
  rq::Expression &base = expression.getBranch();
  rq::Name receiver_name;
  rq::QualifiedType *receiver_type_ptr =
      this->evaluateSignatureBindingType(host, base.getNext(), receiver_name);
  if (receiver_type_ptr == nullptr) {
    return rq::EvaluationResult::ERROR;
  }
  const rq::QualifiedType &initial_receiver_type =
      rq::dereferencePtr(receiver_type_ptr);
  if (initial_receiver_type.getType().getSymbolKind() == S::INFERENCE_TYPE) {
    receiver_type_ptr = nullptr;
    for (rq::SymbolTable &scope : host.getInclusiveAscendingSubrange()) {
      if (scope.getIsClassImplementation()) {
        receiver_type_ptr = &context.acquireQualifiedType(
            scope, initial_receiver_type.getFlags(),
            initial_receiver_type.getBound(),
            initial_receiver_type.getAlignment());
        break;
      }
    }
    if (receiver_type_ptr == nullptr) {
      RQ_UNHANDLED_ERROR("cannot infer a receiver outside a class scope");
    }
  }
  rq::QualifiedType *base_type_ptr = this->evaluateQtype(host, base);
  if (base_type_ptr == nullptr) {
    return rq::EvaluationResult::ERROR;
  }
  rq::Symbol &base_type = rq::dereferencePtr(base_type_ptr).getType();
  if (base_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return rq::EvaluationResult::INDETERMINATE;
  }
  auto *signature_ptr = llvm::dyn_cast<rq::SignatureType>(&base_type);
  if (signature_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("extension requires a signature without a receiver");
  }
  rq::SignatureType &base_signature = rq::dereferencePtr(signature_ptr);
  if (base_signature.getReceiverPtr() != nullptr) {
    RQ_UNHANDLED_ERROR("extension requires a signature without a receiver");
  }
  rq::QualifiedType &receiver_type = rq::dereferencePtr(receiver_type_ptr);
  if (receiver_type.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return rq::EvaluationResult::INDETERMINATE;
  }
  rq::SignatureParameter &receiver = context.acquireSignatureParameter(
      nullptr, receiver_name, receiver_type, rq::ModifierFuseFlags::NONE,
      rq::ParameterInfoFlags::NONE, nullptr, 0);
  rq::SignatureType &signature = context.acquireSignatureType(
      base_signature._first_ptr, base_signature.getReturnType(),
      base_signature.getReturnName(), &receiver);
  context.discardExpressionForest(expression.resolveReflection(signature));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateConformity(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  rq::Expression &adapter_expression = expression.getBranch();
  rq::Symbol *adapter_symbol_ptr = nullptr;
  const ER adapter_result = this->evaluateReflectedSymbol(
      host, adapter_expression, adapter_symbol_ptr);
  if (adapter_result != ER::DETERMINATE) {
    return adapter_result;
  }
  auto *adapter_ptr = llvm::dyn_cast<rq::Adapter>(adapter_symbol_ptr);
  if (adapter_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("conformity requires an adapter on the left");
  }
  rq::Symbol *interface_symbol_ptr = nullptr;
  const ER interface_result = this->evaluateReflectedSymbol(
      host, adapter_expression.getNext(), interface_symbol_ptr);
  if (interface_result != ER::DETERMINATE) {
    return interface_result;
  }
  auto *interface_ptr = llvm::dyn_cast<rq::Interface>(interface_symbol_ptr);
  if (interface_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("conformity requires an interface on the right");
  }
  rq::Context &context = this->getContext();
  rq::Conformity &conformity = context.acquireConformity(
      rq::dereferencePtr(interface_ptr), rq::dereferencePtr(adapter_ptr));
  context.discardExpressionForest(expression.resolveReflection(conformity));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateRealization(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  using S = rq::SymbolKind;
  rq::Expression &receiver_expression = expression.getBranch();
  rq::QualifiedType *receiver_type_ptr =
      this->evaluateQtype(host, receiver_expression);
  if (receiver_type_ptr == nullptr) {
    return ER::ERROR;
  }
  rq::QualifiedType &receiver_type = rq::dereferencePtr(receiver_type_ptr);
  const S receiver_kind = receiver_type.getType().getSymbolKind();
  if (receiver_kind == S::INFERENCE_TYPE ||
      receiver_kind == S::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  rq::Symbol *interface_symbol_ptr = nullptr;
  const ER interface_result = this->evaluateReflectedSymbol(
      host, receiver_expression.getNext(), interface_symbol_ptr);
  if (interface_result != ER::DETERMINATE) {
    return interface_result;
  }
  auto *interface_ptr = llvm::dyn_cast<rq::Interface>(interface_symbol_ptr);
  if (interface_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("realization requires an interface on the right");
  }
  rq::Context &context = this->getContext();
  rq::Realization &realization = context.acquireRealization(
      receiver_type, rq::dereferencePtr(interface_ptr));
  context.discardExpressionForest(expression.resolveReflection(realization));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAscribeQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  using Q = rq::QualifierKind;
  using QFF = rq::QualifierFuseFlags;
  rq::Context &context = this->getContext();
  rq::Expression &base = expression.getBranch();
  rq::QualifiedType *base_type_ptr = this->evaluateQtype(host, base);
  if (base_type_ptr == nullptr) {
    return ER::ERROR;
  }
  rq::QualifiedType &base_type = rq::dereferencePtr(base_type_ptr);
  if (base_type.getType().getSymbolKind() ==
      rq::SymbolKind::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  rq::QualifierFactory qualifiers;
  for (rq::Expression &branch : base.getNextSubrange()) {
    if (branch.getKeyword() == K::INSTANTIATE_QUALIFIER_ATTACHMENT) {
      const ER result = this->evaluateInstantiateQualifierAttachment(
          host, branch, qualifiers);
      if (result != ER::DETERMINATE) {
        return result;
      }
      continue;
    }
    Q kind = rq::getQualifierKind(branch.getKeyword());
    if (kind == Q::NONE) {
      rq::Symbol *symbol_ptr = nullptr;
      const ER result = this->evaluateReflectedSymbol(host, branch, symbol_ptr);
      if (result != ER::DETERMINATE) {
        return result;
      }
      const rq::Symbol &symbol = rq::dereferencePtr(symbol_ptr);
      if (!symbol.getIsQualifier()) {
        RQ_UNHANDLED_ERROR("expected a qualifier");
      }
      kind = rq::getQualifierKind(symbol.getSymbolKind());
    }
    if (!qualifiers.addFlag(kind)) {
      RQ_UNHANDLED_ERROR("duplicate qualifier category");
    }
  }
  const QFF mask = qualifiers.getMask();
  const QFF flags =
      rq::replaceFlags(base_type.getFlags(), mask, qualifiers.getFuseFlags());
  unsigned bound = 0;
  if (qualifiers.getHasBound()) {
    bound = qualifiers.getBound();
  } else if (rq::getHasNone(mask, QFF::BOUND_MASK)) {
    bound = base_type.getBound();
  }
  unsigned alignment = 0;
  if (qualifiers.getHasAlign()) {
    alignment = qualifiers.getAlign();
  } else if (rq::getHasNone(mask, QFF::ALIGN_MASK)) {
    alignment = base_type.getAlignment();
  }
  rq::QualifiedType &qualified = context.acquireQualifiedType(
      base_type.getType(), flags, bound, alignment);
  context.discardExpressionForest(expression.resolveReflection(qualified));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateQualifierAttachment(
    rq::SymbolTable &host, rq::Expression &expression,
    rq::QualifierFactory &qualifiers) {
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  using Q = rq::QualifierKind;
  rq::Expression &subject = expression.getBranch();
  Q kind = rq::getQualifierKind(subject.getKeyword());
  if (kind == Q::NONE) {
    rq::Symbol *symbol_ptr = nullptr;
    const ER result = this->evaluateReflectedSymbol(host, subject, symbol_ptr);
    if (result != ER::DETERMINATE) {
      return result;
    }
    const rq::Symbol &symbol = rq::dereferencePtr(symbol_ptr);
    if (!symbol.getIsQualifier()) {
      RQ_UNHANDLED_ERROR("expected a qualifier");
    }
    kind = rq::getQualifierKind(symbol.getSymbolKind());
  }
  if (kind != Q::BOUND && kind != Q::ALIGN) {
    RQ_UNHANDLED_ERROR("qualifier does not accept an attachment");
  }
  rq::Expression &attachment = subject.getNext();
  if (attachment.getKeyword() == K::IDENTIFIER_LITERAL &&
      !this->resolveIdentifier(host, attachment)) {
    return ER::ERROR;
  }
  rq::QualifiedType &expected = this->getContext().acquireUSizeQtype();
  const ER result = this->evaluateValue(host, attachment, expected, {});
  if (result != ER::DETERMINATE) {
    return result;
  }
  if (attachment.getKeyword() != K::TEMPORARY_LITERAL) {
    RQ_UNHANDLED_ERROR("qualifier attachment requires an integer");
  }
  const rq::Temporary &temporary =
      this->getTemporary(attachment.getTemporaryI());
  const rq::Symbol &type = temporary.type.getType();
  const rq::ManualPreValue &slot =
      rq::dereferencePtr(temporary.handle.getItemPtr(0));
  if (!type.getIsInteger() ||
      slot.get<rq::PreValue>().getKind() != rq::PreValueKind::AP_INT) {
    RQ_UNHANDLED_ERROR("qualifier attachment requires an integer");
  }
  const llvm::APInt &value = slot.get<rq::ApIntValue>().llvm_int;
  if ((type.getIsSigned() && value.isNegative()) ||
      value.getActiveBits() > std::numeric_limits<unsigned>::digits) {
    RQ_UNHANDLED_ERROR("qualifier attachment is out of range");
  }
  if (!qualifiers.addFlag(kind)) {
    RQ_UNHANDLED_ERROR("duplicate qualifier category");
  }
  const unsigned amount = static_cast<unsigned>(value.getZExtValue());
  if (kind == Q::BOUND) {
    qualifiers.setBound(amount);
  } else {
    qualifiers.setAlign(amount);
  }
  return ER::DETERMINATE;
}

[[nodiscard]] bool Generator::evaluateInstantiateModifierAttachment(
    rq::SymbolTable &host, const rq::Expression &expression,
    rq::ModifierFactory &mods) {
  using K = rq::Keyword;
  using M = rq::ModifierKind;
  const rq::Expression &subject = expression.getBranch();
  K keyword = subject.getKeyword();
  llvm::StringRef name;
  if (keyword == K::IDENTIFIER_LITERAL) {
    keyword = K::NONE;
    name = subject.getLiteralText();
  }
  rq::PathComponent component(name, keyword, subject);
  llvm::SmallPtrSet<rq::Entity *, 1> candidates;
  this->resolvePath(host, {component}, candidates);
  if (candidates.size() != 1) {
    RQ_UNHANDLED_ERROR("modifier name must resolve to one symbol");
  }
  const rq::Entity &entity = rq::dereferencePtr(*candidates.begin());
  const auto *modifier_ptr = llvm::dyn_cast<rq::Modifier>(&entity);
  if (modifier_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a modifier before the attachment");
  }
  const rq::Modifier &modifier = rq::dereferencePtr(modifier_ptr);
  const M kind = rq::getModifierKind(modifier.getSymbolKind());
  if (rq::getMustNotHaveAttachment(kind) && kind != M::REQUIRE &&
      kind != M::ENSURE) {
    RQ_UNHANDLED_ERROR("modifier does not accept an attachment");
  }
  if (!mods.addFlag(kind, expression, &subject.getNext(), modifier)) {
    RQ_UNHANDLED_ERROR("duplicate modifier category");
  }
  return true;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAsIdentifierOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  using S = rq::SymbolKind;
  rq::Context &context = this->getContext();
  rq::Expression &branch = expression.getBranch();
  rq::Expression *value_ptr = &branch;
  if (branch.getKeyword() == K::AS_OF &&
      branch.getBranch().getKeyword() == K::STRING_LITERAL) {
    rq::Expression &literal = branch.getBranch();
    rq::QualifiedType *encoding_ptr =
        this->evaluateQtype(host, literal.getNext());
    if (encoding_ptr == nullptr) {
      return ER::ERROR;
    }
    const S encoding =
        rq::dereferencePtr(encoding_ptr).getType().getSymbolKind();
    if (encoding == S::INDETERMINATE_TYPE) {
      return ER::INDETERMINATE;
    }
    if (encoding != S::UTF8_TYPE) {
      RQ_TODO_IMPLEMENTATION();
    }
    value_ptr = &literal;
  }
  rq::Expression &value = rq::dereferencePtr(value_ptr);
  rq::QualifiedType *type_ptr = this->deduceType(host, value);
  if (type_ptr == nullptr) {
    return ER::ERROR;
  }
  rq::QualifiedType &type = rq::dereferencePtr(type_ptr);
  const rq::Symbol &symbol = type.getType();
  if (symbol.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  if (symbol.getSymbolKind() == S::STRING_LITERAL_TYPE) {
    type_ptr = &context.acquireUtf8SliceQtype();
  } else {
    if (!symbol.getIsWrap() || !symbol.getIsSlice()) {
      RQ_UNHANDLED_ERROR("as_identifier requires a UTF-8 slice");
    }
    const rq::Wrap &slice = llvm::cast<rq::Wrap>(symbol);
    if (slice.getWrapped().getType().getSymbolKind() != S::UTF8_TYPE) {
      RQ_TODO_IMPLEMENTATION();
    }
  }
  const ER result =
      this->evaluateValue(host, value, rq::dereferencePtr(type_ptr), {});
  if (result != ER::DETERMINATE) {
    return result;
  }
  if (value.getKeyword() != K::TEMPORARY_LITERAL) {
    RQ_UNHANDLED_ERROR("expected a UTF-8 slice value");
  }
  const rq::Temporary &temporary = this->getTemporary(value.getTemporaryI());
  const rq::ManualPreValue &slot =
      rq::dereferencePtr(temporary.handle.getItemPtr(0));
  if (slot.get<rq::PreValue>().getKind() !=
      rq::PreValueKind::CONTIGUOUS_ARRAY) {
    RQ_UNHANDLED_ERROR("expected a contiguous UTF-8 slice");
  }
  const auto &bytes = slot.get<rq::ContiguousArrayValue>();
  if (bytes.size > std::numeric_limits<std::uint16_t>::max()) {
    RQ_UNHANDLED_ERROR("generated identifier is too long");
  }
  llvm::StringRef text;
  if (bytes.size != 0) {
    const auto *cursor = reinterpret_cast<const llvm::UTF8 *>(bytes.uptr.get());
    if (!llvm::isLegalUTF8String(&cursor, cursor + bytes.size)) {
      RQ_UNHANDLED_ERROR("generated identifier contains invalid UTF-8");
    }
    text = llvm::StringRef(reinterpret_cast<const char *>(bytes.uptr.get()),
                           bytes.size);
  }
  rq::Expression *branch_ptr = expression.popBranchPtr();
  expression.changeKeyword(K::IDENTIFIER_LITERAL);
  expression.setLiteralText(context, text);
  context.discardExpressionForest(branch_ptr);
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConcatenate(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  using ER = rq::EvaluationResult;
  using S = rq::SymbolKind;
  rq::QualifiedType *type_ptr = &qtype;
  const S kind = qtype.getType().getSymbolKind();
  if (kind == S::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  if (kind == S::STRING_LITERAL_TYPE) {
    type_ptr = this->completeQualifiedType(qtype);
  }
  rq::QualifiedType &type = rq::dereferencePtr(type_ptr);
  const rq::Symbol &symbol = type.getType();
  if (!symbol.getIsWrap() || !symbol.getIsSlice() ||
      !rq::getHasAll(type.getFlags(), rq::QualifierFuseFlags::TEXTUAL)) {
    RQ_TODO_IMPLEMENTATION();
  }
  const rq::Wrap &slice = llvm::cast<rq::Wrap>(symbol);
  if (slice.getWrapped().getType().getSymbolKind() != S::UTF8_TYPE) {
    RQ_TODO_IMPLEMENTATION();
  }
  llvm::SmallVector<const rq::ContiguousArrayValue *, 4> parts;
  std::size_t size = 0;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    const ER result = this->evaluateValue(host, branch, type, {});
    if (result != ER::DETERMINATE) {
      return result;
    }
    RQ_ASSERT(branch.getKeyword() == rq::Keyword::TEMPORARY_LITERAL,
              "expected a temporary slice");
    const rq::Temporary &temporary = this->getTemporary(branch.getTemporaryI());
    const rq::ManualPreValue &slot =
        rq::dereferencePtr(temporary.handle.getItemPtr(0));
    if (slot.get<rq::PreValue>().getKind() !=
        rq::PreValueKind::CONTIGUOUS_ARRAY) {
      RQ_TODO_IMPLEMENTATION();
    }
    const auto &part = slot.get<rq::ContiguousArrayValue>();
    if (part.size > std::numeric_limits<std::size_t>::max() - 1 - size) {
      RQ_UNHANDLED_ERROR("concatenated string is too large");
    }
    size += part.size;
    parts.push_back(&part);
  }
  auto bytes = std::make_unique_for_overwrite<std::byte[]>(size + 1);
  std::size_t offset = 0;
  for (const rq::ContiguousArrayValue *part_ptr : parts) {
    const rq::ContiguousArrayValue &part = rq::dereferencePtr(part_ptr);
    if (part.size != 0) {
      std::memcpy(bytes.get() + offset, part.uptr.get(), part.size);
      offset += part.size;
    }
  }
  bytes[size] = std::byte{0};
  rq::Context &context = this->getContext();
  context.discardExpressionForest(expression.popBranchPtr());
  if (dest.getIsEmpty()) {
    this->createLiteralTemporary(expression, type)
        .construct<rq::ContiguousArrayValue>(std::move(bytes), size);
  } else {
    rq::ManualPreValue &slot = rq::dereferencePtr(dest.getItemPtr(0));
    auto &array = slot.get<rq::ContiguousArrayValue>();
    array.uptr = std::move(bytes);
    array.size = size;
    context.discardExpression(expression);
  }
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateJuxt(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  if (qtype.getType().getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  auto &juxt = llvm::cast<rq::JuxtType>(qtype.getType());
  auto types = juxt.getItemSubrange();
  auto type_it = types.begin();
  std::size_t slot_count = 0;

  for (rq::Expression &branch : expression.getBranchSubrange()) {
    RQ_ASSERT(type_it != types.end(), "missing juxt item type");
    rq::QualifiedType &item_type = *type_it;
    ++type_it;
    if (item_type.getType().getSymbolKind() ==
        rq::SymbolKind::INDETERMINATE_TYPE) {
      return ER::INDETERMINATE;
    }
    const ER result = this->evaluateValue(host, branch, item_type, {});
    if (result != ER::DETERMINATE) {
      return result;
    }
    if (branch.getHasReflection()) {
      ++slot_count;
    } else {
      RQ_ASSERT(branch.getKeyword() == K::TEMPORARY_LITERAL,
                "expected a juxt item value");
      slot_count +=
          this->getTemporary(branch.getTemporaryI()).handle.getCount();
    }
  }
  RQ_ASSERT(type_it == types.end(), "unused juxt item type");
  const bool initialized = !dest.getIsEmpty();
  std::size_t temp_i = 0;
  if (initialized) {
    RQ_ASSERT(dest.getCount() == slot_count, "juxt destination size mismatch");
  } else {
    temp_i = this->createTemporary(slot_count, qtype);
    dest = this->getTemporary(temp_i).handle;
  }
  std::size_t index = 0;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    if (branch.getHasReflection()) {
      if (initialized) {
        auto &target = rq::dereferencePtr(dest.getItemPtr(index));
        RQ_ASSERT(target.get<rq::PreValue>().getKind() ==
                      rq::PreValueKind::ENTITY,
                  "expected an entity destination slot");
        target.get<rq::EntityValue>().entity_ptr = &branch.getReflection();
      } else {
        dest.constructItem(index).construct<rq::EntityValue>().entity_ptr =
            &branch.getReflection();
      }
      ++index;
      continue;
    }
    rq::Temporary &item = this->getTemporary(branch.getTemporaryI());
    for (std::size_t i = 0; i < item.handle.getCount(); ++i) {
      auto &source = rq::dereferencePtr(item.handle.getItemPtr(i));
      if (initialized) {
        rq::ManualPreValue &target = rq::dereferencePtr(dest.getItemPtr(index));
        target = std::move(source);
      } else {
        std::ignore = dest.constructItem(index, std::move(source));
      }
      ++index;
    }
  }
  rq::Context &context = this->getContext();
  context.discardExpressionForest(expression.popBranchPtr());
  if (initialized) {
    context.discardExpression(expression);
  } else {
    rq::ignore_nullptr = expression.resolveTemporary(temp_i);
  }
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateJuxtType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  llvm::SmallVector<rq::QualifiedType *, 4> items;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    rq::QualifiedType *item_ptr = this->evaluateQtype(host, branch);
    if (item_ptr == nullptr) {
      return ER::ERROR;
    }
    rq::QualifiedType &item = rq::dereferencePtr(item_ptr);
    if (item.getType().getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
      return ER::INDETERMINATE;
    }
    items.push_back(item_ptr);
  }
  rq::Context &context = this->getContext();
  rq::NodeList<rq::QualifiedType> type_list;
  for (rq::QualifiedType *item_ptr : llvm::reverse(items)) {
    type_list.insertFront(context, rq::dereferencePtr(item_ptr));
  }
  rq::JuxtType &type = context.acquireJuxtType(std::move(type_list));
  context.discardExpressionForest(expression.resolveReflection(type));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateJuxtRangeOf(rq::Expression &expression,
                               rq::QualifiedType &qtype,
                               rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateTrip(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using ER = rq::EvaluationResult;
  using S = rq::SymbolKind;
  using P = rq::PreValueKind;
  rq::Context &context = this->getContext();
  llvm::SmallVector<rq::Entity *, 8> items;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    rq::QualifiedType *type_ptr = this->deduceType(host, branch);
    if (type_ptr == nullptr) {
      return ER::ERROR;
    }
    rq::QualifiedType &deduced = rq::dereferencePtr(type_ptr);
    switch (deduced.getType().getSymbolKind()) {
    case S::INDETERMINATE_TYPE:
      return ER::INDETERMINATE;
    case S::INTEGER_LITERAL_TYPE:
      [[fallthrough]];
    case S::FLOAT_LITERAL_TYPE:
      [[fallthrough]];
    case S::STRING_LITERAL_TYPE:
      [[fallthrough]];
    case S::GLYPH_LITERAL_TYPE:
      type_ptr = this->completeQualifiedType(deduced);
      break;
    default:
      break;
    }
    if (type_ptr == nullptr) {
      return ER::ERROR;
    }
    const ER result =
        this->evaluateValue(host, branch, rq::dereferencePtr(type_ptr), {});
    if (result != ER::DETERMINATE) {
      return result;
    }
    rq::Entity *item_ptr = nullptr;
    if (branch.getHasReflection()) {
      item_ptr = &branch.getReflection();
    } else {
      const rq::Temporary &temporary =
          this->getTemporary(branch.getTemporaryI());
      if (temporary.handle.getCount() != 1) {
        RQ_TODO_IMPLEMENTATION();
      }
      const rq::ManualPreValue &slot =
          rq::dereferencePtr(temporary.handle.getItemPtr(0));
      rq::QualifiedType &type = temporary.type;
      switch (slot.get<rq::PreValue>().getKind()) {
      case P::AP_INT: {
        const llvm::APInt &value = slot.get<rq::ApIntValue>().llvm_int;
        if (type.getType().getSymbolKind() == S::BOOLEAN_TYPE) {
          item_ptr = &context.acquireConstantBool(type, !value.isZero());
        } else {
          item_ptr = &context.acquireConstantInt(type, value);
        }
        break;
      }
      case P::AP_FLOAT:
        item_ptr = &context.acquireConstantFloat(
            type, slot.get<rq::ApFloatValue>().llvm_float);
        break;
      case P::CONTIGUOUS_ARRAY: {
        const auto &value = slot.get<rq::ContiguousArrayValue>();
        llvm::StringRef text;
        if (value.size != 0) {
          text = llvm::StringRef(
              reinterpret_cast<const char *>(value.uptr.get()), value.size);
        }
        item_ptr = &context.acquireConstantString(type, text);
        break;
      }
      case P::ENTITY:
        item_ptr = slot.get<rq::EntityValue>().entity_ptr;
        break;
      default:
        RQ_TODO_IMPLEMENTATION();
      }
    }
    rq::Entity &item = rq::dereferencePtr(item_ptr);
    if (auto *nested_ptr = llvm::dyn_cast<rq::Trip>(&item)) {
      rq::Trip &nested = rq::dereferencePtr(nested_ptr);
      for (rq::Entity &nested_item : nested.getItemSubrange()) {
        items.push_back(&nested_item);
      }
    } else {
      items.push_back(&item);
    }
  }
  rq::Trip &trip = context.acquireTrip(items);
  context.discardExpressionForest(expression.resolveReflection(trip));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateTripRangeOf(rq::Expression &expression,
                               rq::QualifiedType &qtype,
                               rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAdd(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSubtract(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateMultiply(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateDivide(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateModulus(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateWrappingAdd(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateWrappingSubtract(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateWrappingMultiply(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSaturatingAdd(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSaturatingSubtract(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSaturatingMultiply(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateNegate(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

void Generator::applyIntegerMath(rq::Keyword op, llvm::APInt &lhs,
                                 const llvm::APInt &rhs, bool is_signed) const {
  using K = rq::Keyword;
  bool overflow = false;
  switch (op) {
  case K::ADD:
    if (is_signed) {
      lhs = lhs.sadd_ov(rhs, overflow);
    } else {
      lhs = lhs.uadd_ov(rhs, overflow);
    }
    break;
  case K::SUBTRACT:
    if (is_signed) {
      lhs = lhs.ssub_ov(rhs, overflow);
    } else {
      lhs = lhs.usub_ov(rhs, overflow);
    }
    break;
  case K::MULTIPLY:
    if (is_signed) {
      lhs = lhs.smul_ov(rhs, overflow);
    } else {
      lhs = lhs.umul_ov(rhs, overflow);
    }
    break;
  case K::DIVIDE:
    if (rhs.isZero()) {
      RQ_UNHANDLED_ERROR("integer division by zero");
    }
    if (is_signed) {
      lhs = lhs.sdiv_ov(rhs, overflow);
    } else {
      lhs = lhs.udiv(rhs);
    }
    break;
  case K::MODULUS:
    if (rhs.isZero()) {
      RQ_UNHANDLED_ERROR("integer modulus by zero");
    }
    if (!is_signed) {
      lhs = lhs.urem(rhs);
    } else if (rhs.isAllOnes()) {
      lhs = llvm::APInt(lhs.getBitWidth(), 0);
    } else {
      lhs = lhs.srem(rhs);
    }
    break;
  case K::WRAPPING_ADD:
    lhs += rhs;
    break;
  case K::WRAPPING_SUBTRACT:
    lhs -= rhs;
    break;
  case K::WRAPPING_MULTIPLY:
    lhs *= rhs;
    break;
  case K::SATURATING_ADD:
    if (is_signed) {
      lhs = lhs.sadd_sat(rhs);
    } else {
      lhs = lhs.uadd_sat(rhs);
    }
    break;
  case K::SATURATING_SUBTRACT:
    if (is_signed) {
      lhs = lhs.ssub_sat(rhs);
    } else {
      lhs = lhs.usub_sat(rhs);
    }
    break;
  case K::SATURATING_MULTIPLY:
    if (is_signed) {
      lhs = lhs.smul_sat(rhs);
    } else {
      lhs = lhs.umul_sat(rhs);
    }
    break;
  case K::BITWISE_OR:
    lhs |= rhs;
    break;
  case K::BITWISE_AND:
    lhs &= rhs;
    break;
  case K::BITWISE_XOR:
    lhs ^= rhs;
    break;
  default:
    RQ_UNREACHABLE();
  }
  if (overflow) {
    RQ_UNHANDLED_ERROR("integer arithmetic overflow");
  }
}

void Generator::applyFloatMath(rq::Keyword op, llvm::APFloat &lhs,
                               const llvm::APFloat &rhs) const {
  using K = rq::Keyword;
  const auto rounding = llvm::APFloat::rmNearestTiesToEven;
  switch (op) {
  case K::ADD:
    std::ignore = lhs.add(rhs, rounding);
    break;
  case K::SUBTRACT:
    std::ignore = lhs.subtract(rhs, rounding);
    break;
  case K::MULTIPLY:
    std::ignore = lhs.multiply(rhs, rounding);
    break;
  case K::DIVIDE:
    std::ignore = lhs.divide(rhs, rounding);
    break;
  case K::MODULUS:
    std::ignore = lhs.mod(rhs);
    break;
  default:
    RQ_UNHANDLED_ERROR("operator requires integer operands");
  }
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMathOperator(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  using S = rq::SymbolKind;
  const rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  RQ_ASSERT(type.getIsNumeric() && !type.getIsContextual(),
            "math operator requires a concrete numeric type");
  const K op = expression.getKeyword();
  rq::Expression &first = expression.getBranch();
  const ER first_result = this->evaluateValue(host, first, qtype, {});
  if (first_result != ER::DETERMINATE) {
    return first_result;
  }
  const rq::Temporary &first_temporary =
      this->getTemporary(first.getTemporaryI());
  const rq::ManualPreValue &first_slot =
      rq::dereferencePtr(first_temporary.handle.getItemPtr(0));
  if (type.getIsFloat()) {
    llvm::APFloat value = first_slot.get<rq::ApFloatValue>().llvm_float;
    if (op == K::NEGATE) {
      value.changeSign();
    } else {
      for (rq::Expression &operand : first.getNextSubrange()) {
        const ER result = this->evaluateValue(host, operand, qtype, {});
        if (result != ER::DETERMINATE) {
          return result;
        }
        const rq::Temporary &temporary =
            this->getTemporary(operand.getTemporaryI());
        const rq::ManualPreValue &slot =
            rq::dereferencePtr(temporary.handle.getItemPtr(0));
        const auto &rhs = slot.get<rq::ApFloatValue>().llvm_float;
        this->applyFloatMath(op, value, rhs);
      }
    }
    rq::Context &context = this->getContext();
    context.discardExpressionForest(expression.popBranchPtr());
    if (dest.getIsEmpty()) {
      this->createLiteralTemporary(expression, qtype)
          .construct<rq::ApFloatValue>(std::move(value));
    } else {
      auto &slot = rq::dereferencePtr(dest.getItemPtr(0));
      slot.get<rq::ApFloatValue>().llvm_float = std::move(value);
      context.discardExpression(expression);
    }
    return ER::DETERMINATE;
  }
  llvm::APInt value = first_slot.get<rq::ApIntValue>().llvm_int;
  const bool is_signed = type.getIsSigned();
  if (op == K::NEGATE) {
    llvm::APInt zero(value.getBitWidth(), 0);
    this->applyIntegerMath(K::SUBTRACT, zero, value, is_signed);
    value = std::move(zero);
  } else if (op == K::BITWISE_COMPLEMENT) {
    value.flipAllBits();
  } else if (op == K::BITWISE_SHIFT_LEFT || op == K::BITWISE_SHIFT_RIGHT ||
             op == K::BITWISE_ROTATE_LEFT || op == K::BITWISE_ROTATE_RIGHT) {
    rq::Expression &count = first.getNext();
    rq::QualifiedType *count_type_ptr = this->deduceType(host, count);
    if (count_type_ptr == nullptr) {
      return ER::ERROR;
    }
    rq::QualifiedType &deduced_count_type = rq::dereferencePtr(count_type_ptr);
    if (deduced_count_type.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
      return ER::INDETERMINATE;
    }
    count_type_ptr = this->completeQualifiedType(deduced_count_type);
    if (count_type_ptr == nullptr) {
      return ER::ERROR;
    }
    rq::QualifiedType &count_type = rq::dereferencePtr(count_type_ptr);
    RQ_ASSERT(count_type.getType().getIsInteger(), "expected an integer count");
    const ER result = this->evaluateValue(host, count, count_type, {});
    if (result != ER::DETERMINATE) {
      return result;
    }
    const rq::Temporary &temporary = this->getTemporary(count.getTemporaryI());
    const rq::ManualPreValue &slot =
        rq::dereferencePtr(temporary.handle.getItemPtr(0));
    const auto &amount = slot.get<rq::ApIntValue>().llvm_int;
    if (count_type.getType().getIsSigned() && amount.isNegative()) {
      RQ_UNHANDLED_ERROR("negative shift or rotate count");
    }
    const unsigned width = value.getBitWidth();
    if (op == K::BITWISE_ROTATE_LEFT || op == K::BITWISE_ROTATE_RIGHT) {
      const unsigned rotate = static_cast<unsigned>(amount.urem(width));
      if (op == K::BITWISE_ROTATE_LEFT) {
        value = value.rotl(rotate);
      } else {
        value = value.rotr(rotate);
      }
    } else {
      const auto shift = amount.getLimitedValue(width);
      if (shift >= width) {
        RQ_UNHANDLED_ERROR("shift count is out of range");
      }
      if (op == K::BITWISE_SHIFT_LEFT) {
        value <<= static_cast<unsigned>(shift);
      } else if (is_signed) {
        value = value.ashr(static_cast<unsigned>(shift));
      } else {
        value = value.lshr(static_cast<unsigned>(shift));
      }
    }
  } else {
    for (rq::Expression &operand : first.getNextSubrange()) {
      const ER result = this->evaluateValue(host, operand, qtype, {});
      if (result != ER::DETERMINATE) {
        return result;
      }
      const rq::Temporary &temporary =
          this->getTemporary(operand.getTemporaryI());
      const rq::ManualPreValue &slot =
          rq::dereferencePtr(temporary.handle.getItemPtr(0));
      const auto &rhs = slot.get<rq::ApIntValue>().llvm_int;
      this->applyIntegerMath(op, value, rhs, is_signed);
    }
  }
  this->getContext().discardExpressionForest(expression.popBranchPtr());
  this->storeIntegerValue(expression, qtype, dest, std::move(value));
  return ER::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAsOf(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateOfOf(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateCastOf(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBitwiseCastOf(rq::Expression &expression,
                                 rq::QualifiedType &qtype,
                                 rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSignatureCastOf(rq::Expression &expression,
                                   rq::QualifiedType &qtype,
                                   rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBitwiseOr(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBitwiseAnd(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBitwiseXor(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBitwiseComplement(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBitwiseShiftLeft(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBitwiseShiftRight(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBitwiseRotateLeft(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBitwiseRotateRight(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  return this->evaluateMathOperator(host, expression, qtype, dest);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateContentOf(rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluatePtrOf(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSliceOf(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateProcPtrOf(rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateRefOf(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateDataPtrOf(rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateMoveOf(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateTakeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateCall(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateEmplaceOf(rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInvokeOf(rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateComposeOf(rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateDecomposeOf(rq::Expression &expression,
                               rq::QualifiedType &qtype,
                               rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAdaptOf(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInitOf(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInplaceDestroyOf(rq::Expression &expression,
                                    rq::QualifiedType &qtype,
                                    rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInplaceInitOf(rq::Expression &expression,
                                 rq::QualifiedType &qtype,
                                 rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateWrap(rq::Expression &expression,
                                   rq::QualifiedType &qtype,
                                   rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateArray(rq::Expression &expression,
                                    rq::QualifiedType &qtype,
                                    rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateStackArray(rq::Expression &expression,
                                         rq::QualifiedType &qtype,
                                         rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateRef(rq::Expression &expression,
                                  rq::QualifiedType &qtype,
                                  rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiatePtr(rq::Expression &expression,
                                  rq::QualifiedType &qtype,
                                  rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateSlice(rq::Expression &expression,
                                    rq::QualifiedType &qtype,
                                    rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateSplit(rq::Expression &expression,
                                    rq::QualifiedType &qtype,
                                    rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateGeneric(rq::Expression &expression,
                                      rq::QualifiedType &qtype,
                                      rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateComposition(rq::Expression &expression,
                                          rq::QualifiedType &qtype,
                                          rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateAdaption(rq::Expression &expression,
                                       rq::QualifiedType &qtype,
                                       rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateTuple(rq::Expression &expression,
                                    rq::QualifiedType &qtype,
                                    rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateLayout(rq::Expression &expression,
                                     rq::QualifiedType &qtype,
                                     rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSpecialize(rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *Generator::evaluateSignatureBindingType(
    rq::SymbolTable &host, rq::Expression &binding, rq::Name &out_name) {
  using K = rq::Keyword;
  rq::Expression *type_ptr = &binding;
  if (binding.getKeyword() == K::BINDING) {
    rq::Expression &name = binding.getBranch();
    if (name.getKeyword() != K::INFERENCE) {
      out_name = this->nameSymbol(name);
    }
    type_ptr = name.getNextPtr();
  }
  rq::Expression &type = rq::dereferencePtr(type_ptr);
  if (type.getKeyword() == K::INFERENCE) {
    rq::Context &context = this->getContext();
    return &context.acquireQualifiedType(context.acquireInferenceType());
  }
  return this->evaluateQtype(host, type);
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateSignature(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = qtype;
  std::ignore = dest;
  using K = rq::Keyword;
  using S = rq::SymbolKind;
  rq::Context &context = this->getContext();
  rq::Expression &return_binding = expression.getBranch();
  rq::Name return_name;
  rq::QualifiedType *return_type_ptr;
  if (return_binding.getKeyword() == K::INFERENCE &&
      return_binding.getIsInserted()) {
    return_type_ptr = &context.acquireQualifiedType(context.acquireVoidType());
  } else {
    return_type_ptr =
        this->evaluateSignatureBindingType(host, return_binding, return_name);
  }
  if (return_type_ptr == nullptr) {
    return rq::EvaluationResult::ERROR;
  }
  rq::QualifiedType &return_type = rq::dereferencePtr(return_type_ptr);
  const S return_kind = return_type.getType().getSymbolKind();
  if (return_kind == S::INFERENCE_TYPE ||
      return_kind == S::INDETERMINATE_TYPE) {
    return rq::EvaluationResult::INDETERMINATE;
  }
  rq::ParameterListDetail parameters;
  for (rq::Expression &branch : return_binding.getNextSubrange()) {
    switch (branch.getKeyword()) {
    case K::NONPOSITIONAL_PARAMETERS_BEGIN:
      parameters.appendNonpositionalParametersBegin();
      continue;
    case K::POSITIONAL_PARAMETERS_END:
      parameters.appendPositionaParametersEnd();
      continue;
    case K::LOCKED_PARAMETERS_BEGIN:
      parameters.appendLockedParametersBegin();
      continue;
    default:
      break;
    }
    rq::ModifierFactory modifiers;
    if (!this->surveyModifiers(host, branch, modifiers)) {
      return rq::EvaluationResult::ERROR;
    }
    rq::Expression &parameter = branch.getUnascribed();
    rq::Expression *binding_ptr = &parameter;
    rq::Expression *default_ptr = nullptr;
    if (parameter.getKeyword() == K::ASSIGN) {
      rq::Expression &lhs = parameter.getBranch();
      binding_ptr = &lhs;
      default_ptr = lhs.getNextPtr();
    }
    rq::Expression &binding = rq::dereferencePtr(binding_ptr);
    rq::Name name;
    rq::QualifiedType *type_ptr =
        this->evaluateSignatureBindingType(host, binding.getUnascribed(), name);
    if (type_ptr == nullptr) {
      return rq::EvaluationResult::ERROR;
    }
    const rq::QualifiedType &binding_type = rq::dereferencePtr(type_ptr);
    if (binding_type.getType().getSymbolKind() == S::INFERENCE_TYPE &&
        default_ptr != nullptr) {
      const rq::Expression &default_value = rq::dereferencePtr(default_ptr);
      if (default_value.getKeyword() != K::INFERENCE) {
        rq::Expression &copy = context.copyExpression(default_value);
        type_ptr = this->deduceType(host, copy);
        context.discardExpressionForest(&copy);
        if (type_ptr == nullptr) {
          return rq::EvaluationResult::ERROR;
        }
      }
    }
    rq::QualifiedType &deduced_type = rq::dereferencePtr(type_ptr);
    const S kind = deduced_type.getType().getSymbolKind();
    if (kind == S::INFERENCE_TYPE || kind == S::INDETERMINATE_TYPE) {
      return rq::EvaluationResult::INDETERMINATE;
    }
    type_ptr = this->completeQualifiedType(deduced_type);
    if (type_ptr == nullptr) {
      return rq::EvaluationResult::ERROR;
    }
    parameters.appendParameter(name, rq::dereferencePtr(type_ptr),
                               modifiers.getFuseFlags(), default_ptr);
  }
  rq::Parameter *first_ptr = nullptr;
  const auto details = parameters.getParameterDetailSpan();
  unsigned location = static_cast<unsigned>(details.size());
  for (rq::ParameterDetail parameter : llvm::reverse(details)) {
    const auto *default_ptr =
        llvm::cast_or_null<rq::Expression>(parameter.getDefaultPtr());
    rq::Expression *default_copy_ptr = nullptr;
    if (default_ptr != nullptr) {
      default_copy_ptr =
          &context.copyExpression(rq::dereferencePtr(default_ptr));
    }
    first_ptr = &context.acquireSignatureParameter(
        first_ptr, parameter.getName(), parameter.getType(),
        parameter.getModifierFuseFlags(), parameter.getParameterInfoFlags(),
        default_copy_ptr, --location);
  }
  rq::SignatureType &signature =
      context.acquireSignatureType(first_ptr, return_type, return_name);
  context.discardExpressionForest(expression.resolveReflection(signature));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiatePlacement(rq::Expression &expression,
                                        rq::QualifiedType &qtype,
                                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInstantiateParameter(rq::Expression &expression,
                                        rq::QualifiedType &qtype,
                                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateProc(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest) {
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateArray(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateStackArray(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateTrue(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(1, 1));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateFalse(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  this->storeIntegerValue(expression, qtype, dest, llvm::APInt(1, 0));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateMaxAlign(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  rq::Context &context = this->getContext();
  const unsigned depth = context.getDepth(qtype.getType());
  this->storeIntegerValue(expression, qtype, dest,
                          llvm::APInt(depth, context.getMaxAlign()));
  return rq::EvaluationResult::DETERMINATE;
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateCallsite(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateIntegerLiteralType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFloatLiteralType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateStringLiteralType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateGlyphLiteralType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRandomSymbolType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUninitType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateIndeterminateType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUnknown(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInferenceType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateExpressionType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateExpressionRangeType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateRangeType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateVoidType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoReturnType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBoolType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateHalfType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSingleType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateDoubleType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateQuadrupleType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBinary16Type(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBinary32Type(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBinary64Type(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBinary128Type(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBFloat16Type(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSIntType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUIntType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateFSIntType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateFUIntType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLSIntType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLUIntType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSSizeType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUSizeType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSIndexType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUIndexType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateCharType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAsciiType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUtf8Type(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateUtf32Type(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariadicArgumentsType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNextVariadicArgumentOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCheckGlobal(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateCheckFrame(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateValidate(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateSequenceType(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateWhilstType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateDoType(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInstantiateSequence(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateImportOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateC(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateNoModifier(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAnchorModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInitsModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFlankModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateOpaqueModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePublicModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateExportModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePartiallyMutableModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEagerModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLazyModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePostModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePreModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAliasModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumeratorModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConceptModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRuntimeModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateComtimeModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAnytimeModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateStartupModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSingletonModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCaptureModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInlineModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePureModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMangleModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePackModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLikelyModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUnlikelyModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateDepreciatedModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateExperimentalModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMovableModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCopyableModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariadicModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePolyadicModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLocationModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTemplateModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConstraintModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAutoModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVirtualModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRequireModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnsureModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInherentElementCountModifier(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentAtModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentSliceModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentDestroyModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentPeekModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentConsumeModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentProbeModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentIterateModifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoMutQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePartialMutQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMutQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoBoundQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBoundQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoAlignQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAlignQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoUninitQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUninitQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNoTextualQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTextualQualifier(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateModuleOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateMemberOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBakeOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateByteSizeOf(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBitDepthOf(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBoundOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAlignOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateElementCountOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSnippetOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateNameOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLineOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateColumnOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateIsOf(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateHoldsOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateTypeOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateHasMemberOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateHasOf(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateGetOf(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSignatureOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSynonymOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAtOf(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluatePeekOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateProbeOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateIterateOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUnderlyingValueOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUnderlyingTypeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateReflectOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateStorageOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype,
                             rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateEagerOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateOverloadOf(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentElementCountOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentAtOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentSliceOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentDestroyOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentPeekOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentConsumeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentProbeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentIterateOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePolymorphOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSynonymWithUidOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateParameterRangeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNextAfterOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateOverloadRangeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSpecializationRangeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateTemplateOf(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTemplateRangeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConstructorRangeOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateResolveTemplateOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateResolveProcOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateResolveAdapterOf(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAnyConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTypeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateComtimeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRuntimeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAnytimeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateIteratorConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRouteConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFigurativeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateReflectionConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePrimitiveConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFittingPrimitiveConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePlatformPrimitiveConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateStandardPrimitiveConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateScaledPrimitiveConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSignedConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUnsignedConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateIntConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateExactIntConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFastIntConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLeastIntConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFloatConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBinaryConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBFloatConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateGlyphConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConceptConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSubsymbolConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateArrayConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateStackArrayConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateRefConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluatePtrConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSliceConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSplitConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCompositionConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAdaptionConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateModuleConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateImportConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePortalConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRealizationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConformityConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTripConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateJuxtConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSequenceConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateIntervalConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInfiniteSequenceConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateFiniteSequenceConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEagerDeclarationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAnchorConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumeratorConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariableConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEagerVariableConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePostEagerVariableConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePreEagerVariableConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateParameterConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSignatureParameterConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLayoutParameterConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateParameterListConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSignatureConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLayoutConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePlacementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSynonymConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSymbolTableConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateNamespaceConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateEagerScopingStatementConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateIfStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateElseIfStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateElseStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSwitchStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCaseStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateForStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateWhileStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateScopeStatementConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateImplementationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateSpecializationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateClassImplementationConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateClassOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateClassSpecializationConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateClassTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumImplementationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumSpecializationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnumTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInterfaceImplementationConcept(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInterfaceOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInterfaceSpecializationConcept(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInterfaceTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAdapterImplementationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAdapterOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAdapterSpecializationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAdapterTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateProcImplementationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateProcOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateProcSpecializationConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateProcTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLazyVariableImplementationConcept(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLazyVariableOverloadConcept(rq::SymbolTable &host,
                                               rq::Expression &expression,
                                               rq::QualifiedType &qtype,
                                               rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLazyVariableSpecializationConcept(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLazyVariableTemplateConcept(rq::SymbolTable &host,
                                               rq::Expression &expression,
                                               rq::QualifiedType &qtype,
                                               rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAliasImplementationConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAliasOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateAliasSpecializationConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAliasTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateConceptImplementationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConceptOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateConceptSpecializationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConceptTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateVariantImplementationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariantOverloadConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateVariantSpecializationConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariantTemplateConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAttributeConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAnchorModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateForkedInitializationModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateContainerModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVisibilityModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAccessModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMutabilityModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateEvaluationTimeModifierConcept(rq::SymbolTable &host,
                                                 rq::Expression &expression,
                                                 rq::QualifiedType &qtype,
                                                 rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateDialectModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTenureModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateInitializationTimeModifierConcept(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateClosureModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateLinkageModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSideEffectsModifierConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMangleModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePackModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateBranchTrendModifierConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateSupportNoticeModifierConcept(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype,
                                                rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMovableModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateCopyableModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVariadicModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluatePolyadicModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateOffsetModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateLazyDeclarationModifierConcept(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateConstraintModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateDeductionModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateVirtualityModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateRequireModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateEnsureModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateInherentModifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateMutQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateBoundQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateAlignQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateUninitQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::EvaluationResult Generator::evaluateTextualQualifierConcept(
    rq::SymbolTable &host, rq::Expression &expression, rq::QualifiedType &qtype,
    rq::PreMultiHandle dest) {
  std::ignore = host;
  std::ignore = expression;
  std::ignore = qtype;
  std::ignore = dest;
  RQ_TODO_IMPLEMENTATION();
}

void Generator::storeIntegerValue(rq::Expression &expression,
                                  rq::QualifiedType &qtype,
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

[[nodiscard]] rq::ManualPreValue &
Generator::createLiteralTemporary(rq::Expression &expression,
                                  rq::QualifiedType &qtype) {
  const std::size_t temp_i = this->createTemporary(1, qtype);
  rq::ignore_nullptr = expression.resolveTemporary(temp_i);
  return this->getTemporary(temp_i).handle.constructItem(0);
}

[[nodiscard]] rq::EvaluationResult
Generator::evaluateReflectedSymbol(rq::SymbolTable &host,
                                   rq::Expression &expression,
                                   rq::Symbol *&out_symbol_ptr) {
  using ER = rq::EvaluationResult;
  using K = rq::Keyword;
  out_symbol_ptr = nullptr;
  if (expression.getKeyword() == K::IDENTIFIER_LITERAL &&
      !this->resolveIdentifier(host, expression)) {
    return ER::ERROR;
  }
  if (!expression.getIsLiteral() && !expression.getHasBranch()) {
    auto *builtin_ptr = llvm::dyn_cast_or_null<rq::Symbol>(
        this->tryResolveBuiltin(rq::Name(expression.getKeyword())));
    if (builtin_ptr != nullptr) {
      rq::Symbol &builtin = rq::dereferencePtr(builtin_ptr);
      if (builtin.getIsType()) {
        rq::ignore_nullptr = expression.resolveReflection(builtin);
      }
    }
  }
  if (!expression.getHasReflection() &&
      expression.getKeyword() != K::TEMPORARY_LITERAL) {
    rq::QualifiedType &expected = this->getContext().acquireRandomSymbolQtype();
    const ER result = this->evaluateValue(host, expression, expected, {});
    if (result != ER::DETERMINATE) {
      return result;
    }
  }
  rq::Symbol *symbol_ptr = nullptr;
  if (expression.getHasReflection()) {
    symbol_ptr = &expression.getReflection();
  } else if (expression.getKeyword() == K::TEMPORARY_LITERAL) {
    const rq::Temporary &temporary =
        this->getTemporary(expression.getTemporaryI());
    const rq::ManualPreValue &slot =
        rq::dereferencePtr(temporary.handle.getItemPtr(0));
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
  }
  if (symbol_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a reflected symbol");
  }
  if (rq::dereferencePtr(symbol_ptr).getSymbolKind() ==
      rq::SymbolKind::INDETERMINATE_TYPE) {
    return ER::INDETERMINATE;
  }
  out_symbol_ptr = symbol_ptr;
  return ER::DETERMINATE;
}

[[nodiscard]] rq::QualifiedType *
Generator::evaluateQtype(rq::SymbolTable &host, rq::Expression &expression) {
  using ER = rq::EvaluationResult;
  rq::Symbol *symbol_ptr = nullptr;
  const ER result = this->evaluateReflectedSymbol(host, expression, symbol_ptr);
  if (result == ER::ERROR) {
    return nullptr;
  }
  if (result == ER::INDETERMINATE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Symbol &symbol = rq::dereferencePtr(symbol_ptr);
  if (!symbol.getIsType()) {
    RQ_UNHANDLED_ERROR("expected a type");
  }
  return &this->getContext().qualifyTypeIfNotQualifiedType(symbol);
}

} // namespace rq
