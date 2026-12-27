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
  case K::INSTANTIATE_STACK_ARRAY:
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
  case K::STACK_ARRAY:
    return this->deduceStackArray(host, expression);
  case K::TRUE:
    [[fallthrough]];
  case K::FALSE:
    return &this->getContext().acquireBooleanQtype();
  case K::MAX_ALIGN:
    return &this->getContext().acquireUSizeQtype();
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
  case K::START_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::START_VARIADIC_ARGUMENT_OF:
    RQ_UNREACHABLE();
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
    [[fallthrough]];
  case K::INHERENT_ELEMENT_COUNT:
    [[fallthrough]];
  case K::INHERENT_AT:
    [[fallthrough]];
  case K::INHERENT_DESTROY:
    [[fallthrough]];
  case K::INHERENT_PEEK:
    [[fallthrough]];
  case K::INHERENT_CONSUME:
    [[fallthrough]];
  case K::INHERENT_PROBE:
    [[fallthrough]];
  case K::INHERENT_ITERATE:
    return &this->getContext().acquireRandomSymbolQtype();

  // QUALIFIERS
  case K::NO_MUT:
    [[fallthrough]];
  case K::PARTIAL_MUT:
    [[fallthrough]];
  case K::MUT:
    [[fallthrough]];
  case K::NO_BOUND:
    [[fallthrough]];
  case K::BOUND:
    [[fallthrough]];
  case K::NO_ALIGN:
    [[fallthrough]];
  case K::ALIGN:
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
  case K::BOUND_OF:
    return &this->getContext().acquireUSizeQtype();
  case K::ALIGN_OF:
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
    return &this->getContext().acquireUtf8SliceQtype();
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
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    return this->deducePeekOf(host, expression);
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    return &this->getContext().acquireBooleanQtype();
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    return this->deduceIterateOf(host, expression);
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
  case K::INHERENT_ELEMENT_COUNT_OF:
    [[fallthrough]];
  case K::INHERENT_AT_OF:
    [[fallthrough]];
  case K::INHERENT_DESTROY_OF:
    [[fallthrough]];
  case K::INHERENT_PEEK_OF:
    [[fallthrough]];
  case K::INHERENT_CONSUME_OF:
    [[fallthrough]];
  case K::INHERENT_PROBE_OF:
    [[fallthrough]];
  case K::INHERENT_ITERATE_OF:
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
  case K::STACK_ARRAY_CONCEPT:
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
  case K::INHERENT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case K::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::BOUND_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case K::ALIGN_QUALIFIER_CONCEPT:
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
    rq::QualifiedType *qtype_ptr = this->deduceType(host, branch);
    if (qtype_ptr == nullptr) {
      return nullptr;
    }
    components.push_back(qtype_ptr);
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
  if (!element.getType().getIsGlyph() &&
      element.getType().getSymbolKind() != rq::SymbolKind::INFERENCE_TYPE) {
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
  if (wrap.getWrapper().getSymbolKind() != rq::SymbolKind::PTR_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected a pointer");
    return nullptr;
  }
  return &wrap.getWrapped();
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
  rq::QualifiedType *content_ptr = this->matchQualifiedType(requested, qtype);
  if (content_ptr == nullptr) {
    return nullptr;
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
    RQ_UNHANDLED_ERROR("expected an array, stack array or slice");
    return nullptr;
  }
  rq::Wrap &wrap = rq::dereferencePtr(wrap_ptr);
  rq::SymbolKind kind = wrap.getWrapper().getSymbolKind();
  if (kind != S::SPECIALIZED_ARRAY_SUBSYMBOL &&
      kind != S::STACK_ARRAY_SUBSYMBOL && kind != S::SLICE_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected an array, stack array or slice");
    return nullptr;
  }
  rq::QualifiedType &element = wrap.getWrapped();
  if (element.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Expression &type_ex = value_ex.getNext();
  rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
  if (requested_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
  if (requested.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *element_ptr = this->matchQualifiedType(requested, element);
  if (element_ptr == nullptr) {
    return nullptr;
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
      if (!this->evaluateValue(host, proc_ex, qtype, {})) {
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
  rq::QualifiedType &signature_qtype =
      this->getContext().acquireQualifiedType(signature);
  rq::Ptr &ptr = this->getContext().acquirePtr();
  rq::Wrap &wrap = this->getContext().acquireWrap(ptr, signature_qtype);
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
  rq::QualifiedType *content_ptr = this->matchQualifiedType(requested, qtype);
  if (content_ptr == nullptr) {
    return nullptr;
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
    RQ_UNHANDLED_ERROR("expected an array, stack array or slice");
    return nullptr;
  }
  rq::Wrap &wrap = rq::dereferencePtr(wrap_ptr);
  rq::SymbolKind kind = wrap.getWrapper().getSymbolKind();
  if (kind != S::SPECIALIZED_ARRAY_SUBSYMBOL &&
      kind != S::STACK_ARRAY_SUBSYMBOL && kind != S::SLICE_SUBSYMBOL) {
    RQ_UNHANDLED_ERROR("expected an array, stack array or slice");
    return nullptr;
  }
  rq::QualifiedType &element = wrap.getWrapped();
  if (element.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::Expression &type_ex = value_ex.getNext();
  rq::QualifiedType *requested_ptr = this->evaluateQtype(host, type_ex);
  if (requested_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &requested = rq::dereferencePtr(requested_ptr);
  if (requested.getType().getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  rq::QualifiedType *element_ptr = this->matchQualifiedType(requested, element);
  if (element_ptr == nullptr) {
    return nullptr;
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
  using K = rq::Keyword;
  using PIF = rq::ParameterInfoFlags;
  using QFF = rq::QualifierFuseFlags;
  llvm::SmallVector<rq::ParameterDetail, 4> items;
  bool has_bindings = false;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    bool assigned = branch.getKeyword() == K::ASSIGN;
    bool binding = assigned && branch.getBranch().getKeyword() == K::BINDING;
    if (items.empty()) {
      has_bindings = binding;
    } else if (binding != has_bindings) {
      RQ_UNHANDLED_ERROR("mixed tuple bindings and arguments");
      return nullptr;
    }
    rq::Name name;
    rq::QualifiedType *binding_ptr = nullptr;
    if (assigned) {
      rq::Expression &lhs = branch.getBranch();
      rq::Expression &identifier = binding ? lhs.getBranch() : lhs;
      if (identifier.getKeyword() == K::IDENTIFIER_LITERAL ||
          identifier.getKeyword() == K::AS_IDENTIFIER_OF) {
        name = this->nameSymbol(identifier);
      } else if (!binding || identifier.getKeyword() != K::INFERENCE) {
        RQ_UNHANDLED_ERROR("expected tuple element name");
        return nullptr;
      }
      if (binding && identifier.getNext().getKeyword() != K::INFERENCE) {
        binding_ptr = this->evaluateQtype(host, identifier.getNext());
        if (binding_ptr == nullptr) {
          return nullptr;
        }
      }
    }
    rq::Expression &value = assigned ? branch.getBranch().getNext() : branch;
    rq::QualifiedType *item_ptr = nullptr;
    if (value.getKeyword() == K::INFERENCE) {
      item_ptr = &this->getContext().acquireUninitQtype();
    } else {
      item_ptr = this->deduceType(host, value);
      if (item_ptr == nullptr) {
        return nullptr;
      }
    }
    rq::QualifiedType &item = rq::dereferencePtr(item_ptr);
    if (binding_ptr != nullptr && binding_ptr->getType().getSymbolKind() !=
                                      rq::SymbolKind::INFERENCE_TYPE) {
      item_ptr =
          this->matchQualifiedType(rq::dereferencePtr(binding_ptr), item);
      if (item_ptr == nullptr) {
        return nullptr;
      }
    } else {
      QFF flags =
          binding_ptr == nullptr ? QFF::DEFAULT : binding_ptr->getFlags();
      if (!rq::getHasSome(flags, QFF::TEXTUAL_MASK)) {
        flags |= item.getFlags() & QFF::TEXTUAL;
      }
      unsigned bound = binding_ptr == nullptr ? 0 : binding_ptr->getBound();
      unsigned alignment =
          binding_ptr == nullptr ? 0 : binding_ptr->getAlignment();
      item_ptr = &this->getContext().acquireQualifiedType(item.getType(), flags,
                                                          bound, alignment);
    }
    PIF flags = has_bindings || !name.getIsEmpty() ? PIF::NONPOSITIONAL
                                                   : PIF::POSITIONAL;
    items.emplace_back(name, rq::dereferencePtr(item_ptr),
                       rq::ModifierFuseFlags::NONE, flags, nullptr);
  }
  rq::LayoutType &layout = this->getContext().acquireLayoutType(items);
  return &this->getContext().acquireQualifiedType(layout);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceSpecialize(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceArray(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  std::size_t count = 0;
  rq::QualifiedType *element_ptr = nullptr;
  for (rq::Expression &branch : expression.getBranchSubrange()) {
    rq::QualifiedType *item_ptr = this->deduceType(host, branch);
    if (item_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &item = rq::dereferencePtr(item_ptr);
    S kind = item.getType().getSymbolKind();
    if (kind == S::VOID_TYPE || kind == S::NO_RETURN_TYPE) {
      RQ_UNHANDLED_ERROR("invalid array element type");
      return nullptr;
    }
    if (element_ptr == nullptr) {
      element_ptr = &this->getContext().acquireQualifiedType(
          item.getType(), item.getFlags() & QFF::TEXTUAL);
    } else {
      element_ptr =
          this->getCommonElementType(rq::dereferencePtr(element_ptr), item);
      if (element_ptr == nullptr) {
        RQ_UNHANDLED_ERROR("incompatible array element types");
        return nullptr;
      }
    }
    ++count;
  }
  if (element_ptr == nullptr) {
    element_ptr = &this->getContext().acquireQualifiedType(
        this->getContext().acquireInferenceType());
  }
  rq::SpecializedArraySubsymbol &array =
      this->getContext().acquireSpecializedArraySubsymbol(count);
  rq::Wrap &wrap =
      this->getContext().acquireWrap(array, rq::dereferencePtr(element_ptr));
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::getCommonElementType(rq::QualifiedType &first,
                                rq::QualifiedType &second) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  rq::Symbol &a = first.getType();
  rq::Symbol &b = second.getType();
  S a_kind = a.getSymbolKind();
  S b_kind = b.getSymbolKind();
  if (a_kind == S::INFERENCE_TYPE || a_kind == S::UNINIT_TYPE) {
    return &this->getContext().acquireQualifiedType(b, second.getFlags() &
                                                           QFF::TEXTUAL);
  }
  if (b_kind == S::INFERENCE_TYPE || b_kind == S::UNINIT_TYPE) {
    return &this->getContext().acquireQualifiedType(a, first.getFlags() &
                                                           QFF::TEXTUAL);
  }
  if (a_kind == S::INDETERMINATE_TYPE || b_kind == S::INDETERMINATE_TYPE) {
    rq::QualifiedType &known = a_kind == S::INDETERMINATE_TYPE ? second : first;
    if (known.getType().getIsPartialType()) {
      return &this->getContext().acquireIndeterminateQtype();
    }
    return &this->getContext().acquireQualifiedType(
        known.getType(), known.getFlags() & QFF::TEXTUAL);
  }
  if (a == b) {
    return &this->getContext().acquireQualifiedType(
        a, first.getFlags() & second.getFlags() & QFF::TEXTUAL);
  }
  if (a_kind == S::INTEGER_LITERAL_TYPE || a_kind == S::FLOAT_LITERAL_TYPE) {
    return this->getCommonArithmeticType(&first, &second);
  }
  if (b_kind == S::INTEGER_LITERAL_TYPE || b_kind == S::FLOAT_LITERAL_TYPE) {
    return this->getCommonArithmeticType(&second, &first);
  }
  if (a_kind == S::GLYPH_LITERAL_TYPE && b.getIsGlyph()) {
    return &this->getContext().acquireQualifiedType(b);
  }
  if (b_kind == S::GLYPH_LITERAL_TYPE && a.getIsGlyph()) {
    return &this->getContext().acquireQualifiedType(a);
  }
  if (a_kind == S::STRING_LITERAL_TYPE || b_kind == S::STRING_LITERAL_TYPE) {
    return this->getCommonConcatenateType(&first, &second);
  }
  if (a.getIsWrap() && b.getIsWrap()) {
    rq::Wrap &lhs = llvm::cast<rq::Wrap>(a);
    rq::Wrap &rhs = llvm::cast<rq::Wrap>(b);
    if (lhs.getWrapper() != rhs.getWrapper() ||
        (!a.getIsArray() && !a.getIsStackArray() && !a.getIsSequence())) {
      return nullptr;
    }
    rq::QualifiedType *content_ptr =
        this->getCommonElementType(lhs.getWrapped(), rhs.getWrapped());
    if (content_ptr == nullptr) {
      return nullptr;
    }
    rq::Wrap &wrap = this->getContext().acquireWrap(
        lhs.getWrapper(), rq::dereferencePtr(content_ptr));
    return &this->getContext().acquireQualifiedType(wrap);
  }
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceStackArray(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  rq::Expression &type_ex = expression.getBranch().getNext();
  rq::QualifiedType *element_ptr = this->evaluateQtype(host, type_ex);
  if (element_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &element = rq::dereferencePtr(element_ptr);
  S kind = element.getType().getSymbolKind();
  if (kind == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  if (kind == S::VOID_TYPE || kind == S::NO_RETURN_TYPE ||
      kind == S::UNKNOWN_TYPE || kind == S::UNINIT_TYPE) {
    RQ_UNHANDLED_ERROR("invalid stack array element type");
    return nullptr;
  }
  rq::StackArray &array = this->getContext().acquireStackArray();
  rq::Wrap &wrap = this->getContext().acquireWrap(array, element);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceNextVariadicArgumentOf(rq::SymbolTable &host,
                                        rq::Expression &expression) {
  rq::Expression &type_ex = expression.getBranch().getNext();
  return this->evaluateQtype(host, type_ex);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceSequence(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  rq::Expression &start = expression.getBranch();
  rq::QualifiedType *element_ptr = this->deduceType(host, start);
  if (element_ptr == nullptr) {
    return nullptr;
  }
  rq::WhilstKind condition = rq::WhilstKind::FOREVER;
  rq::DoKind step = rq::DoKind::INCREMENT;
  for (rq::Expression &stage : start.getNextSubrange()) {
    if (stage.getCanBeWhilst() && condition == rq::WhilstKind::FOREVER) {
      condition = rq::getWhilst(stage.getKeyword());
    } else if (stage.getCanBeDo() && step == rq::DoKind::INCREMENT) {
      step = rq::getDo(stage.getKeyword());
    } else {
      RQ_UNHANDLED_ERROR("invalid or repeated sequence stage");
      return nullptr;
    }
    rq::QualifiedType *operand_ptr = this->deduceType(host, stage.getBranch());
    if (operand_ptr == nullptr) {
      return nullptr;
    }
    element_ptr = this->getCommonElementType(rq::dereferencePtr(element_ptr),
                                             rq::dereferencePtr(operand_ptr));
    if (element_ptr == nullptr) {
      RQ_UNHANDLED_ERROR("incompatible sequence operand types");
      return nullptr;
    }
  }
  rq::QualifiedType &element = rq::dereferencePtr(element_ptr);
  rq::Symbol &type = element.getType();
  if (!type.getIsNumeric() && type.getSymbolKind() != S::INTEGER_LITERAL_TYPE &&
      type.getSymbolKind() != S::FLOAT_LITERAL_TYPE &&
      type.getSymbolKind() != S::INDETERMINATE_TYPE) {
    RQ_UNHANDLED_ERROR("expected a numeric sequence element type");
    return nullptr;
  }
  S kind = S::FINITE_SEQUENCE_SUBSYMBOL;
  if (condition == rq::WhilstKind::FOREVER) {
    kind = S::INFINITE_SEQUENCE_SUBSYMBOL;
  } else if (step == rq::DoKind::INCREMENT) {
    kind = S::INTERVAL_SUBSYMBOL;
  }
  rq::SequenceSubsymbol &sequence =
      this->getContext().acquireSequenceSubsymbol(kind, condition, step);
  rq::Wrap &wrap = this->getContext().acquireWrap(sequence, element);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceMemberOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceGetOf(rq::SymbolTable &host, rq::Expression &expression) {
  rq::Expression &type_ex = expression.getBranch().getNext();
  return this->evaluateQtype(host, type_ex);
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceAtOf(rq::SymbolTable &host, rq::Expression &expression) {
  using S = rq::SymbolKind;
  rq::QualifiedType *qtype_ptr = this->deduceType(host, expression.getBranch());
  if (qtype_ptr == nullptr) {
    return nullptr;
  }
  rq::Symbol &receiver = rq::dereferencePtr(qtype_ptr).getType();
  bool is_ref = receiver.getIsRef();
  rq::Symbol &type =
      is_ref ? llvm::cast<rq::Wrap>(receiver).getWrapped().getType() : receiver;
  if (type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return &this->getContext().acquireIndeterminateQtype();
  }
  if (type.getIsImplementation() || type.getIsSynonymType()) {
    RQ_TODO_IMPLEMENTATION();
  }
  if (!type.getIsArray() && !type.getIsStackArray() && !type.getIsSlice()) {
    RQ_UNHANDLED_ERROR("expected an indexable type");
    return nullptr;
  }
  rq::QualifiedType &element = llvm::cast<rq::Wrap>(type).getWrapped();
  if (!is_ref) {
    return &element;
  }
  rq::Ref &ref = this->getContext().acquireRef();
  rq::Wrap &wrap = this->getContext().acquireWrap(ref, element);
  return &this->getContext().acquireQualifiedType(wrap);
}

[[nodiscard]] rq::QualifiedType *
Generator::deducePeekOf(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::QualifiedType *
Generator::deduceIterateOf(rq::SymbolTable &host, rq::Expression &expression) {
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

[[nodiscard]] rq::QualifiedType *
Generator::completeQualifiedType(rq::QualifiedType &qtype) {
  using S = rq::SymbolKind;
  rq::Symbol &type = qtype.getType();
  switch (type.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    return &this->getContext().acquireSIntQtype(
        qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  case S::FLOAT_LITERAL_TYPE:
    return &this->getContext().acquireSingleQtype(
        qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  case S::STRING_LITERAL_TYPE:
    return &this->getContext().acquireUtf8SliceQtype(
        qtype.getFlags() | rq::QualifierFuseFlags::TEXTUAL, qtype.getBound(),
        qtype.getAlignment());
  case S::GLYPH_LITERAL_TYPE:
    return &this->getContext().acquireUtf32Qtype(
        qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  case S::RANDOM_SYMBOL_TYPE:
    return &this->getContext().acquireAnyQtype(
        qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  case S::UNINIT_TYPE:
    RQ_UNHANDLED_ERROR("invalid uninit type");
  case S::INDETERMINATE_TYPE:
    RQ_UNHANDLED_ERROR("invalid indeterminate type");

  // SEQUENCE TYPES
  case S::WHILST_TYPE:
    [[fallthrough]];
  case S::DO_TYPE:
    return &qtype;

  // FIGURATIVE
  case S::UNKNOWN_TYPE:
    return &qtype;
  case S::INFERENCE_TYPE:
    RQ_UNHANDLED_ERROR("no deductive type inference target");
  case S::VOID_TYPE:
    [[fallthrough]];
  case S::NO_RETURN_TYPE:
    return &qtype;

  // REFLECTION TYPES
  case S::EXPRESSION_TYPE:
    [[fallthrough]];
  case S::EXPRESSION_RANGE_TYPE:
    [[fallthrough]];
  case S::SYMBOL_RANGE_TYPE:
    return &qtype;

  // FITTING PRIMITIVE TYPES
  case S::FITTING_FSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_FUINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LUINT_TYPE:
    return &qtype;

  // PLATFORM PRIMITIVE TYPES
  case S::BOOLEAN_TYPE:
    [[fallthrough]];
  case S::HALF_TYPE:
    [[fallthrough]];
  case S::SINGLE_TYPE:
    [[fallthrough]];
  case S::DOUBLE_TYPE:
    [[fallthrough]];
  case S::QUADRUPLE_TYPE:
    [[fallthrough]];
  case S::SINT_TYPE:
    [[fallthrough]];
  case S::UINT_TYPE:
    [[fallthrough]];
  case S::SSIZE_TYPE:
    [[fallthrough]];
  case S::USIZE_TYPE:
    [[fallthrough]];
  case S::SINDEX_TYPE:
    [[fallthrough]];
  case S::UINDEX_TYPE:
    [[fallthrough]];
  case S::CHAR_TYPE:
    return &qtype;

  // STANDARD PRIMITIVE TYPE
  case S::BINARY16_TYPE:
    [[fallthrough]];
  case S::BINARY32_TYPE:
    [[fallthrough]];
  case S::BINARY64_TYPE:
    [[fallthrough]];
  case S::BINARY128_TYPE:
    [[fallthrough]];
  case S::BFLOAT16_TYPE:
    [[fallthrough]];
  case S::ASCII_TYPE:
    [[fallthrough]];
  case S::UTF8_TYPE:
    [[fallthrough]];
  case S::UTF32_TYPE:
    return &qtype;

  // SCALED PRIMITIVE TYPES
  case S::SCALED_SINT_TYPE:
    [[fallthrough]];
  case S::SCALED_UINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FUINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LUINT_TYPE:
    return &qtype;

  // MODIFIERS
  case S::NO_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANCHOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::INITS_MODIFIER:
    RQ_UNREACHABLE();
  case S::RESIDENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::FLANK_MODIFIER:
    RQ_UNREACHABLE();
  case S::TRANSPARENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::OPAQUE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRIVATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PUBLIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::INTERNAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPORT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PARTIALLY_MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTANT_MODIFIER:
    RQ_UNREACHABLE();
  case S::EAGER_MODIFIER:
    RQ_UNREACHABLE();
  case S::LAZY_MODIFIER:
    RQ_UNREACHABLE();
  case S::POST_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ALIAS_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENUMERATOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONCEPT_MODIFIER:
    RQ_UNREACHABLE();
  case S::RUNTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::COMTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANYTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRESET_MODIFIER:
    RQ_UNREACHABLE();
  case S::SINGLETON_MODIFIER:
    RQ_UNREACHABLE();
  case S::CAPTURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::LINKED_MODIFIER:
    RQ_UNREACHABLE();
  case S::INLINE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::IMPURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::STANDARD_MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::PACK_MODIFIER:
    RQ_UNREACHABLE();
  case S::EQUIVOCAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::LIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::UNLIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::SUPPORTED_MODIFIER:
    RQ_UNREACHABLE();
  case S::DEPRECIATED_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPERIMENTAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::MOVABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::COPYABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INVARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::VARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::POLYADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::BEST_LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::TEMPLATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::OVERLOAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTRAINT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::AUTO_MODIFIER:
    RQ_UNREACHABLE();
  case S::DIRECT_MODIFIER:
    RQ_UNREACHABLE();
  case S::VIRTUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::REQUIRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENSURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ELEMENT_COUNT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_AT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_DESTROY_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PEEK_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_CONSUME_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PROBE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ITERATE_MODIFIER:
    RQ_UNREACHABLE();

  // QUALIFIERS
  case S::NO_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::PARTIAL_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();
  case S::TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();

  // ATTACHED ATTRIBUTES
  case S::ATTACHED_MODIFIER:
    RQ_UNREACHABLE();
  case S::ATTACHED_QUALIFIER:
    RQ_UNREACHABLE();

  // BUILTIN CONCEPTS
  case S::ANY_CONCEPT:
    [[fallthrough]];
  case S::TYPE_CONCEPT:
    [[fallthrough]];
  case S::COMTIME_CONCEPT:
    [[fallthrough]];
  case S::RUNTIME_CONCEPT:
    [[fallthrough]];
  case S::ANYTIME_CONCEPT:
    [[fallthrough]];
  case S::ITERATOR_CONCEPT:
    [[fallthrough]];
  case S::ROUTE_CONCEPT:
    [[fallthrough]];
  case S::FIGURATIVE_CONCEPT:
    [[fallthrough]];
  case S::REFLECTION_CONCEPT:
    [[fallthrough]];
  case S::PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::FITTING_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::STANDARD_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SCALED_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SIGNED_CONCEPT:
    [[fallthrough]];
  case S::UNSIGNED_CONCEPT:
    [[fallthrough]];
  case S::INT_CONCEPT:
    [[fallthrough]];
  case S::EXACT_INT_CONCEPT:
    [[fallthrough]];
  case S::FAST_INT_CONCEPT:
    [[fallthrough]];
  case S::LEAST_INT_CONCEPT:
    [[fallthrough]];
  case S::FLOAT_CONCEPT:
    [[fallthrough]];
  case S::BINARY_CONCEPT:
    [[fallthrough]];
  case S::BFLOAT_CONCEPT:
    [[fallthrough]];
  case S::GLYPH_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_CONCEPT:
    [[fallthrough]];
  case S::SUBSYMBOL_CONCEPT:
    [[fallthrough]];
  case S::ARRAY_CONCEPT:
    [[fallthrough]];
  case S::STACK_ARRAY_CONCEPT:
    [[fallthrough]];
  case S::REF_CONCEPT:
    [[fallthrough]];
  case S::PTR_CONCEPT:
    [[fallthrough]];
  case S::SLICE_CONCEPT:
    [[fallthrough]];
  case S::SPLIT_CONCEPT:
    [[fallthrough]];
  case S::COMPOSITION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTION_CONCEPT:
    [[fallthrough]];
  case S::MODULE_CONCEPT:
    [[fallthrough]];
  case S::IMPORT_CONCEPT:
    [[fallthrough]];
  case S::PORTAL_CONCEPT:
    [[fallthrough]];
  case S::REALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONFORMITY_CONCEPT:
    [[fallthrough]];
  case S::TRIP_CONCEPT:
    [[fallthrough]];
  case S::JUXT_CONCEPT:
    [[fallthrough]];
  case S::SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::INTERVAL_CONCEPT:
    [[fallthrough]];
  case S::INFINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::FINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_DECLARATION_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_CONCEPT:
    [[fallthrough]];
  case S::ENUMERATOR_CONCEPT:
    [[fallthrough]];
  case S::VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::POST_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_LIST_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_CONCEPT:
    [[fallthrough]];
  case S::PLACEMENT_CONCEPT:
    [[fallthrough]];
  case S::SYNONYM_CONCEPT:
    [[fallthrough]];
  case S::SYMBOL_TABLE_CONCEPT:
    [[fallthrough]];
  case S::NAMESPACE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SWITCH_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::CASE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::FOR_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::WHILE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SCOPE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CLASS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ENUM_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::PROC_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::PROC_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONTAINER_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VISIBILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ACCESS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUTABILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DIALECT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::TENURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CLOSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LINKAGE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MANGLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::PACK_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MOVABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::COPYABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VARIADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::POLYADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::OFFSET_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DEDUCTION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::REQUIRE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ENSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INHERENT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::BOUND_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ALIGN_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::UNINIT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_QUALIFIER_CONCEPT:
    return &qtype;

  // VARIADIC ARGUMENTS
  case S::VARIADIC_ARGUMENTS_TYPE:
    return &qtype;

  // QUALIFIED TYPE
  case S::QUALIFIED_TYPE:
    RQ_UNREACHABLE();

  // WRAP
  case S::WRAP:
    return this->completeWrap(qtype);

  // SUBSYMBOLS
  case S::ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::STACK_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::REF_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::PTR_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SLICE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPLIT_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::GENERIC_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::COMPOSITION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INTERVAL_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();

  // MODULES
  case S::MODULE:
    RQ_UNREACHABLE();

  // IMPORTS
  case S::IMPORT:
    RQ_UNREACHABLE();

  // REALIZATION
  case S::REALIZATION:
    RQ_UNREACHABLE();

  // CONFORMITY
  case S::CONFORMITY:
    RQ_UNREACHABLE();

  // JUXT LIST
  case S::JUXT_TYPE:
    return this->completeJuxtType(qtype);

  // TRIP
  case S::TRIP:
    RQ_UNREACHABLE();

  // EAGER DECLARATIONS
  case S::ANCHOR:
    RQ_UNREACHABLE();
  case S::ENUMERATOR:
    RQ_UNREACHABLE();
  case S::POST_EAGER_VARIABLE:
    RQ_UNREACHABLE();
  case S::PRE_EAGER_VARIABLE:
    RQ_UNREACHABLE();

  // PARAMETERS
  case S::SIGNATURE_PARAMETER:
    RQ_UNREACHABLE();
  case S::LAYOUT_PARAMETER:
    RQ_UNREACHABLE();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    return &qtype;
  case S::LAYOUT_TYPE:
    return this->completeLayoutType(qtype);

  // PLACEMENTS
  case S::PLACEMENT_TYPE:
    return &qtype;

  // SYNONYMS
  case S::SYNONYM_TYPE:
    return &qtype;
  case S::IDENTIFIED_SYNONYM_TYPE:
    return &qtype;

  // SYMBOL TABLES
  case S::C_TABLE:
    RQ_UNREACHABLE();
  case S::NAMESPACE:
    RQ_UNREACHABLE();

  // EAGER SCOPING STATEMENTS
  case S::IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SWITCH_STATEMENT:
    RQ_UNREACHABLE();
  case S::CASE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOR_STATEMENT:
    RQ_UNREACHABLE();
  case S::WHILE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SCOPE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOLD_STATEMENT:
    RQ_UNREACHABLE();

  // OVERLOADS
  case S::CLASS_OVERLOAD:
    return &qtype;
  case S::ENUM_OVERLOAD:
    return &qtype;
  case S::INTERFACE_OVERLOAD:
    return &qtype;
  case S::ADAPTER_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PROC_OVERLOAD:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PORTAL:
    RQ_UNREACHABLE();
  case S::ALIAS_OVERLOAD:
    RQ_UNREACHABLE();
  case S::CONCEPT_OVERLOAD:
    return &qtype;
  case S::VARIANT_OVERLOAD:
    return &qtype;

  // SPECIALIZATIONS
  case S::CLASS_SPECIALIZATION:
    return &qtype;
  case S::ENUM_SPECIALIZATION:
    return &qtype;
  case S::INTERFACE_SPECIALIZATION:
    return &qtype;
  case S::ADAPTER_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::PROC_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::ALIAS_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::CONCEPT_SPECIALIZATION:
    return &qtype;
  case S::VARIANT_SPECIALIZATION:
    return &qtype;

  // TEMPLATES
  case S::CLASS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ENUM_TEMPLATE:
    RQ_UNREACHABLE();
  case S::INTERFACE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ADAPTER_TEMPLATE:
    RQ_UNREACHABLE();
  case S::PROC_TEMPLATE:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ALIAS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::CONCEPT_TEMPLATE:
    RQ_UNREACHABLE();
  case S::VARIANT_TEMPLATE:
    RQ_UNREACHABLE();

  // POLYMORPHS
  case S::CLASS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ENUM_POLYMORPH:
    RQ_UNREACHABLE();
  case S::INTERFACE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ADAPTER_POLYMORPH:
    RQ_UNREACHABLE();
  case S::PROC_POLYMORPH:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ALIAS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::CONCEPT_POLYMORPH:
    RQ_UNREACHABLE();
  case S::VARIANT_POLYMORPH:
    RQ_UNREACHABLE();

  case S::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::QualifiedType *
Generator::completeWrap(rq::QualifiedType &qtype) {
  rq::Wrap &incomplete_wrap = llvm::cast<rq::Wrap>(qtype.getType());
  rq::Symbol &incomplete_wrapper = incomplete_wrap.getWrapper();
  rq::Symbol *complete_wrapper_ptr =
      this->completeSubsymbol(incomplete_wrapper);
  if (complete_wrapper_ptr == nullptr) {
    return nullptr;
  }
  rq::Symbol &complete_wrapper = rq::dereferencePtr(complete_wrapper_ptr);
  rq::QualifiedType &incomplete_wrapped = incomplete_wrap.getWrapped();
  rq::QualifiedType *complete_wrapped_ptr =
      this->completeQualifiedType(incomplete_wrapped);
  if (complete_wrapped_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &complete_wrapped =
      rq::dereferencePtr(complete_wrapped_ptr);
  rq::Wrap &complete_wrap =
      this->getContext().acquireWrap(complete_wrapper, complete_wrapped);
  rq::QualifiedType &complete_qtype = this->getContext().acquireQualifiedType(
      complete_wrap, qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  return &complete_qtype;
}

[[nodiscard]] rq::Symbol *Generator::completeSubsymbol(rq::Symbol &subsymbol) {
  using S = rq::SymbolKind;
  switch (subsymbol.getSymbolKind()) {
  case S::INDETERMINATE_TYPE:
    RQ_UNHANDLED_ERROR("indeterminate subsymbol");
    return nullptr;
  case S::INFERENCE_TYPE:
    [[fallthrough]];
  case S::ARRAY_SUBSYMBOL:
    RQ_UNHANDLED_ERROR("no deductive type inference target");
    return nullptr;
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    [[fallthrough]];
  case S::STACK_ARRAY_SUBSYMBOL:
    [[fallthrough]];
  case S::REF_SUBSYMBOL:
    [[fallthrough]];
  case S::PTR_SUBSYMBOL:
    [[fallthrough]];
  case S::SLICE_SUBSYMBOL:
    [[fallthrough]];
  case S::SPLIT_SUBSYMBOL:
    [[fallthrough]];
  case S::GENERIC_SUBSYMBOL:
    [[fallthrough]];
  case S::COMPOSITION_SUBSYMBOL:
    return &subsymbol;
  case S::ADAPTION_SUBSYMBOL:
    RQ_UNHANDLED_ERROR("no deductive type inference target");
    return nullptr;
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    [[fallthrough]];
  case S::INTERVAL_SUBSYMBOL:
    [[fallthrough]];
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    [[fallthrough]];
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    return &subsymbol;

  default:
    break;
  }
  RQ_UNHANDLED_ERROR("invalid subsymbol");
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::completeJuxtType(rq::QualifiedType &qtype) {
  llvm::SmallVector<rq::QualifiedType *, 4> complete_items{};
  rq::JuxtType &incomplete_juxt = llvm::cast<rq::JuxtType>(qtype.getType());
  for (rq::QualifiedType &incomplete_item : incomplete_juxt.getItemSubrange()) {
    rq::QualifiedType *complete_item_ptr =
        this->completeQualifiedType(incomplete_item);
    if (complete_item_ptr == nullptr) {
      return nullptr;
    }
    complete_items.push_back(complete_item_ptr);
  }
  rq::NodeList<rq::QualifiedType> qtype_list;
  for (rq::QualifiedType *complete_item_ptr : llvm::reverse(complete_items)) {
    rq::QualifiedType &complete_item = rq::dereferencePtr(complete_item_ptr);
    qtype_list.insertFront(this->getContext(), complete_item);
  }
  rq::JuxtType &complete_juxt =
      this->getContext().acquireJuxtType(std::move(qtype_list));
  rq::QualifiedType &complete_qtype = this->getContext().acquireQualifiedType(
      complete_juxt, qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
  return &complete_qtype;
}

[[nodiscard]] rq::QualifiedType *
Generator::completeLayoutType(rq::QualifiedType &qtype) {
  rq::LayoutType &layout = llvm::cast<rq::LayoutType>(qtype.getType());
  llvm::SmallVector<rq::ParameterDetail, 4> items;
  for (rq::Parameter &item : layout.getParameterSubrange()) {
    rq::QualifiedType *type_ptr = this->completeQualifiedType(item.getType());
    if (type_ptr == nullptr) {
      return nullptr;
    }
    rq::QualifiedType &type = rq::dereferencePtr(type_ptr);
    items.emplace_back(item.getName(), type, item.getModifierFuseFlags(),
                       item.getParameterFlags(), item.getDefaultPtr(),
                       item.getLocation());
  }
  rq::LayoutType &complete = this->getContext().acquireLayoutType(items);
  return &this->getContext().acquireQualifiedType(
      complete, qtype.getFlags(), qtype.getBound(), qtype.getAlignment());
}

[[nodiscard]] rq::QualifiedType *
Generator::matchQualifiedType(rq::QualifiedType &partial_dest_qtype,
                              rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  rq::Symbol &dest_type = partial_dest_qtype.getType();
  switch (dest_type.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    [[fallthrough]];
  case S::FLOAT_LITERAL_TYPE:
    [[fallthrough]];
  case S::STRING_LITERAL_TYPE:
    [[fallthrough]];
  case S::GLYPH_LITERAL_TYPE:
    [[fallthrough]];
  case S::RANDOM_SYMBOL_TYPE:
    [[fallthrough]];
  case S::UNINIT_TYPE:
    [[fallthrough]];
  case S::INDETERMINATE_TYPE:
    RQ_UNHANDLED_ERROR("invalid partial destination type");

  // SEQUENCE TYPES
  case S::WHILST_TYPE:
    [[fallthrough]];
  case S::DO_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // FIGURATIVE
  case S::UNKNOWN_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);
  case S::INFERENCE_TYPE:
    return this->matchInferenceType(partial_dest_qtype, partial_src_qtype);

  case S::VOID_TYPE:
    [[fallthrough]];
  case S::NO_RETURN_TYPE:
    RQ_UNHANDLED_ERROR("invalid destination type");

  // REFLECTION TYPES
  case S::EXPRESSION_TYPE:
    [[fallthrough]];
  case S::EXPRESSION_RANGE_TYPE:
    [[fallthrough]];
  case S::SYMBOL_RANGE_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // FITTING PRIMITIVE TYPES
  case S::FITTING_FSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_FUINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LUINT_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // PLATFORM PRIMITIVE TYPES
  case S::BOOLEAN_TYPE:
    [[fallthrough]];
  case S::HALF_TYPE:
    [[fallthrough]];
  case S::SINGLE_TYPE:
    [[fallthrough]];
  case S::DOUBLE_TYPE:
    [[fallthrough]];
  case S::QUADRUPLE_TYPE:
    [[fallthrough]];
  case S::SINT_TYPE:
    [[fallthrough]];
  case S::UINT_TYPE:
    [[fallthrough]];
  case S::SSIZE_TYPE:
    [[fallthrough]];
  case S::USIZE_TYPE:
    [[fallthrough]];
  case S::SINDEX_TYPE:
    [[fallthrough]];
  case S::UINDEX_TYPE:
    [[fallthrough]];
  case S::CHAR_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // STANDARD PRIMITIVE TYPE
  case S::BINARY16_TYPE:
    [[fallthrough]];
  case S::BINARY32_TYPE:
    [[fallthrough]];
  case S::BINARY64_TYPE:
    [[fallthrough]];
  case S::BINARY128_TYPE:
    [[fallthrough]];
  case S::BFLOAT16_TYPE:
    [[fallthrough]];
  case S::ASCII_TYPE:
    [[fallthrough]];
  case S::UTF8_TYPE:
    [[fallthrough]];
  case S::UTF32_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // SCALED PRIMITIVE TYPES
  case S::SCALED_SINT_TYPE:
    [[fallthrough]];
  case S::SCALED_UINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FUINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LUINT_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // MODIFIERS
  case S::NO_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANCHOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::INITS_MODIFIER:
    RQ_UNREACHABLE();
  case S::RESIDENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::FLANK_MODIFIER:
    RQ_UNREACHABLE();
  case S::TRANSPARENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::OPAQUE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRIVATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PUBLIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::INTERNAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPORT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PARTIALLY_MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTANT_MODIFIER:
    RQ_UNREACHABLE();
  case S::EAGER_MODIFIER:
    RQ_UNREACHABLE();
  case S::LAZY_MODIFIER:
    RQ_UNREACHABLE();
  case S::POST_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ALIAS_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENUMERATOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONCEPT_MODIFIER:
    RQ_UNREACHABLE();
  case S::RUNTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::COMTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANYTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRESET_MODIFIER:
    RQ_UNREACHABLE();
  case S::SINGLETON_MODIFIER:
    RQ_UNREACHABLE();
  case S::CAPTURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::LINKED_MODIFIER:
    RQ_UNREACHABLE();
  case S::INLINE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::IMPURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::STANDARD_MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::PACK_MODIFIER:
    RQ_UNREACHABLE();
  case S::EQUIVOCAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::LIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::UNLIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::SUPPORTED_MODIFIER:
    RQ_UNREACHABLE();
  case S::DEPRECIATED_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPERIMENTAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::MOVABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::COPYABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INVARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::VARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::POLYADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::BEST_LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::TEMPLATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::OVERLOAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTRAINT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::AUTO_MODIFIER:
    RQ_UNREACHABLE();
  case S::DIRECT_MODIFIER:
    RQ_UNREACHABLE();
  case S::VIRTUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::REQUIRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENSURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ELEMENT_COUNT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_AT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_DESTROY_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PEEK_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_CONSUME_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PROBE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ITERATE_MODIFIER:
    RQ_UNREACHABLE();

  // QUALIFIERS
  case S::NO_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::PARTIAL_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();
  case S::TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();

  // ATTACHED ATTRIBUTES
  case S::ATTACHED_MODIFIER:
    RQ_UNREACHABLE();
  case S::ATTACHED_QUALIFIER:
    RQ_UNREACHABLE();

  // BUILTIN CONCEPTS
  case S::ANY_CONCEPT:
    [[fallthrough]];
  case S::TYPE_CONCEPT:
    [[fallthrough]];
  case S::COMTIME_CONCEPT:
    [[fallthrough]];
  case S::RUNTIME_CONCEPT:
    [[fallthrough]];
  case S::ANYTIME_CONCEPT:
    [[fallthrough]];
  case S::ITERATOR_CONCEPT:
    [[fallthrough]];
  case S::ROUTE_CONCEPT:
    [[fallthrough]];
  case S::FIGURATIVE_CONCEPT:
    [[fallthrough]];
  case S::REFLECTION_CONCEPT:
    [[fallthrough]];
  case S::PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::FITTING_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::STANDARD_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SCALED_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SIGNED_CONCEPT:
    [[fallthrough]];
  case S::UNSIGNED_CONCEPT:
    [[fallthrough]];
  case S::INT_CONCEPT:
    [[fallthrough]];
  case S::EXACT_INT_CONCEPT:
    [[fallthrough]];
  case S::FAST_INT_CONCEPT:
    [[fallthrough]];
  case S::LEAST_INT_CONCEPT:
    [[fallthrough]];
  case S::FLOAT_CONCEPT:
    [[fallthrough]];
  case S::BINARY_CONCEPT:
    [[fallthrough]];
  case S::BFLOAT_CONCEPT:
    [[fallthrough]];
  case S::GLYPH_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_CONCEPT:
    [[fallthrough]];
  case S::SUBSYMBOL_CONCEPT:
    [[fallthrough]];
  case S::ARRAY_CONCEPT:
    [[fallthrough]];
  case S::STACK_ARRAY_CONCEPT:
    [[fallthrough]];
  case S::REF_CONCEPT:
    [[fallthrough]];
  case S::PTR_CONCEPT:
    [[fallthrough]];
  case S::SLICE_CONCEPT:
    [[fallthrough]];
  case S::SPLIT_CONCEPT:
    [[fallthrough]];
  case S::COMPOSITION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTION_CONCEPT:
    [[fallthrough]];
  case S::MODULE_CONCEPT:
    [[fallthrough]];
  case S::IMPORT_CONCEPT:
    [[fallthrough]];
  case S::PORTAL_CONCEPT:
    [[fallthrough]];
  case S::REALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONFORMITY_CONCEPT:
    [[fallthrough]];
  case S::TRIP_CONCEPT:
    [[fallthrough]];
  case S::JUXT_CONCEPT:
    [[fallthrough]];
  case S::SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::INTERVAL_CONCEPT:
    [[fallthrough]];
  case S::INFINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::FINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_DECLARATION_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_CONCEPT:
    [[fallthrough]];
  case S::ENUMERATOR_CONCEPT:
    [[fallthrough]];
  case S::VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::POST_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_LIST_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_CONCEPT:
    [[fallthrough]];
  case S::PLACEMENT_CONCEPT:
    [[fallthrough]];
  case S::SYNONYM_CONCEPT:
    [[fallthrough]];
  case S::SYMBOL_TABLE_CONCEPT:
    [[fallthrough]];
  case S::NAMESPACE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SWITCH_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::CASE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::FOR_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::WHILE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SCOPE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CLASS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ENUM_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::PROC_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::PROC_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONTAINER_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VISIBILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ACCESS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUTABILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DIALECT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::TENURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CLOSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LINKAGE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MANGLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::PACK_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MOVABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::COPYABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VARIADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::POLYADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::OFFSET_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DEDUCTION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::REQUIRE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ENSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INHERENT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::BOUND_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ALIGN_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::UNINIT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_QUALIFIER_CONCEPT:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // VARIADIC ARGUMENTS
  case S::VARIADIC_ARGUMENTS_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // QUALIFIED TYPE
  case S::QUALIFIED_TYPE:
    RQ_UNREACHABLE();

  // WRAP
  case S::WRAP:
    return this->matchWrap(partial_dest_qtype, partial_src_qtype);

  // SUBSYMBOLS
  case S::ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::STACK_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::REF_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::PTR_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SLICE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPLIT_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::GENERIC_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::COMPOSITION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INTERVAL_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();

  // MODULES
  case S::MODULE:
    RQ_UNREACHABLE();

  // IMPORTS
  case S::IMPORT:
    RQ_UNREACHABLE();

  // REALIZATION
  case S::REALIZATION:
    RQ_UNREACHABLE();

  // CONFORMITY
  case S::CONFORMITY:
    RQ_UNREACHABLE();

  // JUXT LIST
  case S::JUXT_TYPE:
    return this->matchJuxtType(partial_dest_qtype, partial_src_qtype);

  // TRIP
  case S::TRIP:
    RQ_UNREACHABLE();

  // EAGER DECLARATIONS
  case S::ANCHOR:
    RQ_UNREACHABLE();
  case S::ENUMERATOR:
    RQ_UNREACHABLE();
  case S::POST_EAGER_VARIABLE:
    RQ_UNREACHABLE();
  case S::PRE_EAGER_VARIABLE:
    RQ_UNREACHABLE();

  // PARAMETERS
  case S::SIGNATURE_PARAMETER:
    RQ_UNREACHABLE();
  case S::LAYOUT_PARAMETER:
    RQ_UNREACHABLE();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);
  case S::LAYOUT_TYPE:
    return this->matchLayoutType(partial_dest_qtype, partial_src_qtype);

  // PLACEMENTS
  case S::PLACEMENT_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // SYNONYMS
  case S::SYNONYM_TYPE:
    [[fallthrough]];
  case S::IDENTIFIED_SYNONYM_TYPE:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // SYMBOL TABLES
  case S::C_TABLE:
    RQ_UNREACHABLE();
  case S::NAMESPACE:
    RQ_UNREACHABLE();

  // EAGER SCOPING STATEMENTS
  case S::IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SWITCH_STATEMENT:
    RQ_UNREACHABLE();
  case S::CASE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOR_STATEMENT:
    RQ_UNREACHABLE();
  case S::WHILE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SCOPE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOLD_STATEMENT:
    RQ_UNREACHABLE();

  // OVERLOADS
  case S::CLASS_OVERLOAD:
    [[fallthrough]];
  case S::ENUM_OVERLOAD:
    [[fallthrough]];
  case S::INTERFACE_OVERLOAD:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);
  case S::ADAPTER_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PROC_OVERLOAD:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PORTAL:
    RQ_UNREACHABLE();
  case S::ALIAS_OVERLOAD:
    RQ_UNREACHABLE();
  case S::CONCEPT_OVERLOAD:
    [[fallthrough]];
  case S::VARIANT_OVERLOAD:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // SPECIALIZATIONS
  case S::CLASS_SPECIALIZATION:
    [[fallthrough]];
  case S::ENUM_SPECIALIZATION:
    [[fallthrough]];
  case S::INTERFACE_SPECIALIZATION:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);
  case S::ADAPTER_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::PROC_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::ALIAS_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::CONCEPT_SPECIALIZATION:
    [[fallthrough]];
  case S::VARIANT_SPECIALIZATION:
    return this->matchConcreteType(partial_dest_qtype, partial_src_qtype);

  // TEMPLATES
  case S::CLASS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ENUM_TEMPLATE:
    RQ_UNREACHABLE();
  case S::INTERFACE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ADAPTER_TEMPLATE:
    RQ_UNREACHABLE();
  case S::PROC_TEMPLATE:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ALIAS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::CONCEPT_TEMPLATE:
    RQ_UNREACHABLE();
  case S::VARIANT_TEMPLATE:
    RQ_UNREACHABLE();

  // POLYMORPHS
  case S::CLASS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ENUM_POLYMORPH:
    RQ_UNREACHABLE();
  case S::INTERFACE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ADAPTER_POLYMORPH:
    RQ_UNREACHABLE();
  case S::PROC_POLYMORPH:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ALIAS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::CONCEPT_POLYMORPH:
    RQ_UNREACHABLE();
  case S::VARIANT_POLYMORPH:
    RQ_UNREACHABLE();

  case S::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::QualifiedType *
Generator::matchInferenceType(rq::QualifiedType &partial_dest_qtype,
                              rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  rq::Symbol &partial_src_type = partial_src_qtype.getType();
  if (partial_src_type.getSymbolKind() == S::VOID_TYPE ||
      partial_src_type.getSymbolKind() == S::NO_RETURN_TYPE) {
    RQ_UNHANDLED_ERROR("invalid inferred destination type");
    return nullptr;
  }
  rq::QualifiedType *src_ptr = this->completeQualifiedType(partial_src_qtype);
  if (src_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType &src = rq::dereferencePtr(src_ptr);
  QFF flags = partial_dest_qtype.getFlags();
  if (!rq::getHasSome(flags, QFF::TEXTUAL_MASK)) {
    flags |= src.getFlags() & QFF::TEXTUAL;
  }
  return &this->getContext().acquireQualifiedType(
      src.getType(), flags, partial_dest_qtype.getBound(),
      partial_dest_qtype.getAlignment());
}

[[nodiscard]] rq::QualifiedType *
Generator::matchConcreteType(rq::QualifiedType &partial_dest_qtype,
                             rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  using SIF = rq::SymbolInfoFlags;
  rq::Symbol &dest_type = partial_dest_qtype.getType();
  rq::Symbol &src_type = partial_src_qtype.getType();
  switch (src_type.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    if (!dest_type.getIsNumeric() || dest_type.getIsContextual()) {
      RQ_UNHANDLED_ERROR("integer literal requires a concrete numeric type");
      return nullptr;
    }
    return &partial_dest_qtype;
  case S::FLOAT_LITERAL_TYPE:
    if (!dest_type.getIsFloat()) {
      RQ_UNHANDLED_ERROR("float literal requires a floating-point type");
      return nullptr;
    }
    return &partial_dest_qtype;
  case S::STRING_LITERAL_TYPE:
    if (!rq::getHasAll(partial_dest_qtype.getFlags(),
                       rq::QualifierFuseFlags::TEXTUAL)) {
      RQ_UNHANDLED_ERROR("string literal requires a textual type");
      return nullptr;
    }
    return &partial_dest_qtype;
  case S::GLYPH_LITERAL_TYPE:
    if (!dest_type.getIsGlyph()) {
      RQ_UNHANDLED_ERROR("glyph literal requires a glyph type");
      return nullptr;
    }
    return &partial_dest_qtype;
  case S::RANDOM_SYMBOL_TYPE:
    if (!rq::getHasSome(dest_type.getSymbolInfoFlags(),
                        SIF::BUILTIN_CONCEPT | SIF::CONCEPT_IMPLEMENTATION)) {
      RQ_UNHANDLED_ERROR("symbol requires a concept destination");
      return nullptr;
    }
    return &partial_dest_qtype;
  case S::UNINIT_TYPE:
    [[fallthrough]];
  case S::INDETERMINATE_TYPE:
    return &partial_dest_qtype;

  // SEQUENCE TYPES
  case S::WHILST_TYPE:
    [[fallthrough]];
  case S::DO_TYPE:
    break;

  // FIGURATIVE
  case S::UNKNOWN_TYPE:
    break;
  case S::INFERENCE_TYPE:
    return &partial_dest_qtype;
  case S::VOID_TYPE:
    [[fallthrough]];
  case S::NO_RETURN_TYPE:
    RQ_UNHANDLED_ERROR("invalid source type");
    return nullptr;

  // REFLECTION TYPES
  case S::EXPRESSION_TYPE:
    [[fallthrough]];
  case S::EXPRESSION_RANGE_TYPE:
    [[fallthrough]];
  case S::SYMBOL_RANGE_TYPE:
    break;

  // FITTING PRIMITIVE TYPES
  case S::FITTING_FSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_FUINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LSINT_TYPE:
    [[fallthrough]];
  case S::FITTING_LUINT_TYPE:
    break;

  // PLATFORM PRIMITIVE TYPES
  case S::BOOLEAN_TYPE:
    [[fallthrough]];
  case S::HALF_TYPE:
    [[fallthrough]];
  case S::SINGLE_TYPE:
    [[fallthrough]];
  case S::DOUBLE_TYPE:
    [[fallthrough]];
  case S::QUADRUPLE_TYPE:
    [[fallthrough]];
  case S::SINT_TYPE:
    [[fallthrough]];
  case S::UINT_TYPE:
    [[fallthrough]];
  case S::SSIZE_TYPE:
    [[fallthrough]];
  case S::USIZE_TYPE:
    [[fallthrough]];
  case S::SINDEX_TYPE:
    [[fallthrough]];
  case S::UINDEX_TYPE:
    [[fallthrough]];
  case S::CHAR_TYPE:
    break;

  // STANDARD PRIMITIVE TYPE
  case S::BINARY16_TYPE:
    [[fallthrough]];
  case S::BINARY32_TYPE:
    [[fallthrough]];
  case S::BINARY64_TYPE:
    [[fallthrough]];
  case S::BINARY128_TYPE:
    [[fallthrough]];
  case S::BFLOAT16_TYPE:
    [[fallthrough]];
  case S::ASCII_TYPE:
    [[fallthrough]];
  case S::UTF8_TYPE:
    [[fallthrough]];
  case S::UTF32_TYPE:
    break;

  // SCALED PRIMITIVE TYPES
  case S::SCALED_SINT_TYPE:
    [[fallthrough]];
  case S::SCALED_UINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FUINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LUINT_TYPE:
    break;

  // MODIFIERS
  case S::NO_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANCHOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::INITS_MODIFIER:
    RQ_UNREACHABLE();
  case S::RESIDENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::FLANK_MODIFIER:
    RQ_UNREACHABLE();
  case S::TRANSPARENT_MODIFIER:
    RQ_UNREACHABLE();
  case S::OPAQUE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRIVATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PUBLIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::INTERNAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPORT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PARTIALLY_MUTABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTANT_MODIFIER:
    RQ_UNREACHABLE();
  case S::EAGER_MODIFIER:
    RQ_UNREACHABLE();
  case S::LAZY_MODIFIER:
    RQ_UNREACHABLE();
  case S::POST_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ALIAS_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENUMERATOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONCEPT_MODIFIER:
    RQ_UNREACHABLE();
  case S::RUNTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::COMTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANYTIME_MODIFIER:
    RQ_UNREACHABLE();
  case S::PRESET_MODIFIER:
    RQ_UNREACHABLE();
  case S::SINGLETON_MODIFIER:
    RQ_UNREACHABLE();
  case S::CAPTURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::LINKED_MODIFIER:
    RQ_UNREACHABLE();
  case S::INLINE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::IMPURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::STANDARD_MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::PACK_MODIFIER:
    RQ_UNREACHABLE();
  case S::EQUIVOCAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::LIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::UNLIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::SUPPORTED_MODIFIER:
    RQ_UNREACHABLE();
  case S::DEPRECIATED_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPERIMENTAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::MOVABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::COPYABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INVARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::VARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::POLYADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::BEST_LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::TEMPLATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::OVERLOAD_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTRAINT_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::AUTO_MODIFIER:
    RQ_UNREACHABLE();
  case S::DIRECT_MODIFIER:
    RQ_UNREACHABLE();
  case S::VIRTUAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::REQUIRE_MODIFIER:
    RQ_UNREACHABLE();
  case S::ENSURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ELEMENT_COUNT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_AT_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_DESTROY_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PEEK_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_CONSUME_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_PROBE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INHERENT_ITERATE_MODIFIER:
    RQ_UNREACHABLE();

  // QUALIFIERS
  case S::NO_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::PARTIAL_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::BOUND_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::ALIGN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::UNINIT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();
  case S::TEXTUAL_QUALIFIER:
    RQ_UNREACHABLE();

  // ATTACHED ATTRIBUTES
  case S::ATTACHED_MODIFIER:
    RQ_UNREACHABLE();
  case S::ATTACHED_QUALIFIER:
    RQ_UNREACHABLE();

  // BUILTIN CONCEPTS
  case S::ANY_CONCEPT:
    [[fallthrough]];
  case S::TYPE_CONCEPT:
    [[fallthrough]];
  case S::COMTIME_CONCEPT:
    [[fallthrough]];
  case S::RUNTIME_CONCEPT:
    [[fallthrough]];
  case S::ANYTIME_CONCEPT:
    [[fallthrough]];
  case S::ITERATOR_CONCEPT:
    [[fallthrough]];
  case S::ROUTE_CONCEPT:
    [[fallthrough]];
  case S::FIGURATIVE_CONCEPT:
    [[fallthrough]];
  case S::REFLECTION_CONCEPT:
    [[fallthrough]];
  case S::PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::FITTING_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::STANDARD_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SCALED_PRIMITIVE_CONCEPT:
    [[fallthrough]];
  case S::SIGNED_CONCEPT:
    [[fallthrough]];
  case S::UNSIGNED_CONCEPT:
    [[fallthrough]];
  case S::INT_CONCEPT:
    [[fallthrough]];
  case S::EXACT_INT_CONCEPT:
    [[fallthrough]];
  case S::FAST_INT_CONCEPT:
    [[fallthrough]];
  case S::LEAST_INT_CONCEPT:
    [[fallthrough]];
  case S::FLOAT_CONCEPT:
    [[fallthrough]];
  case S::BINARY_CONCEPT:
    [[fallthrough]];
  case S::BFLOAT_CONCEPT:
    [[fallthrough]];
  case S::GLYPH_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_CONCEPT:
    [[fallthrough]];
  case S::SUBSYMBOL_CONCEPT:
    [[fallthrough]];
  case S::ARRAY_CONCEPT:
    [[fallthrough]];
  case S::STACK_ARRAY_CONCEPT:
    [[fallthrough]];
  case S::REF_CONCEPT:
    [[fallthrough]];
  case S::PTR_CONCEPT:
    [[fallthrough]];
  case S::SLICE_CONCEPT:
    [[fallthrough]];
  case S::SPLIT_CONCEPT:
    [[fallthrough]];
  case S::COMPOSITION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTION_CONCEPT:
    [[fallthrough]];
  case S::MODULE_CONCEPT:
    [[fallthrough]];
  case S::IMPORT_CONCEPT:
    [[fallthrough]];
  case S::PORTAL_CONCEPT:
    [[fallthrough]];
  case S::REALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONFORMITY_CONCEPT:
    [[fallthrough]];
  case S::TRIP_CONCEPT:
    [[fallthrough]];
  case S::JUXT_CONCEPT:
    [[fallthrough]];
  case S::SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::INTERVAL_CONCEPT:
    [[fallthrough]];
  case S::INFINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::FINITE_SEQUENCE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_DECLARATION_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_CONCEPT:
    [[fallthrough]];
  case S::ENUMERATOR_CONCEPT:
    [[fallthrough]];
  case S::VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::POST_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_PARAMETER_CONCEPT:
    [[fallthrough]];
  case S::PARAMETER_LIST_CONCEPT:
    [[fallthrough]];
  case S::SIGNATURE_CONCEPT:
    [[fallthrough]];
  case S::LAYOUT_CONCEPT:
    [[fallthrough]];
  case S::PLACEMENT_CONCEPT:
    [[fallthrough]];
  case S::SYNONYM_CONCEPT:
    [[fallthrough]];
  case S::SYMBOL_TABLE_CONCEPT:
    [[fallthrough]];
  case S::NAMESPACE_CONCEPT:
    [[fallthrough]];
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_IF_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::ELSE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SWITCH_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::CASE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::FOR_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::WHILE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::SCOPE_STATEMENT_CONCEPT:
    [[fallthrough]];
  case S::IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CLASS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CLASS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ENUM_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ENUM_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::INTERFACE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ADAPTER_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::PROC_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::PROC_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::PROC_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::ALIAS_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::CONCEPT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_OVERLOAD_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    [[fallthrough]];
  case S::VARIANT_TEMPLATE_CONCEPT:
    [[fallthrough]];
  case S::ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ANCHOR_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONTAINER_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VISIBILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ACCESS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUTABILITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DIALECT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::TENURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CLOSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LINKAGE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MANGLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::PACK_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::MOVABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::COPYABLE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VARIADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::POLYADIC_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::OFFSET_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::DEDUCTION_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::REQUIRE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ENSURE_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::INHERENT_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::BOUND_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ALIGN_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::UNINIT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_MODIFIER_CONCEPT:
    [[fallthrough]];
  case S::ATTACHED_QUALIFIER_CONCEPT:
    break;

  // VARIADIC ARGUMENTS
  case S::VARIADIC_ARGUMENTS_TYPE:
    break;

  // QUALIFIED TYPE
  case S::QUALIFIED_TYPE:
    RQ_UNREACHABLE();

  // WRAP
  case S::WRAP:
    break;

  // SUBSYMBOLS
  case S::ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::STACK_ARRAY_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::REF_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::PTR_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SLICE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPLIT_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::GENERIC_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::COMPOSITION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INTERVAL_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    RQ_UNREACHABLE();

  // MODULES
  case S::MODULE:
    RQ_UNREACHABLE();

  // IMPORTS
  case S::IMPORT:
    RQ_UNREACHABLE();

  // REALIZATION
  case S::REALIZATION:
    RQ_UNREACHABLE();

  // CONFORMITY
  case S::CONFORMITY:
    RQ_UNREACHABLE();

  // JUXT LIST
  case S::JUXT_TYPE:
    break;

  // TRIP
  case S::TRIP:
    RQ_UNREACHABLE();

  // EAGER DECLARATIONS
  case S::ANCHOR:
    RQ_UNREACHABLE();
  case S::ENUMERATOR:
    RQ_UNREACHABLE();
  case S::POST_EAGER_VARIABLE:
    RQ_UNREACHABLE();
  case S::PRE_EAGER_VARIABLE:
    RQ_UNREACHABLE();

  // PARAMETERS
  case S::SIGNATURE_PARAMETER:
    RQ_UNREACHABLE();
  case S::LAYOUT_PARAMETER:
    RQ_UNREACHABLE();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    [[fallthrough]];
  case S::LAYOUT_TYPE:
    break;

  // PLACEMENTS
  case S::PLACEMENT_TYPE:
    break;

  // SYNONYMS
  case S::SYNONYM_TYPE:
    [[fallthrough]];
  case S::IDENTIFIED_SYNONYM_TYPE:
    break;

  // SYMBOL TABLES
  case S::C_TABLE:
    RQ_UNREACHABLE();
  case S::NAMESPACE:
    RQ_UNREACHABLE();

  // EAGER SCOPING STATEMENTS
  case S::IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_IF_STATEMENT:
    RQ_UNREACHABLE();
  case S::ELSE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SWITCH_STATEMENT:
    RQ_UNREACHABLE();
  case S::CASE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOR_STATEMENT:
    RQ_UNREACHABLE();
  case S::WHILE_STATEMENT:
    RQ_UNREACHABLE();
  case S::SCOPE_STATEMENT:
    RQ_UNREACHABLE();
  case S::FOLD_STATEMENT:
    RQ_UNREACHABLE();

  // OVERLOADS
  case S::CLASS_OVERLOAD:
    [[fallthrough]];
  case S::ENUM_OVERLOAD:
    [[fallthrough]];
  case S::INTERFACE_OVERLOAD:
    break;
  case S::ADAPTER_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PROC_OVERLOAD:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_OVERLOAD:
    RQ_UNREACHABLE();
  case S::PORTAL:
    RQ_UNREACHABLE();
  case S::ALIAS_OVERLOAD:
    RQ_UNREACHABLE();
  case S::CONCEPT_OVERLOAD:
    [[fallthrough]];
  case S::VARIANT_OVERLOAD:
    break;

  // SPECIALIZATIONS
  case S::CLASS_SPECIALIZATION:
    [[fallthrough]];
  case S::ENUM_SPECIALIZATION:
    [[fallthrough]];
  case S::INTERFACE_SPECIALIZATION:
    break;
  case S::ADAPTER_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::PROC_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::ALIAS_SPECIALIZATION:
    RQ_UNREACHABLE();
  case S::CONCEPT_SPECIALIZATION:
    [[fallthrough]];
  case S::VARIANT_SPECIALIZATION:
    break;

  // TEMPLATES
  case S::CLASS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ENUM_TEMPLATE:
    RQ_UNREACHABLE();
  case S::INTERFACE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ADAPTER_TEMPLATE:
    RQ_UNREACHABLE();
  case S::PROC_TEMPLATE:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_TEMPLATE:
    RQ_UNREACHABLE();
  case S::ALIAS_TEMPLATE:
    RQ_UNREACHABLE();
  case S::CONCEPT_TEMPLATE:
    RQ_UNREACHABLE();
  case S::VARIANT_TEMPLATE:
    RQ_UNREACHABLE();

  // POLYMORPHS
  case S::CLASS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ENUM_POLYMORPH:
    RQ_UNREACHABLE();
  case S::INTERFACE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ADAPTER_POLYMORPH:
    RQ_UNREACHABLE();
  case S::PROC_POLYMORPH:
    RQ_UNREACHABLE();
  case S::LAZY_VARIABLE_POLYMORPH:
    RQ_UNREACHABLE();
  case S::ALIAS_POLYMORPH:
    RQ_UNREACHABLE();
  case S::CONCEPT_POLYMORPH:
    RQ_UNREACHABLE();
  case S::VARIANT_POLYMORPH:
    RQ_UNREACHABLE();

  case S::LAST:
    RQ_UNREACHABLE();
  }
  if (dest_type != src_type) {
    RQ_UNHANDLED_ERROR("incompatible concrete types");
    return nullptr;
  }
  return &partial_dest_qtype;
}

[[nodiscard]] rq::QualifiedType *
Generator::matchWrap(rq::QualifiedType &partial_dest_qtype,
                     rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  rq::Wrap &dest_wrap = llvm::cast<rq::Wrap>(partial_dest_qtype.getType());
  rq::Symbol &dest_wrapper = dest_wrap.getWrapper();
  if (dest_wrapper.getSymbolKind() == S::GENERIC_SUBSYMBOL) {
    return this->matchGeneric(partial_dest_qtype, partial_src_qtype);
  }
  rq::Symbol &src_type = partial_src_qtype.getType();
  if (src_type.getSymbolKind() == S::INFERENCE_TYPE ||
      src_type.getSymbolKind() == S::UNINIT_TYPE ||
      src_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return this->completeWrap(partial_dest_qtype);
  }
  rq::QualifiedType &dest_wrapped = dest_wrap.getWrapped();
  if (src_type.getSymbolKind() == S::STRING_LITERAL_TYPE) {
    if (dest_wrapper.getSymbolKind() != S::SLICE_SUBSYMBOL ||
        !rq::getHasAll(partial_dest_qtype.getFlags(), QFF::TEXTUAL)) {
      RQ_UNHANDLED_ERROR("string literal requires a textual slice");
      return nullptr;
    }
    if (dest_wrapped.getType().getIsGlyph()) {
      return &partial_dest_qtype;
    }
    if (dest_wrapped.getType().getSymbolKind() != S::INFERENCE_TYPE) {
      RQ_UNHANDLED_ERROR("expected a glyph type");
      return nullptr;
    }
    rq::QualifiedType *src_ptr = this->completeQualifiedType(partial_src_qtype);
    if (src_ptr == nullptr) {
      return nullptr;
    }
    return this->matchWrap(partial_dest_qtype, rq::dereferencePtr(src_ptr));
  }
  rq::Wrap *src_wrap_ptr = llvm::dyn_cast<rq::Wrap>(&src_type);
  if (src_wrap_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a wrapped source type");
    return nullptr;
  }
  rq::Wrap &src_wrap = rq::dereferencePtr(src_wrap_ptr);
  rq::Symbol &src_wrapper = src_wrap.getWrapper();
  rq::Symbol *wrapper_ptr = nullptr;
  if (dest_wrapper == src_wrapper) {
    wrapper_ptr = this->completeSubsymbol(dest_wrapper);
  } else {
    wrapper_ptr = this->matchSubsymbol(dest_wrapper, src_wrapper);
  }
  if (wrapper_ptr == nullptr) {
    return nullptr;
  }
  rq::QualifiedType *wrapped_ptr =
      this->matchQualifiedType(dest_wrapped, src_wrap.getWrapped());
  if (wrapped_ptr == nullptr) {
    return nullptr;
  }
  rq::Symbol &wrapper = rq::dereferencePtr(wrapper_ptr);
  rq::QualifiedType &wrapped = rq::dereferencePtr(wrapped_ptr);
  rq::Wrap &wrap = this->getContext().acquireWrap(wrapper, wrapped);
  return &this->getContext().acquireQualifiedType(
      wrap, partial_dest_qtype.getFlags(), partial_dest_qtype.getBound(),
      partial_dest_qtype.getAlignment());
}

[[nodiscard]] rq::Symbol *
Generator::matchSubsymbol(rq::Symbol &partial_dest_subsymbol,
                          rq::Symbol &partial_src_subsymbol) {
  using S = rq::SymbolKind;
  S src_kind = partial_src_subsymbol.getSymbolKind();
  if (partial_dest_subsymbol == partial_src_subsymbol ||
      src_kind == S::INFERENCE_TYPE || src_kind == S::INDETERMINATE_TYPE) {
    return this->completeSubsymbol(partial_dest_subsymbol);
  }
  switch (partial_dest_subsymbol.getSymbolKind()) {
  case S::INDETERMINATE_TYPE:
    RQ_UNHANDLED_ERROR("indeterminate destination subsymbol");
    return nullptr;
  case S::INFERENCE_TYPE:
    return this->completeSubsymbol(partial_src_subsymbol);
  case S::ARRAY_SUBSYMBOL:
    if (src_kind == S::SPECIALIZED_ARRAY_SUBSYMBOL) {
      return &partial_src_subsymbol;
    }
    break;
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    if (src_kind == S::ARRAY_SUBSYMBOL) {
      return &partial_dest_subsymbol;
    }
    break;
  case S::ADAPTION_SUBSYMBOL:
    if (src_kind == S::SPECIALIZED_ADAPTION_SUBSYMBOL) {
      return &partial_src_subsymbol;
    }
    break;
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    if (src_kind == S::ADAPTION_SUBSYMBOL) {
      return &partial_dest_subsymbol;
    }
    break;
  default:
    break;
  }
  RQ_UNHANDLED_ERROR("incompatible subsymbols");
  return nullptr;
}

[[nodiscard]] rq::QualifiedType *
Generator::matchJuxtType(rq::QualifiedType &partial_dest_qtype,
                         rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  rq::Symbol &src_type = partial_src_qtype.getType();
  if (src_type.getSymbolKind() == S::INFERENCE_TYPE ||
      src_type.getSymbolKind() == S::UNINIT_TYPE ||
      src_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return this->completeJuxtType(partial_dest_qtype);
  }
  rq::JuxtType *src_juxt_ptr = llvm::dyn_cast<rq::JuxtType>(&src_type);
  if (src_juxt_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("expected a juxt source type");
    return nullptr;
  }
  rq::JuxtType &src_juxt = rq::dereferencePtr(src_juxt_ptr);
  rq::JuxtType &dest_juxt =
      llvm::cast<rq::JuxtType>(partial_dest_qtype.getType());
  rq::NodeListIterator<rq::QualifiedType> dest_it =
      dest_juxt.getItemSubrange().begin();
  rq::NodeListIterator<rq::QualifiedType> src_it =
      src_juxt.getItemSubrange().begin();
  llvm::SmallVector<rq::QualifiedType *, 4> complete_items{};
  while (!dest_it.getIsDone() && !src_it.getIsDone()) {
    rq::QualifiedType *item_ptr = this->matchQualifiedType(*dest_it, *src_it);
    if (item_ptr == nullptr) {
      return nullptr;
    }
    complete_items.push_back(item_ptr);
    ++dest_it;
    ++src_it;
  }
  if (!dest_it.getIsDone() || !src_it.getIsDone()) {
    RQ_UNHANDLED_ERROR("juxt item count mismatch");
    return nullptr;
  }
  rq::NodeList<rq::QualifiedType> qtype_list;
  for (rq::QualifiedType *item_ptr : llvm::reverse(complete_items)) {
    qtype_list.insertFront(this->getContext(), rq::dereferencePtr(item_ptr));
  }
  rq::JuxtType &juxt =
      this->getContext().acquireJuxtType(std::move(qtype_list));
  return &this->getContext().acquireQualifiedType(
      juxt, partial_dest_qtype.getFlags(), partial_dest_qtype.getBound(),
      partial_dest_qtype.getAlignment());
}

[[nodiscard]] rq::QualifiedType *
Generator::matchLayoutType(rq::QualifiedType &partial_dest_qtype,
                           rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  rq::Symbol &src_type = partial_src_qtype.getType();
  if (src_type.getSymbolKind() == S::INFERENCE_TYPE ||
      src_type.getSymbolKind() == S::UNINIT_TYPE ||
      src_type.getSymbolKind() == S::INDETERMINATE_TYPE) {
    return this->completeLayoutType(partial_dest_qtype);
  }
  if (!src_type.getIsLayoutType()) {
    RQ_UNHANDLED_ERROR("expected a layout source type");
    return nullptr;
  }
  rq::LayoutType &src = llvm::cast<rq::LayoutType>(src_type);
  rq::LayoutType &dest =
      llvm::cast<rq::LayoutType>(partial_dest_qtype.getType());
  rq::NextIterator<rq::Parameter> dest_it = dest.getParameterSubrange().begin();
  rq::NextIterator<rq::Parameter> src_it = src.getParameterSubrange().begin();
  llvm::SmallVector<rq::ParameterDetail, 4> items;
  while (!dest_it.getIsDone() && !src_it.getIsDone()) {
    if (src_it->getName() != dest_it->getName() &&
        (!src_it->getName().getIsEmpty() ||
         !rq::getHasAll(dest_it->getParameterFlags(),
                        rq::ParameterInfoFlags::POSITIONAL))) {
      RQ_UNHANDLED_ERROR("layout parameter name mismatch");
      return nullptr;
    }
    rq::QualifiedType *type_ptr =
        this->matchQualifiedType(dest_it->getType(), src_it->getType());
    if (type_ptr == nullptr) {
      return nullptr;
    }
    items.emplace_back(dest_it->getName(), rq::dereferencePtr(type_ptr),
                       dest_it->getModifierFuseFlags(),
                       dest_it->getParameterFlags(), dest_it->getDefaultPtr(),
                       dest_it->getLocation());
    ++dest_it;
    ++src_it;
  }
  if (!dest_it.getIsDone() || !src_it.getIsDone()) {
    RQ_UNHANDLED_ERROR("layout parameter count mismatch");
    return nullptr;
  }
  rq::LayoutType &layout = this->getContext().acquireLayoutType(items);
  return &this->getContext().acquireQualifiedType(
      layout, partial_dest_qtype.getFlags(), partial_dest_qtype.getBound(),
      partial_dest_qtype.getAlignment());
}

[[nodiscard]] rq::QualifiedType *
Generator::matchGeneric(rq::QualifiedType &partial_dest_qtype,
                        rq::QualifiedType &partial_src_qtype) {
  using S = rq::SymbolKind;
  rq::Wrap &dest_wrap = llvm::cast<rq::Wrap>(partial_dest_qtype.getType());
  rq::Symbol &constraint = dest_wrap.getWrapped().getType();
  if (!constraint.getIsConcept()) {
    RQ_UNHANDLED_ERROR("generic destination requires a concept");
    return nullptr;
  }
  rq::Symbol &partial_src_type = partial_src_qtype.getType();
  switch (partial_src_type.getSymbolKind()) {
  case S::INFERENCE_TYPE:
    [[fallthrough]];
  case S::UNINIT_TYPE:
    [[fallthrough]];
  case S::INDETERMINATE_TYPE:
    return &partial_dest_qtype;
  case S::VOID_TYPE:
    [[fallthrough]];
  case S::NO_RETURN_TYPE:
    RQ_UNHANDLED_ERROR("invalid generic source type");
    return nullptr;
  default:
    break;
  }
  if (partial_src_type == dest_wrap) {
    return &partial_dest_qtype;
  }
  rq::QualifiedType *src_ptr = &partial_src_qtype;
  if (partial_src_type.getIsPartialType() || partial_src_type.getIsWrap() ||
      partial_src_type.getIsJuxtType() || partial_src_type.getIsLayoutType()) {
    src_ptr = this->completeQualifiedType(partial_src_qtype);
    if (src_ptr == nullptr) {
      return nullptr;
    }
  }
  rq::Symbol &src_type = rq::dereferencePtr(src_ptr).getType();
  if (!this->satisfiesConcept(src_type, constraint)) {
    RQ_UNHANDLED_ERROR("source type does not satisfy generic constraint");
    return nullptr;
  }
  return &partial_dest_qtype;
}

[[nodiscard]] bool Generator::satisfiesConcept(rq::Symbol &symbol,
                                               rq::Symbol &constraint) {
  using S = rq::SymbolKind;
  switch (constraint.getSymbolKind()) {
  case S::ANY_CONCEPT:
    return symbol.getIsAny();
  case S::TYPE_CONCEPT:
    return symbol.getIsType();
  case S::COMTIME_CONCEPT:
    return symbol.getIsCompileTimeType();
  case S::RUNTIME_CONCEPT:
    return symbol.getIsRuntimeType();
  case S::ANYTIME_CONCEPT:
    return symbol.getIsAnytimeType();
  case S::ITERATOR_CONCEPT:
    return symbol.getIsIterator();
  case S::ROUTE_CONCEPT:
    return symbol.getIsRoute();
  case S::FIGURATIVE_CONCEPT:
    return symbol.getIsFigurative();
  case S::REFLECTION_CONCEPT:
    return symbol.getIsReflectionType();
  case S::PRIMITIVE_CONCEPT:
    return symbol.getIsPrimitiveType();
  case S::FITTING_PRIMITIVE_CONCEPT:
    return symbol.getIsFittingPrimitiveType();
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    return symbol.getIsPlatformPrimitiveType();
  case S::STANDARD_PRIMITIVE_CONCEPT:
    return symbol.getIsStandardPrimitiveType();
  case S::SCALED_PRIMITIVE_CONCEPT:
    return symbol.getIsScaledPrimitiveType();
  case S::SIGNED_CONCEPT:
    return symbol.getIsSigned();
  case S::UNSIGNED_CONCEPT:
    return symbol.getIsUnsigned();
  case S::INT_CONCEPT:
    return symbol.getIsInteger();
  case S::EXACT_INT_CONCEPT:
    return symbol.getIsExactInt();
  case S::FAST_INT_CONCEPT:
    return symbol.getIsFastInt();
  case S::LEAST_INT_CONCEPT:
    return symbol.getIsLeastInt();
  case S::FLOAT_CONCEPT:
    return symbol.getIsFloat();
  case S::BINARY_CONCEPT:
    return symbol.getIsBinary();
  case S::BFLOAT_CONCEPT:
    return symbol.getIsBFloat();
  case S::GLYPH_CONCEPT:
    return symbol.getIsGlyph();
  case S::CONCEPT_CONCEPT:
    return symbol.getIsConcept();
  case S::SUBSYMBOL_CONCEPT:
    return symbol.getIsSubsymbol();
  case S::ARRAY_CONCEPT:
    return symbol.getIsArray();
  case S::STACK_ARRAY_CONCEPT:
    return symbol.getIsStackArray();
  case S::REF_CONCEPT:
    return symbol.getIsRef();
  case S::PTR_CONCEPT:
    return symbol.getIsPtr();
  case S::SLICE_CONCEPT:
    return symbol.getIsSlice();
  case S::SPLIT_CONCEPT:
    return symbol.getIsSplit();
  case S::COMPOSITION_CONCEPT:
    return symbol.getIsComposition();
  case S::ADAPTION_CONCEPT:
    return symbol.getIsAdaption();
  case S::MODULE_CONCEPT:
    return symbol.getIsModule();
  case S::IMPORT_CONCEPT:
    return symbol.getIsImport();
  case S::PORTAL_CONCEPT:
    return symbol.getIsPortal();
  case S::REALIZATION_CONCEPT:
    return symbol.getIsRealization();
  case S::CONFORMITY_CONCEPT:
    return symbol.getIsConformity();
  case S::TRIP_CONCEPT:
    return symbol.getIsTrip();
  case S::JUXT_CONCEPT:
    return symbol.getIsJuxtType();
  case S::SEQUENCE_CONCEPT:
    return symbol.getIsSequence();
  case S::INTERVAL_CONCEPT:
    return symbol.getIsInterval();
  case S::INFINITE_SEQUENCE_CONCEPT:
    return symbol.getIsInfiniteSequence();
  case S::FINITE_SEQUENCE_CONCEPT:
    return symbol.getIsFiniteSequence();
  case S::EAGER_DECLARATION_CONCEPT:
    return symbol.getIsEagerDeclaration();
  case S::ANCHOR_CONCEPT:
    return symbol.getIsAnchor();
  case S::ENUMERATOR_CONCEPT:
    return symbol.getIsEnumerator();
  case S::VARIABLE_CONCEPT:
    return symbol.getIsVariable();
  case S::EAGER_VARIABLE_CONCEPT:
    return symbol.getIsEagerVariable();
  case S::POST_EAGER_VARIABLE_CONCEPT:
    return symbol.getIsPostEagerVariable();
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    return symbol.getIsPreEagerVariable();
  case S::PARAMETER_CONCEPT:
    return symbol.getIsParameter();
  case S::SIGNATURE_PARAMETER_CONCEPT:
    return symbol.getIsSignatureParameter();
  case S::LAYOUT_PARAMETER_CONCEPT:
    return symbol.getIsLayoutParameter();
  case S::PARAMETER_LIST_CONCEPT:
    return symbol.getIsParameterList();
  case S::SIGNATURE_CONCEPT:
    return symbol.getIsSignatureType();
  case S::LAYOUT_CONCEPT:
    return symbol.getIsLayoutType();
  case S::PLACEMENT_CONCEPT:
    return symbol.getIsPlacementType();
  case S::SYNONYM_CONCEPT:
    return symbol.getIsSynonymType();
  case S::SYMBOL_TABLE_CONCEPT:
    return symbol.getIsSymbolTable();
  case S::NAMESPACE_CONCEPT:
    return symbol.getIsNamespace();
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    return symbol.getIsEagerScopingStatement();
  case S::IF_STATEMENT_CONCEPT:
    return symbol.getIsIfStatement();
  case S::ELSE_IF_STATEMENT_CONCEPT:
    return symbol.getIsElseIfStatement();
  case S::ELSE_STATEMENT_CONCEPT:
    return symbol.getIsElseStatement();
  case S::SWITCH_STATEMENT_CONCEPT:
    return symbol.getIsSwitchStatement();
  case S::CASE_STATEMENT_CONCEPT:
    return symbol.getIsCaseStatement();
  case S::FOR_STATEMENT_CONCEPT:
    return symbol.getIsForStatement();
  case S::WHILE_STATEMENT_CONCEPT:
    return symbol.getIsWhileStatement();
  case S::SCOPE_STATEMENT_CONCEPT:
    return symbol.getIsScopeStatement();
  case S::IMPLEMENTATION_CONCEPT:
    return symbol.getIsImplementation();
  case S::OVERLOAD_CONCEPT:
    return symbol.getIsOverload();
  case S::SPECIALIZATION_CONCEPT:
    return symbol.getIsSpecialization();
  case S::TEMPLATE_CONCEPT:
    return symbol.getIsTemplate();
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    return symbol.getIsClassImplementation();
  case S::CLASS_OVERLOAD_CONCEPT:
    return symbol.getIsClassOverload();
  case S::CLASS_SPECIALIZATION_CONCEPT:
    return symbol.getIsClassSpecialization();
  case S::CLASS_TEMPLATE_CONCEPT:
    return symbol.getIsClassTemplate();
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    return symbol.getIsEnumImplementation();
  case S::ENUM_OVERLOAD_CONCEPT:
    return symbol.getIsEnumOverload();
  case S::ENUM_SPECIALIZATION_CONCEPT:
    return symbol.getIsEnumSpecialization();
  case S::ENUM_TEMPLATE_CONCEPT:
    return symbol.getIsEnumTemplate();
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    return symbol.getIsInterfaceImplementation();
  case S::INTERFACE_OVERLOAD_CONCEPT:
    return symbol.getIsInterfaceOverload();
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    return symbol.getIsInterfaceSpecialization();
  case S::INTERFACE_TEMPLATE_CONCEPT:
    return symbol.getIsInterfaceTemplate();
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    return symbol.getIsAdapterImplementation();
  case S::ADAPTER_OVERLOAD_CONCEPT:
    return symbol.getIsAdapterOverload();
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    return symbol.getIsAdapterSpecialization();
  case S::ADAPTER_TEMPLATE_CONCEPT:
    return symbol.getIsAdapterTemplate();
  case S::PROC_IMPLEMENTATION_CONCEPT:
    return symbol.getIsProcImplementation();
  case S::PROC_OVERLOAD_CONCEPT:
    return symbol.getIsProcOverload();
  case S::PROC_SPECIALIZATION_CONCEPT:
    return symbol.getIsProcSpecialization();
  case S::PROC_TEMPLATE_CONCEPT:
    return symbol.getIsProcTemplate();
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return symbol.getIsLazyVariableImplementation();
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    return symbol.getIsLazyVariableOverload();
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return symbol.getIsLazyVariableSpecialization();
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return symbol.getIsLazyVariableTemplate();
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    return symbol.getIsAliasImplementation();
  case S::ALIAS_OVERLOAD_CONCEPT:
    return symbol.getIsAliasOverload();
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    return symbol.getIsAliasSpecialization();
  case S::ALIAS_TEMPLATE_CONCEPT:
    return symbol.getIsAliasTemplate();
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    return symbol.getIsConceptImplementation();
  case S::CONCEPT_OVERLOAD_CONCEPT:
    return symbol.getIsConceptOverload();
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    return symbol.getIsConceptSpecialization();
  case S::CONCEPT_TEMPLATE_CONCEPT:
    return symbol.getIsConceptTemplate();
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    return symbol.getIsVariantImplementation();
  case S::VARIANT_OVERLOAD_CONCEPT:
    return symbol.getIsVariantOverload();
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    return symbol.getIsVariantSpecialization();
  case S::VARIANT_TEMPLATE_CONCEPT:
    return symbol.getIsVariantTemplate();
  case S::ATTRIBUTE_CONCEPT:
    return symbol.getIsAttribute();
  case S::MODIFIER_CONCEPT:
    return symbol.getIsModifier();
  case S::ANCHOR_MODIFIER_CONCEPT:
    return symbol.getIsAnchorModifier();
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    return symbol.getIsForkedInitializationModifier();
  case S::CONTAINER_MODIFIER_CONCEPT:
    return symbol.getIsContainerModifier();
  case S::VISIBILITY_MODIFIER_CONCEPT:
    return symbol.getIsVisibilityModifier();
  case S::ACCESS_MODIFIER_CONCEPT:
    return symbol.getIsAccessModifier();
  case S::MUTABILITY_MODIFIER_CONCEPT:
    return symbol.getIsMutabilityModifier();
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    return symbol.getIsEvaluationTimeModifier();
  case S::DIALECT_MODIFIER_CONCEPT:
    return symbol.getIsDialectModifier();
  case S::TENURE_MODIFIER_CONCEPT:
    return symbol.getIsTenureModifier();
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return symbol.getIsInitializationTimeModifier();
  case S::CLOSURE_MODIFIER_CONCEPT:
    return symbol.getIsClosureModifier();
  case S::LINKAGE_MODIFIER_CONCEPT:
    return symbol.getIsLinkageModifier();
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return symbol.getIsSideEffectsModifier();
  case S::MANGLE_MODIFIER_CONCEPT:
    return symbol.getIsMangleModifier();
  case S::PACK_MODIFIER_CONCEPT:
    return symbol.getIsPackModifier();
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    return symbol.getIsBranchTrendModifier();
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return symbol.getIsSupportNoticeModifier();
  case S::MOVABLE_MODIFIER_CONCEPT:
    return symbol.getIsMovableModifier();
  case S::COPYABLE_MODIFIER_CONCEPT:
    return symbol.getIsCopyableModifier();
  case S::VARIADIC_MODIFIER_CONCEPT:
    return symbol.getIsVariadicModifier();
  case S::POLYADIC_MODIFIER_CONCEPT:
    return symbol.getIsPolyadicModifier();
  case S::OFFSET_MODIFIER_CONCEPT:
    return symbol.getIsOffsetModifier();
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return symbol.getIsLazyDeclarationModifier();
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    return symbol.getIsConstraintModifier();
  case S::DEDUCTION_MODIFIER_CONCEPT:
    return symbol.getIsDeductionModifier();
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    return symbol.getIsVirtualityModifier();
  case S::REQUIRE_MODIFIER_CONCEPT:
    return symbol.getIsRequireModifier();
  case S::ENSURE_MODIFIER_CONCEPT:
    return symbol.getIsEnsureModifier();
  case S::INHERENT_MODIFIER_CONCEPT:
    return symbol.getIsInherentModifier();
  case S::QUALIFIER_CONCEPT:
    return symbol.getIsQualifier();
  case S::MUT_QUALIFIER_CONCEPT:
    return symbol.getIsMutQualifier();
  case S::BOUND_QUALIFIER_CONCEPT:
    return symbol.getIsBoundQualifier();
  case S::ALIGN_QUALIFIER_CONCEPT:
    return symbol.getIsAlignQualifier();
  case S::UNINIT_QUALIFIER_CONCEPT:
    return symbol.getIsUninitQualifier();
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    return symbol.getIsTextualQualifier();
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    return symbol.getIsAttachedAttribute();
  case S::ATTACHED_MODIFIER_CONCEPT:
    return symbol.getIsAttachedModifier();
  case S::ATTACHED_QUALIFIER_CONCEPT:
    return symbol.getIsAttachedQualifier();
  case S::CONCEPT_OVERLOAD:
    [[fallthrough]];
  case S::CONCEPT_SPECIALIZATION:
    RQ_UNHANDLED_ERROR("user-defined concept evaluation is not implemented");
    return false;
  default:
    RQ_UNHANDLED_ERROR("unsupported concept");
    return false;
  }
}

} // namespace rq
