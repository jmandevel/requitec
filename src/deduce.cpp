#include <rq/constants.hpp>
#include <rq/context.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/SmallVector.h>

#include <utility>

namespace rq {

[[nodiscard]] rq::QualifiedType *
Generator::deduceType(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  using K = rq::Keyword;
  switch (expression.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

  // LITERALS
  case K::INTEGER_LITERAL:
    return &this->getContext().acquireIntegerLiteralQtype();
  case K::FLOAT_LITERAL:
    return &this->getContext().acquireFloatLiteralQtype();
  case K::STRING_LITERAL:
    return &this->getContext().acquireStringLiteralQtype();
  case K::GLYPH_LITERAL:
    return &this->getContext().acquireGlyphLiteralQtype();
  case K::IDENTIFIER_LITERAL: {
    if (!this->resolveIdentifier(host, expression)) {
      return nullptr;
    }
    return this->deduceType(host, expression);
  }
  case K::REFLECT_LITERAL:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::STORAGE_LITERAL:
    return this->deduceStorage(expression);
  case K::TEMPORARY_LITERAL:
    return this->deduceTemporary(expression);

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
    return &this->getContext().acquireBooleanQtype();

  // APPLY
  case K::EXTEND:
    [[fallthrough]];
  case K::INSTANTIATE_EXTENSION_TYPE:
    [[fallthrough]];
  case K::INSTANTIATE_CONFORMITY:
    [[fallthrough]];
  case K::INSTANTIATE_REALIZATION:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::BINDING:
    RQ_UNREACHABLE();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    [[fallthrough]];
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF: {
    if (!this->resolveAsIdentifierOf(host, expression)) {
      return nullptr;
    }
    return this->deduceType(host, expression);
  }

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return this->deduceConcatenateBranches(host, expression);
  case K::INSTANTIATE_JUXT:
    return this->deduceJuxt(host, expression);
  case K::INSTANTIATE_JUXT_TYPE:
    [[fallthrough]];
  case K::JUXT_RANGE:
    [[fallthrough]];
  case K::JUXT_RANGE_OF:
    [[fallthrough]];
  case K::INSTANTIATE_TRIP:
    [[fallthrough]];
  case K::TRIP_RANGE:
    [[fallthrough]];
  case K::TRIP_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();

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
    return this->deduceArithmeticBranches(host, expression);

  // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    return this->deduceCastOf(host, expression);
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    return this->deduceOfOf(host, expression);
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    return this->deduceCastOf(host, expression);
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    return this->deduceCastOf(host, expression);
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    return this->deduceCastOf(host, expression);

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
    return this->deduceBitwiseBranches(host, expression);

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
    return this->deduceContentOf(host, expression);
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    return this->deducePtrOf(host, expression);
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    return this->deduceSliceOf(host, expression);
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    return this->deduceProcPtrOf(host, expression);
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    return this->deduceRefOf(host, expression);
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    return this->deduceDataPtrOf(host, expression);
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    return this->deduceMoveOf(host, expression);
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    return this->deduceTakeOf(host, expression);
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_UNREACHABLE();
  case K::CALL:
    return this->deduceCall(host, expression);
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    return this->deduceEmplaceOf(host, expression);
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    return this->deduceInvokeOf(host, expression);
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    return this->deduceComposeOf(host, expression);
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    return this->deduceDecomposeOf(host, expression);
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    return this->deduceAdaptOf(host, expression);
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    return this->deduceInitOf(host, expression);
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    RQ_UNREACHABLE();

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    [[fallthrough]];
  case K::INSTANTIATE_ARRAY:
    [[fallthrough]];
  case K::INSTANTIATE_REF:
    [[fallthrough]];
  case K::INSTANTIATE_PTR:
    [[fallthrough]];
  case K::INSTANTIATE_SLICE:
    [[fallthrough]];
  case K::INSTANTIATE_SPLIT:
    [[fallthrough]];
  case K::INSTANTIATE_GENERIC:
    [[fallthrough]];
  case K::INSTANTIATE_COMPOSITION:
    [[fallthrough]];
  case K::INSTANTIATE_ADAPTION:
    return &this->getContext().acquireRandomSymbolQtype();

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return this->deduceTuple(host, expression);
  case K::INSTANTIATE_LAYOUT:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::SPECIALIZE:
    return this->deduceSpecialize(host, expression);

  // PROCS
  case K::INSTANTIATE_SIGNATURE:
    [[fallthrough]];
  case K::INSTANTIATE_PLACEMENT:
    [[fallthrough]];
  case K::INSTANTIATE_PARAMETER:
    [[fallthrough]];
  case K::PROC:
    return &this->getContext().acquireRandomSymbolQtype();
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
    return this->deduceArray(host, expression);
  case K::TRUE:
    [[fallthrough]];
  case K::FALSE:
    return &this->getContext().acquireBooleanQtype();
  case K::CALLSITE:
    return &this->getContext().acquireExpressionQtype();

  // PARTIAL TYPES
  case K::INTEGER_LITERAL_TYPE:
    [[fallthrough]];
  case K::FLOAT_LITERAL_TYPE:
    [[fallthrough]];
  case K::STRING_LITERAL_TYPE:
    [[fallthrough]];
  case K::GLYPH_LITERAL_TYPE:
    [[fallthrough]];
  case K::RANDOM_SYMBOL_TYPE:
    [[fallthrough]];
  case K::UNINIT_TYPE:
    [[fallthrough]];
  case K::INDETERMINATE_TYPE:
    return &this->getContext().acquireRandomSymbolQtype();

    // BUILTIN TYPES
  case K::UNKNOWN:
    [[fallthrough]];
  case K::INFERENCE:
    [[fallthrough]];
  case K::EXPRESSION:
    [[fallthrough]];
  case K::EXPRESSION_RANGE_TYPE:
    [[fallthrough]];
  case K::SYMBOL_RANGE_TYPE:
    [[fallthrough]];
  case K::VOID:
    [[fallthrough]];
  case K::NO_RETURN:
    [[fallthrough]];
  case K::BOOL:
    [[fallthrough]];
  case K::HALF:
    [[fallthrough]];
  case K::SINGLE:
    [[fallthrough]];
  case K::DOUBLE:
    [[fallthrough]];
  case K::QUADRUPLE:
    [[fallthrough]];
  case K::BINARY16:
    [[fallthrough]];
  case K::BINARY32:
    [[fallthrough]];
  case K::BINARY64:
    [[fallthrough]];
  case K::BINARY128:
    [[fallthrough]];
  case K::BFLOAT16:
    [[fallthrough]];
  case K::SINT:
    [[fallthrough]];
  case K::UINT:
    [[fallthrough]];
  case K::FSINT:
    [[fallthrough]];
  case K::FUINT:
    [[fallthrough]];
  case K::LSINT:
    [[fallthrough]];
  case K::LUINT:
    [[fallthrough]];
  case K::SSIZE:
    [[fallthrough]];
  case K::USIZE:
    [[fallthrough]];
  case K::SINDEX:
    [[fallthrough]];
  case K::UINDEX:
    [[fallthrough]];
  case K::CHAR:
    [[fallthrough]];
  case K::ASCII:
    [[fallthrough]];
  case K::UTF8:
    [[fallthrough]];
  case K::UTF32:
    return &this->getContext().acquireRandomSymbolQtype();

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::FIRST_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    return this->deduceFirstVariadicArgumentOf(host, expression);
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    return this->deduceNextVariadicArgumentOf(host, expression);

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
    [[fallthrough]];
  case K::CHECK_FRAME:
    [[fallthrough]];
  case K::VALIDATE:
    return &this->getContext().acquireBooleanQtype();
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
    [[fallthrough]];
  case K::WHILST_TYPE:
    [[fallthrough]];
  case K::DO_TYPE:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::INSTANTIATE_SEQUENCE:
    return this->deduceSequence(host, expression);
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
    return &this->getContext().acquireRandomSymbolQtype();
  case K::NAMESPACE:
    RQ_UNREACHABLE();
  case K::C:
    return &this->getContext().acquireRandomSymbolQtype();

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
    [[fallthrough]];
  case K::ANCHOR:
    [[fallthrough]];
  case K::INITS:
    [[fallthrough]];
  case K::RESIDENT:
    [[fallthrough]];
  case K::FLANK:
    [[fallthrough]];
  case K::TRANSPARENT:
    [[fallthrough]];
  case K::OPAQUE:
    [[fallthrough]];
  case K::PRIVATE:
    [[fallthrough]];
  case K::PUBLIC:
    [[fallthrough]];
  case K::INTERNAL:
    [[fallthrough]];
  case K::EXPORT:
    [[fallthrough]];
  case K::MUTABLE:
    [[fallthrough]];
  case K::PARTIALLY_MUTABLE:
    [[fallthrough]];
  case K::CONSTANT:
    [[fallthrough]];
  case K::EAGER:
    [[fallthrough]];
  case K::LAZY:
    [[fallthrough]];
  case K::POST:
    [[fallthrough]];
  case K::PRE:
    [[fallthrough]];
  case K::ALIAS:
    [[fallthrough]];
  case K::ENUMERATOR:
    [[fallthrough]];
  case K::CONCEPT:
    [[fallthrough]];
  case K::RUNTIME:
    [[fallthrough]];
  case K::COMTIME:
    [[fallthrough]];
  case K::ANYTIME:
    [[fallthrough]];
  case K::PRESET:
    [[fallthrough]];
  case K::SINGLETON:
    [[fallthrough]];
  case K::CAPTURE:
    [[fallthrough]];
  case K::LINKED:
    [[fallthrough]];
  case K::INLINE:
    [[fallthrough]];
  case K::PURE:
    [[fallthrough]];
  case K::IMPURE:
    [[fallthrough]];
  case K::STANDARD_MANGLE:
    [[fallthrough]];
  case K::MANGLE:
    [[fallthrough]];
  case K::PAD:
    [[fallthrough]];
  case K::PACK:
    [[fallthrough]];
  case K::EQUIVOCAL:
    [[fallthrough]];
  case K::LIKELY:
    [[fallthrough]];
  case K::UNLIKELY:
    [[fallthrough]];
  case K::SUPPORTED:
    [[fallthrough]];
  case K::DEPRECIATED:
    [[fallthrough]];
  case K::EXPERIMENTAL:
    [[fallthrough]];
  case K::MOVEABLE:
    [[fallthrough]];
  case K::COPYABLE:
    [[fallthrough]];
  case K::INVARIADIC:
    [[fallthrough]];
  case K::VARIADIC:
    [[fallthrough]];
  case K::POLYADIC:
    [[fallthrough]];
  case K::BEST_LOCATION:
    [[fallthrough]];
  case K::LOCATION:
    [[fallthrough]];
  case K::TEMPLATE:
    [[fallthrough]];
  case K::OVERLOAD:
    [[fallthrough]];
  case K::CONSTRAINT:
    [[fallthrough]];
  case K::MANUAL:
    [[fallthrough]];
  case K::AUTO:
    [[fallthrough]];
  case K::DIRECT:
    [[fallthrough]];
  case K::VIRTUAL:
    [[fallthrough]];
  case K::REQUIRE:
    [[fallthrough]];
  case K::ENSURE:
    return &this->getContext().acquireRandomSymbolQtype();

  // QUALIFIERS
  case K::NO_MUT:
    [[fallthrough]];
  case K::PARTIAL_MUT:
    [[fallthrough]];
  case K::MUT:
    [[fallthrough]];
  case K::NO_MARGIN:
    [[fallthrough]];
  case K::MARGIN:
    [[fallthrough]];
  case K::NO_UNINIT:
    [[fallthrough]];
  case K::UNINIT:
    [[fallthrough]];
  case K::NO_TEXTUAL:
    [[fallthrough]];
  case K::TEXTUAL:
    return &this->getContext().acquireRandomSymbolQtype();

  // REFLECTIONS
  case K::MODULE:
    RQ_UNREACHABLE();
  case K::MODULE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::MEMBER_OF:
    return this->deduceMemberOf(host, expression);
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF: {
    rq::Expression &branch = expression.getBranch();
    return this->deduceType(host, branch);
  }
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    return &this->getContext().acquireUSizeQtype();
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    return &this->getContext().acquireUSizeQtype();
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    return &this->getContext().acquireUSizeQtype();
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    return &this->getContext().acquireExpressionQtype();
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    return &this->getContext().acquireTextualUtf8SliceQtype();
  case K::LINE:
    RQ_UNREACHABLE();
  case K::LINE_OF:
    return &this->getContext().acquireSIntQtype();
  case K::COLUMN:
    RQ_UNREACHABLE();
  case K::COLUMN_OF:
    return &this->getContext().acquireSIntQtype();
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::TYPE:
    RQ_UNREACHABLE();
  case K::TYPE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    return this->deduceGetOf(host, expression);
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    return this->deduceAtOf(host, expression);
  case K::DESTRUCTOR:
    RQ_UNREACHABLE();
  case K::DESTRUCTOR_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEKER:
    RQ_UNREACHABLE();
  case K::PEEKER_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    return this->deducePeakOf(host, expression);
  case K::CONSUMER:
    RQ_UNREACHABLE();
  case K::CONSUMER_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBER:
    RQ_UNREACHABLE();
  case K::PROBER_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::ITERATOR:
    RQ_UNREACHABLE();
  case K::ITERATOR_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    return this->deduceUnderlyingValueOf(host, expression);
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::STORAGE:
    RQ_UNREACHABLE();
  case K::STORAGE_OF:
    return this->deduceStorageOf(host, expression);
  case K::EAGER_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::OVERLOAD_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::TEMPLATE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    return &this->getContext().acquireRandomSymbolQtype();
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    return &this->getContext().acquireRandomSymbolQtype();

  // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    [[fallthrough]];
  case K::TYPE_CONCEPT:
    [[fallthrough]];
  case K::COMTIME_CONCEPT:
    [[fallthrough]];
  case K::RUNTIME_CONCEPT:
    [[fallthrough]];
  case K::ANYTIME_CONCEPT:
    [[fallthrough]];
  case K::ITERATOR_CONCEPT:
    [[fallthrough]];
  case K::ROUTE_CONCEPT:
    [[fallthrough]];
  case K::FIGURATIVE_CONCEPT:
    [[fallthrough]];
  case K::REFLECTION_CONCEPT:
    [[fallthrough]];
  case K::PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case K::FITTING_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case K::STANDARD_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case K::SCALED_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case K::SIGNED_CONCEPT:
    [[fallthrough]];
  case K::UNSIGNED_CONCEPT:
    [[fallthrough]];
  case K::INT_CONCEPT:
    [[fallthrough]];
  case K::EXACT_INT_CONCEPT:
    [[fallthrough]];
  case K::FAST_INT_CONCEPT:
    [[fallthrough]];
  case K::LEAST_INT_CONCEPT:
    [[fallthrough]];
  case K::FLOAT_CONCEPT:
    [[fallthrough]];
  case K::BINARY_CONCEPT:
    [[fallthrough]];
  case K::BFLOAT_CONCEPT:
    [[fallthrough]];
  case K::GLYPH_CONCEPT:
    [[fallthrough]];
  case K::CONCEPT_CONCEPT:
    [[fallthrough]];
  case K::SUBSYMBOL_CONCEPT:
    [[fallthrough]];
  case K::ARRAY_CONCEPT:
    [[fallthrough]];
  case K::REF_CONCEPT:
    [[fallthrough]];
  case K::PTR_CONCEPT:
    [[fallthrough]];
  case K::SLICE_CONCEPT:
    [[fallthrough]];
  case K::SPLIT_CONCEPT:
    [[fallthrough]];
  case K::COMPOSITION_CONCEPT:
    [[fallthrough]];
  case K::ADAPTION_CONCEPT:
    [[fallthrough]];
  case K::MODULE_CONCEPT:
    [[fallthrough]];
  case K::IMPORT_CONCEPT:
    [[fallthrough]];
  case K::PORTAL_CONCEPT:
    [[fallthrough]];
  case K::REALIZATION_CONCEPT:
    [[fallthrough]];
  case K::CONFORMITY_CONCEPT:
    [[fallthrough]];
  case K::TRIP_CONCEPT:
    [[fallthrough]];
  case K::JUXT_CONCEPT:
    [[fallthrough]];
  case K::SEQUENCE_CONCEPT:
    [[fallthrough]];
  case K::INTERVAL_CONCEPT:
    [[fallthrough]];
  case K::INFINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case K::FINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case K::EAGER_DECLARATION_CONCEPT:
    [[fallthrough]];
  case K::ANCHOR_CONCEPT:
    [[fallthrough]];
  case K::ENUMERATOR_CONCEPT:
    [[fallthrough]];
  case K::VARIABLE_CONCEPT:
    [[fallthrough]];
  case K::EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case K::POST_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case K::PARAMETER_CONCEPT:
    [[fallthrough]];
  case K::SIGNATURE_PARAMETER_CONCEPT:
    [[fallthrough]];
  case K::LAYOUT_PARAMETER_CONCEPT:
    [[fallthrough]];
  case K::PARAMETER_LIST_CONCEPT:
    [[fallthrough]];
  case K::SIGNATURE_CONCEPT:
    [[fallthrough]];
  case K::LAYOUT_CONCEPT:
    [[fallthrough]];
  case K::PLACEMENT_CONCEPT:
    [[fallthrough]];
  case K::SYNONYM_CONCEPT:
    [[fallthrough]];
  case K::SYMBOL_TABLE_CONCEPT:
    [[fallthrough]];
  case K::NAMESPACE_CONCEPT:
    [[fallthrough]];
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::ELSE_IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::ELSE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::SWITCH_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::CASE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::FOR_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::WHILE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::SCOPE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case K::IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::CLASS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::CLASS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::CLASS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::ENUM_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::ENUM_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::ENUM_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::INTERFACE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::INTERFACE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::ADAPTER_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::ADAPTER_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::PROC_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::PROC_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::PROC_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::PROC_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::ALIAS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::ALIAS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::CONCEPT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::CONCEPT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case K::VARIANT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case K::VARIANT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case K::ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case K::MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::ANCHOR_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::CONTAINER_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::VISIBILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::ACCESS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::MUTABILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::DIALECT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::TENURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::CLOSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::LINKAGE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::MANGLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::PACK_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::MOVABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::COPYABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::VARIADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::POLYADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::OFFSET_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::DEDUCTION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::REQUIRE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::ENSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::MARGIN_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::UNINIT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::TEXTUAL_QUALIFIER_CONCEPT:
    return &this->getContext().acquireRandomSymbolQtype();

  case K::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceArithmeticBranches(rq::SymbolTable &host,
                                    rq::Expression &expression) {
  rq::Expression &first = expression.getBranch();
  rq::QualifiedType *common_ptr = this->deduceType(host, first);
  for (rq::Expression &branch : first.getNextSubrange()) {
    rq::QualifiedType *narrow_ptr = this->deduceType(host, branch);
    common_ptr = this->getCommonArithmeticType(common_ptr, narrow_ptr);
  }
  return common_ptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::getCommonArithmeticType(rq::QualifiedType *original_ptr,
                                   rq::QualifiedType *narrowed_ptr) {
  using S = rq::SymbolKind;
  if (original_ptr == nullptr) {
    return nullptr;
  }
  if (narrowed_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &original_qtype = rq::dereferencePtr(original_ptr);
  rq::Symbol &original_type = original_qtype.getType();
  rq::QualifiedType &narrow_qtype = rq::dereferencePtr(narrowed_ptr);
  rq::Symbol &narrow_type = narrow_qtype.getType();
  if (original_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getIsFloat()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (narrow_type.getIsInteger()) {
      return nullptr;
    }
    if (narrow_type.getIsFloat()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getSymbolKind() == S::INFERENCE_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return nullptr;
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getIsFloat()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE ||
        narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE ||
        narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (narrow_type.getIsNumeric()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getIsInteger()) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      return nullptr;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getIsInteger()) {
      if (narrow_type != original_type) {
        return nullptr;
      }
      if (narrow_type == original_type) {
        rq::QualifiedType &common_qtype =
            this->getContext().acquireQualifiedType(original_type);
        return &common_qtype;
      }
      RQ_UNREACHABLE();
    }
    if (narrow_type.getIsFloat()) {
      return nullptr;
    }
  }
  if (original_type.getIsFloat()) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      return nullptr;
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getIsInteger()) {
      return nullptr;
    }
    if (narrow_type.getIsFloat()) {
      if (narrow_type != original_type) {
        return nullptr;
      }
      if (narrow_type == original_type) {
        rq::QualifiedType &common_qtype =
            this->getContext().acquireQualifiedType(original_type);
        return &common_qtype;
      }
      RQ_UNREACHABLE();
    }
  }
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceStorage(rq::Expression &expression) {
  RQ_ASSERT(expression.getKeyword() == rq::Keyword::STORAGE_LITERAL,
            "not storage literal");
  rq::Entity &entity = expression.getStorage();
  if (llvm::isa<rq::EagerVariable>(entity)) {
    rq::EagerVariable &var = llvm::cast<rq::EagerVariable>(entity);
    rq::QualifiedType &qtype = rq::dereferencePtr(var.getQualifiedTypePtr());
    return &qtype;
  } else if (llvm::isa<rq::LazyVariable>(entity)) {
    rq::LazyVariable &var = llvm::cast<rq::LazyVariable>(entity);
    rq::QualifiedType &qtype = rq::dereferencePtr(var.getQualifiedTypePtr());
    return &qtype;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceTemporary(rq::Expression &expression) {
  RQ_ASSERT(expression.getKeyword() == rq::Keyword::TEMPORARY_LITERAL,
            "not temporary literal");
  std::size_t temporary_i = expression.getTemporaryI();
  rq::Temporary &temporary = this->getTemporary(temporary_i);
  rq::QualifiedType &qtype = temporary.type;
  return &qtype;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceConcatenateBranches(rq::SymbolTable &host,
                                     rq::Expression &expression) {
  rq::Expression &first = expression.getBranch();
  rq::QualifiedType *common_ptr = this->deduceType(host, first);
  for (rq::Expression &branch : first.getNextSubrange()) {
    rq::QualifiedType *narrow_ptr = this->deduceType(host, branch);
    common_ptr = this->getCommonConcatenateType(common_ptr, narrow_ptr);
  }
  return common_ptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::getCommonConcatenateType(rq::QualifiedType *original_ptr,
                                    rq::QualifiedType *narrowed_ptr) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  if (original_ptr == nullptr) {
    return nullptr;
  }
  if (narrowed_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &original_qtype = rq::dereferencePtr(original_ptr);
  rq::Symbol &original_type = original_qtype.getType();
  rq::QualifiedType &narrow_qtype = rq::dereferencePtr(narrowed_ptr);
  rq::Symbol &narrow_type = narrow_qtype.getType();
  if (original_type.getSymbolKind() == S::STRING_LITERAL_TYPE ||
      original_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    if (narrow_type.getSymbolKind() == S::STRING_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (rq::getHasAll(narrow_qtype.getFlags(), QFF::TEXTUAL)) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type, QFF::TEXTUAL);
      return &common_qtype;
    }
    return nullptr;
  }
  if (rq::getHasAll(original_qtype.getFlags(), QFF::TEXTUAL)) {
    if (narrow_type.getSymbolKind() == S::STRING_LITERAL_TYPE ||
        narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type, QFF::TEXTUAL);
      return &common_qtype;
    }
    if (rq::getHasAll(narrow_qtype.getFlags(), QFF::TEXTUAL)) {
      if (narrow_type != original_type) {
        return nullptr;
      }
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type, QFF::TEXTUAL);
      return &common_qtype;
    }
    return nullptr;
  }
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceJuxt(rq::SymbolTable &host, rq::Expression &expression) {
  llvm::SmallVector<rq::QualifiedType *, 4> components{};
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    rq::QualifiedType *branch_deduction_ptr = this->deduceType(host, branch);
    if (branch_deduction_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &partial_qtype = rq::dereferencePtr(branch_deduction_ptr);
    rq::QualifiedType &qtype = this->completeQualifiedType(partial_qtype);
    components.push_back(&qtype);
  }
  rq::NodeList<rq::QualifiedType> qtype_list;
  for (rq::QualifiedType *qtype_ptr : llvm::reverse(components)) {
    rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
    qtype_list.insertFront(this->getContext(), qtype);
  }
  rq::JuxtType &juxt_type =
      this->getContext().acquireJuxtType(std::move(qtype_list));
  rq::QualifiedType &juxt_qtype =
      this->getContext().acquireQualifiedType(juxt_type);
  return &juxt_qtype;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceCastOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &value_ex = expression.getBranch();
  rq::Expression &type_ex = value_ex.getNext();
  rq::QualifiedType *qtype_ptr = this->evaluateQtype(host, type_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  return &qtype;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceOfOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &value_ex = expression.getBranch();
  rq::Expression &type_ex = value_ex.getNext();
  if (value_ex.getKeyword() != rq::Keyword::ARRAY &&
      value_ex.getKeyword() != rq::Keyword::STRING_LITERAL) {
    RQ_UNHANDLED_ERROR("expected an array or string literal");
    return nullptr;
  }
  rq::QualifiedType *element_ptr = this->evaluateQtype(host, type_ex);
  if (element_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &element = rq::dereferencePtr(element_ptr);
  if (element.getType().getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  if (value_ex.getKeyword() == rq::Keyword::ARRAY) {
    std::size_t count = std::ranges::distance(value_ex.getBranchSubrange());
    rq::SpecializedArraySubsymbol &array =
        this->getContext().acquireSpecializedArraySubsymbol(count);
    rq::Wrap &wrap = this->getContext().acquireWrap(array, element);
    return &this->getContext().acquireQualifiedType(wrap);
  }
  if (!element.getType().getIsGlyph()) {
    RQ_UNHANDLED_ERROR("expected a glyph type");
    return nullptr;
  }
  rq::Slice &slice = this->getContext().acquireSlice();
  rq::Wrap &wrap = this->getContext().acquireWrap(slice, element);
  return &this->getContext().acquireQualifiedType(
      wrap, rq::QualifierFuseFlags::TEXTUAL);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceBitwiseBranches(rq::SymbolTable &host,
                                 rq::Expression &expression) {
  using K = rq::Keyword;
  rq::Expression &first = expression.getBranch();
  rq::QualifiedType *common_ptr = this->deduceType(host, first);
  if (expression.getKeyword() == K::BITWISE_COMPLEMENT) {
    return this->getCommonBitwiseType(common_ptr, common_ptr);
  }
  if (expression.getKeyword() == K::BITWISE_SHIFT_LEFT ||
      expression.getKeyword() == K::BITWISE_SHIFT_RIGHT ||
      expression.getKeyword() == K::BITWISE_ROTATE_LEFT ||
      expression.getKeyword() == K::BITWISE_ROTATE_RIGHT) {
    rq::QualifiedType *count_ptr = this->deduceType(host, first.getNext());
    if (this->getCommonBitwiseType(count_ptr, count_ptr) == nullptr) {
      return nullptr;
    }
    return this->getCommonBitwiseType(common_ptr, common_ptr);
  }
  for (rq::Expression &branch : first.getNextSubrange()) {
    rq::QualifiedType *narrow_ptr = this->deduceType(host, branch);
    common_ptr = this->getCommonBitwiseType(common_ptr, narrow_ptr);
  }
  return common_ptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::getCommonBitwiseType(rq::QualifiedType *original_ptr,
                                rq::QualifiedType *narrowed_ptr) {
  using S = rq::SymbolKind;
  if (original_ptr == nullptr) {
    return nullptr;
  }
  if (narrowed_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &original_qtype = rq::dereferencePtr(original_ptr);
  rq::Symbol &original_type = original_qtype.getType();
  rq::QualifiedType &narrow_qtype = rq::dereferencePtr(narrowed_ptr);
  rq::Symbol &narrow_type = narrow_qtype.getType();
  if (original_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getSymbolKind() == S::INFERENCE_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE ||
        narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
  }
  if (original_type.getIsInteger()) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INFERENCE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return &common_qtype;
    }
    if (narrow_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
    if (narrow_type == original_type) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return &common_qtype;
    }
  }
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceContentOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &value_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, value_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Wrap *wrap_ptr = llvm::dyn_cast<rq::Wrap>(&type);
  if (wrap_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a pointer");
    return nullptr;
  }
  rq::Wrap &wrap = rq::dereferencePtr(wrap_ptr);
  if (wrap.getSubsymbol().getSymbolKind() != rq::SymbolKind::PTR_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected a pointer");
    return nullptr;
  }
  rq::Symbol &content = wrap.getSymbol();
  if (!content.getIsType()) {
    RQ_UNHANDLED_ERROR("expected a pointee type");
    return nullptr;
  }
  return &this->getContext().qualifyTypeIfNotQualifiedType(content);
}

[[nodiscard]] rq::QualifiedType *
Generator::deducePtrOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &value_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, value_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *content_ptr = &qtype;
  if (value_ex.getHasNext()) {
    rq::Expression &type_ex = value_ex.getNext();
    rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
    if (requested_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
    if (requested.getType().getSymbolKind() ==
        rq::SymbolKind::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    content_ptr = &this->completeQualifiedType(requested, qtype);
  }
  rq::QualifiedType &content = rq::dereferencePtr(content_ptr);
  rq::Ptr &ptr = this->getContext().acquirePtr();
  rq::Wrap &wrap = this->getContext().acquireWrap(ptr, content);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceSliceOf(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  rq::Expression &value_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, value_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Wrap *wrap_ptr = llvm::dyn_cast<rq::Wrap>(&type);
  if (wrap_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected an array or slice");
    return nullptr;
  }
  rq::Wrap &wrap = rq::dereferencePtr(wrap_ptr);
  rq::SymbolKind kind = wrap.getSubsymbol().getSymbolKind();
  if (kind != S::SPECIALIZED_ARRAY_SUBSYMBOL && kind != S::SLICE_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected an array or slice");
    return nullptr;
  }
  rq::Symbol &content = wrap.getSymbol();
  if (!content.getIsType()) {
    RQ_UNHANDLED_ERROR("expected an element type");
    return nullptr;
  }
  rq::QualifiedType &element =
      this->getContext().qualifyTypeIfNotQualifiedType(content);
  if (element.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *element_ptr = &element;
  if (value_ex.getHasNext()) {
    rq::Expression &type_ex = value_ex.getNext();
    rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
    if (requested_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
    if (requested.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    element_ptr = &this->completeQualifiedType(requested, element);
  }
  rq::Slice &slice = this->getContext().acquireSlice();
  rq::Wrap &slice_type =
      this->getContext().acquireWrap(slice, rq::dereferencePtr(element_ptr));
  return &this->getContext().acquireQualifiedType(slice_type);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceProcPtrOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &proc_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, proc_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  if (qtype.getType().getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Symbol *symbol_ptr = nullptr;
  if (proc_ex.getHasReflection()) {
    symbol_ptr = &proc_ex.getReflection();
  } else {
    if (proc_ex.getKeyword() != rq::Keyword::TEMPORARY_LITERAL) {
      if (qtype.getType().getSymbolKind() !=
          rq::SymbolKind::RANDOM_SYMBOL_TYPE) {
        RQ_UNHANDLED_ERROR("expected a proc");
        return nullptr;
      }
      if (!this->evaluateTree(host, proc_ex, qtype, {})) {
        return nullptr;
      }
      if (proc_ex.getKeyword() != rq::Keyword::TEMPORARY_LITERAL) {
        return &this->getContext().acquireIndeterminateQtype();
      }
    }
    const rq::Temporary &temporary =
        this->getTemporary(proc_ex.getTemporaryI());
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
  rq::Proc *proc_ptr = llvm::dyn_cast_or_null<rq::Proc>(symbol_ptr);
  if (proc_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a proc");
    return nullptr;
  }
  rq::Proc &proc = rq::dereferencePtr(proc_ptr);
  rq::SignatureType *signature_ptr = proc.getSignatureTypePtr();
  if (signature_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a proc signature");
    return nullptr;
  }
  rq::SignatureType &signature = rq::dereferencePtr(signature_ptr);
  rq::Ptr &ptr = this->getContext().acquirePtr();
  rq::Wrap &wrap = this->getContext().acquireWrap(ptr, signature);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceRefOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &value_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, value_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == rq::SymbolKind::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *content_ptr = &qtype;
  if (value_ex.getHasNext()) {
    rq::Expression &type_ex = value_ex.getNext();
    rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
    if (requested_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
    if (requested.getType().getSymbolKind() ==
        rq::SymbolKind::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    content_ptr = &this->completeQualifiedType(requested, qtype);
  }
  rq::QualifiedType &content = rq::dereferencePtr(content_ptr);
  rq::Ref &ref = this->getContext().acquireRef();
  rq::Wrap &wrap = this->getContext().acquireWrap(ref, content);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceDataPtrOf(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  rq::Expression &value_ex = expression.getBranch();
  rq::QualifiedType *qtype_ptr = this->deduceType(host, value_ex);
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  rq::Symbol &type = qtype.getType();
  if (type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Wrap *wrap_ptr = llvm::dyn_cast<rq::Wrap>(&type);
  if (wrap_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected an array or slice");
    return nullptr;
  }
  rq::Wrap &wrap = rq::dereferencePtr(wrap_ptr);
  rq::SymbolKind kind = wrap.getSubsymbol().getSymbolKind();
  if (kind != S::SPECIALIZED_ARRAY_SUBSYMBOL && kind != S::SLICE_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected an array or slice");
    return nullptr;
  }
  rq::Symbol &content = wrap.getSymbol();
  if (!content.getIsType()) {
    RQ_UNHANDLED_ERROR("expected an element type");
    return nullptr;
  }
  rq::QualifiedType &element =
      this->getContext().qualifyTypeIfNotQualifiedType(content);
  if (element.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *element_ptr = &element;
  if (value_ex.getHasNext()) {
    rq::Expression &type_ex = value_ex.getNext();
    rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
    if (requested_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
    if (requested.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    element_ptr = &this->completeQualifiedType(requested, element);
  }
  rq::Ptr &ptr = this->getContext().acquirePtr();
  rq::Wrap &ptr_type =
      this->getContext().acquireWrap(ptr, rq::dereferencePtr(element_ptr));
  return &this->getContext().acquireQualifiedType(ptr_type);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceMoveOf(rq::SymbolTable &host, rq::Expression &expression) {
  return this->deduceType(host, expression.getBranch());
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceTakeOf(rq::SymbolTable &host, rq::Expression &expression) {
  return this->deduceType(host, expression.getBranch());
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceCall(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceEmplaceOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceInvokeOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceComposeOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceDecomposeOf(rq::SymbolTable &host,
                             rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceAdaptOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceInitOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceTuple(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceSpecialize(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceArray(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceFirstVariadicArgumentOf(rq::SymbolTable &host,
                                         rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceNextVariadicArgumentOf(rq::SymbolTable &host,
                                        rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceSequence(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceMemberOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceGetOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceAtOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deducePeakOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceUnderlyingValueOf(rq::SymbolTable &host,
                                   rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceStorageOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType &
Generator::completeQualifiedType(rq::QualifiedType &partial_qtype) {
  std::ignore = partial_qtype;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType &
Generator::completeQualifiedType(rq::QualifiedType &partial_lvalue_qtype,
                                 rq::QualifiedType &partial_rvalue_qtype) {
  std::ignore = partial_lvalue_qtype;
  std::ignore = partial_rvalue_qtype;
  RQ_TODO_IMPLEMENTATION();
}

} // namespace rq
