#include <rq/context.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

namespace rq {

[[nodiscard]] rq::DeductionInfo
Generator::deduceType(rq::SymbolTable &host, rq::Expression &expression) {
  std::ignore = host;
  using K = rq::Keyword;
  switch (expression.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

  // LITERALS
  case K::INTEGER_LITERAL: {
    rq::IntegerLiteralType &literal =
        this->getContext().acquireIntegerLiteralType();
    rq::QualifiedType &qtype = this->getContext().acquireQualifiedType(literal);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  case K::FLOAT_LITERAL: {
    rq::FloatLiteralType &literal =
        this->getContext().acquireFloatLiteralType();
    rq::QualifiedType &qtype = this->getContext().acquireQualifiedType(literal);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  case K::STRING_LITERAL: {
    rq::Context &context = this->getContext();
    rq::Wrap &slice =
        context.acquireWrap(context.acquireSlice(), context.acquireUtf8Type());
    rq::QualifiedType &qtype =
        context.acquireQualifiedType(slice, rq::QualifierFuseFlags::TEXTUAL, 0);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  case K::GLYPH_LITERAL: {
    rq::GlyphLiteralType &literal =
        this->getContext().acquireGlyphLiteralType();
    rq::QualifiedType &qtype = this->getContext().acquireQualifiedType(literal);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  case K::IDENTIFIER_LITERAL: {
    if (!this->resolveIdentifier(host, expression)) {
      return rq::DeductionInfo::makeError();
    }
    return this->deduceType(host, expression);
  }
  case K::REFLECT_LITERAL:
    return rq::DeductionInfo::makeConcept();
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
  case K::NOT_EQUAL: {
    rq::BooleanType &boolean = this->getContext().acquireBooleanType();
    rq::QualifiedType &qtype = this->getContext().acquireQualifiedType(boolean);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }

  // APPLY
  case K::EXTEND:
    return rq::DeductionInfo::makeConcept();
  case K::INSTANTIATE_EXTENSION_TYPE:
    return rq::DeductionInfo::makeConcept();
  case K::INSTANTIATE_CONFORMITY:
    return rq::DeductionInfo::makeConcept();
  case K::INSTANTIATE_REALIZATION:
    return rq::DeductionInfo::makeConcept();
  case K::BINDING:
    RQ_UNREACHABLE();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    return rq::DeductionInfo::makeConcept();
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    return rq::DeductionInfo::makeConcept();
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return rq::DeductionInfo::makeConcept();
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF: {
    if (!this->resolveAsIdentifierOf(host, expression)) {
      return rq::DeductionInfo::makeError();
    }
    return this->deduceType(host, expression);
  }

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return this->deduceConcatenateBranches(host, expression);
  case K::INSTANTIATE_JUXT:
    return this->deduceJuxt(host, expression);
  case K::INSTANTIATE_JUXT_TYPE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_TRIP:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    RQ_UNREACHABLE();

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
    RQ_UNREACHABLE();
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    RQ_UNREACHABLE();
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    RQ_UNREACHABLE();

  // BITWISE
  case K::BITWISE_OR:
    RQ_UNREACHABLE();
  case K::BITWISE_AND:
    RQ_UNREACHABLE();
  case K::BITWISE_XOR:
    RQ_UNREACHABLE();
  case K::BITWISE_COMPLEMENT:
    RQ_UNREACHABLE();
  case K::BITWISE_SHIFT_LEFT:
    RQ_UNREACHABLE();
  case K::BITWISE_SHIFT_RIGHT:
    RQ_UNREACHABLE();
  case K::BITWISE_ROTATE_LEFT:
    RQ_UNREACHABLE();
  case K::BITWISE_ROTATE_RIGHT:
    RQ_UNREACHABLE();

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
    RQ_UNREACHABLE();
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    RQ_UNREACHABLE();
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    RQ_UNREACHABLE();
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    RQ_UNREACHABLE();
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    RQ_UNREACHABLE();
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    RQ_UNREACHABLE();
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    RQ_UNREACHABLE();
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    RQ_UNREACHABLE();
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_UNREACHABLE();
  case K::CALL:
    RQ_UNREACHABLE();
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    RQ_UNREACHABLE();
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    RQ_UNREACHABLE();
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    RQ_UNREACHABLE();
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    RQ_UNREACHABLE();
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    RQ_UNREACHABLE();
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    RQ_UNREACHABLE();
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
    RQ_UNREACHABLE();
  case K::INSTANTIATE_ARRAY:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_REF:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_PTR:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SLICE:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SPLIT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_GENERIC:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_COMPOSITION:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_ADAPTION:
    RQ_UNREACHABLE();

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

  // BRACES
  case K::INSTANTIATE_TUPLE:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_LAYOUT:
    RQ_UNREACHABLE();
  case K::SPECIALIZE:
    RQ_UNREACHABLE();

  // PROCS
  case K::INSTANTIATE_SIGNATURE:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_PLACEMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_PARAMETER:
    RQ_UNREACHABLE();
  case K::PROC:
    RQ_UNREACHABLE();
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
    RQ_UNREACHABLE();
  case K::TRUE:
    [[fallthrough]];
  case K::FALSE: {
    rq::BooleanType &boolean = this->getContext().acquireBooleanType();
    rq::QualifiedType &qtype = this->getContext().acquireQualifiedType(boolean);
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  case K::CALLSITE:
    RQ_UNREACHABLE();

  // BUILTIN TYPES
  case K::INTEGER_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::FLOAT_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::STRING_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::GLYPH_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case K::UNKNOWN:
    RQ_UNREACHABLE();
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
  case K::FIRST_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::FIRST_VARIADIC_ARGUMENT_OF:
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
  case K::RESIDENT:
    RQ_UNREACHABLE();
  case K::FLANK:
    RQ_UNREACHABLE();
  case K::TRANSPARENT:
    RQ_UNREACHABLE();
  case K::OPAQUE:
    RQ_UNREACHABLE();
  case K::PRIVATE:
    RQ_UNREACHABLE();
  case K::PUBLIC:
    RQ_UNREACHABLE();
  case K::INTERNAL:
    RQ_UNREACHABLE();
  case K::EXPORT:
    RQ_UNREACHABLE();
  case K::MUTABLE:
    RQ_UNREACHABLE();
  case K::PARTIALLY_MUTABLE:
    RQ_UNREACHABLE();
  case K::CONSTANT:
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
  case K::PRESET:
    RQ_UNREACHABLE();
  case K::SINGLETON:
    RQ_UNREACHABLE();
  case K::CAPTURE:
    RQ_UNREACHABLE();
  case K::LINKED:
    RQ_UNREACHABLE();
  case K::INLINE:
    RQ_UNREACHABLE();
  case K::PURE:
    RQ_UNREACHABLE();
  case K::IMPURE:
    RQ_UNREACHABLE();
  case K::STANDARD_MANGLE:
    RQ_UNREACHABLE();
  case K::MANGLE:
    RQ_UNREACHABLE();
  case K::PAD:
    RQ_UNREACHABLE();
  case K::PACK:
    RQ_UNREACHABLE();
  case K::EQUIVOCAL:
    RQ_UNREACHABLE();
  case K::LIKELY:
    RQ_UNREACHABLE();
  case K::UNLIKELY:
    RQ_UNREACHABLE();
  case K::SUPPORTED:
    RQ_UNREACHABLE();
  case K::DEPRECIATED:
    RQ_UNREACHABLE();
  case K::EXPERIMENTAL:
    RQ_UNREACHABLE();
  case K::MOVEABLE:
    RQ_UNREACHABLE();
  case K::COPYABLE:
    RQ_UNREACHABLE();
  case K::INVARIADIC:
    RQ_UNREACHABLE();
  case K::VARIADIC:
    RQ_UNREACHABLE();
  case K::POLYADIC:
    RQ_UNREACHABLE();
  case K::BEST_LOCATION:
    RQ_UNREACHABLE();
  case K::LOCATION:
    RQ_UNREACHABLE();
  case K::TEMPLATE:
    RQ_UNREACHABLE();
  case K::OVERLOAD:
    RQ_UNREACHABLE();
  case K::CONSTRAINT:
    RQ_UNREACHABLE();
  case K::MANUAL:
    RQ_UNREACHABLE();
  case K::AUTO:
    RQ_UNREACHABLE();
  case K::DIRECT:
    RQ_UNREACHABLE();
  case K::VIRTUAL:
    RQ_UNREACHABLE();
  case K::REQUIRE:
    RQ_UNREACHABLE();
  case K::ENSURE:
    RQ_UNREACHABLE();

  // QUALIFIERS
  case K::NO_MUT:
    RQ_UNREACHABLE();
  case K::PARTIAL_MUT:
    RQ_UNREACHABLE();
  case K::MUT:
    RQ_UNREACHABLE();
  case K::NO_MARGIN:
    RQ_UNREACHABLE();
  case K::MARGIN:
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
  case K::DESTRUCTOR:
    RQ_UNREACHABLE();
  case K::DESTRUCTOR_OF:
    RQ_UNREACHABLE();
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEKER:
    RQ_UNREACHABLE();
  case K::PEEKER_OF:
    RQ_UNREACHABLE();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    RQ_UNREACHABLE();
  case K::CONSUMER:
    RQ_UNREACHABLE();
  case K::CONSUMER_OF:
    RQ_UNREACHABLE();
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBER:
    RQ_UNREACHABLE();
  case K::PROBER_OF:
    RQ_UNREACHABLE();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    RQ_UNREACHABLE();
  case K::ITERATOR:
    RQ_UNREACHABLE();
  case K::ITERATOR_OF:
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
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_OF:
    RQ_UNREACHABLE();
  case K::OVERLOAD_OF:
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
  case K::CONCEPT_CONCEPT:
    RQ_UNREACHABLE();
  case K::SUBSYMBOL_CONCEPT:
    RQ_UNREACHABLE();
  case K::ARRAY_CONCEPT:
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
  case K::QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MUT_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::MARGIN_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::UNINIT_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();
  case K::TEXTUAL_QUALIFIER_CONCEPT:
    RQ_UNREACHABLE();

  case K::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceArithmeticBranches(rq::SymbolTable &host,
                                    rq::Expression &expression) {
  rq::Expression &first = expression.getBranch();
  rq::DeductionInfo common = this->deduceType(host, first);
  for (rq::Expression &branch : first.getNextSubrange()) {
    rq::DeductionInfo narrow = this->deduceType(host, branch);
    common = this->getCommonArithmeticType(common, narrow);
  }
  return common;
}

[[nodiscard]] rq::DeductionInfo
Generator::getCommonArithmeticType(rq::DeductionInfo original,
                                   rq::DeductionInfo narrowed) {
  using S = rq::SymbolKind;
  if (!original.getIsOk()) {
    return rq::DeductionInfo::makeError();
  }
  if (!narrowed.getIsOk()) {
    return rq::DeductionInfo::makeError();
  }
  if (original.getIsConcept()) {
    return rq::DeductionInfo::makeError();
  }
  if (narrowed.getIsConcept()) {
    return rq::DeductionInfo::makeError();
  }
  rq::QualifiedType &original_qtype = original.getQualifiedType();
  rq::Symbol &original_type = original_qtype.getType();
  rq::QualifiedType &narrow_qtype = narrowed.getQualifiedType();
  rq::Symbol &narrow_type = narrow_qtype.getType();
  if (original_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getIsInteger()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getIsFloat()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    return rq::DeductionInfo::makeError();
  }
  if (original_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getIsInteger()) {
      return rq::DeductionInfo::makeError();
    }
    if (narrow_type.getIsFloat()) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
  }
  if (original_type.getIsInteger()) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      return rq::DeductionInfo::makeError();
    }
    if (narrow_type.getIsInteger()) {
      if (narrow_type != original_type) {
        return rq::DeductionInfo::makeError();
      }
      if (narrow_type == original_type) {
        rq::QualifiedType &common_qtype =
            this->getContext().acquireQualifiedType(original_type);
        return rq::DeductionInfo::makeQualifiedType(common_qtype);
      }
      RQ_UNREACHABLE();
    }
    if (narrow_type.getIsFloat()) {
      return rq::DeductionInfo::makeError();
    }
  }
  if (original_type.getIsFloat()) {
    if (narrow_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE) {
      return rq::DeductionInfo::makeError();
    }
    if (narrow_type.getSymbolKind() == S::FLOAT_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (narrow_type.getIsInteger()) {
      return rq::DeductionInfo::makeError();
    }
    if (narrow_type.getIsFloat()) {
      if (narrow_type != original_type) {
        return rq::DeductionInfo::makeError();
      }
      if (narrow_type == original_type) {
        rq::QualifiedType &common_qtype =
            this->getContext().acquireQualifiedType(original_type);
        return rq::DeductionInfo::makeQualifiedType(common_qtype);
      }
      RQ_UNREACHABLE();
    }
  }
  return rq::DeductionInfo::makeError();
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceLogicalBranches(rq::SymbolTable &host,
                                 rq::Expression &expression) {
  std::ignore = host;
  std::ignore = expression;
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceStorage(rq::Expression &expression) {
  RQ_ASSERT(expression.getKeyword() == rq::Keyword::STORAGE_LITERAL,
            "not storage literal");
  rq::Entity &entity = expression.getStorage();
  if (llvm::isa<rq::EagerVariable>(entity)) {
    rq::EagerVariable &var = llvm::cast<rq::EagerVariable>(entity);
    rq::QualifiedType &qtype = rq::dereferencePtr(var.getQualifiedTypePtr());
    return rq::DeductionInfo::makeQualifiedType(qtype);
  } else if (llvm::isa<rq::LazyVariable>(entity)) {
    rq::LazyVariable &var = llvm::cast<rq::LazyVariable>(entity);
    rq::QualifiedType &qtype = rq::dereferencePtr(var.getQualifiedTypePtr());
    return rq::DeductionInfo::makeQualifiedType(qtype);
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceTemporary(rq::Expression &expression) {
  RQ_ASSERT(expression.getKeyword() == rq::Keyword::TEMPORARY_LITERAL,
            "not temporary literal");
  std::size_t temporary_i = expression.getTemporaryI();
  rq::Temporary &temporary = this->getTemporary(temporary_i);
  rq::QualifiedType &qtype = temporary.type;
  return rq::DeductionInfo::makeQualifiedType(qtype);
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceConcatenateBranches(rq::SymbolTable &host,
                                     rq::Expression &expression) {
  rq::Expression &first = expression.getBranch();
  rq::DeductionInfo common = this->deduceType(host, first);
  for (rq::Expression &branch : first.getNextSubrange()) {
    rq::DeductionInfo narrow = this->deduceType(host, branch);
    common = this->getCommonConcatenateType(common, narrow);
  }
  return common;
}

[[nodiscard]] rq::DeductionInfo
Generator::getCommonConcatenateType(rq::DeductionInfo original,
                                    rq::DeductionInfo narrowed) {
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  if (!original.getIsOk()) {
    return rq::DeductionInfo::makeError();
  }
  if (!narrowed.getIsOk()) {
    return rq::DeductionInfo::makeError();
  }
  if (original.getIsConcept()) {
    return rq::DeductionInfo::makeError();
  }
  if (narrowed.getIsConcept()) {
    return rq::DeductionInfo::makeError();
  }
  rq::QualifiedType &original_qtype = original.getQualifiedType();
  rq::Symbol &original_type = original_qtype.getType();
  rq::QualifiedType &narrow_qtype = narrowed.getQualifiedType();
  rq::Symbol &narrow_type = narrow_qtype.getType();
  if (original_type.getSymbolKind() == S::STRING_LITERAL_TYPE) {
    if (narrow_type.getSymbolKind() == S::STRING_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (rq::getHasAll(narrow_qtype.getFlags(), QFF::TEXTUAL)) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(narrow_qtype, QFF::TEXTUAL);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    return rq::DeductionInfo::makeError();
  }
  if (rq::getHasAll(original_qtype.getFlags(), QFF::TEXTUAL)) {
    if (narrow_type.getSymbolKind() == S::STRING_LITERAL_TYPE) {
      rq::QualifiedType &common_qtype =
          this->getContext().acquireQualifiedType(original_type);
      return rq::DeductionInfo::makeQualifiedType(common_qtype);
    }
    if (rq::getHasAll(narrow_qtype.getFlags(), QFF::TEXTUAL)) {
      RQ_TODO_IMPLEMENTATION();
    }
    return rq::DeductionInfo::makeError();
  }
  return rq::DeductionInfo::makeError();
}

[[nodiscard]] rq::DeductionInfo
Generator::deduceJuxt(rq::SymbolTable &host, rq::Expression &expression) {}

} // namespace rq
