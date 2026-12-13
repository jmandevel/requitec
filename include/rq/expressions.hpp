#pragma once

#include <rq/allocator.hpp>
#include <rq/entity.hpp>
#include <rq/iterators.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/DenseMap.h>
#include <llvm/ADT/FoldingSet.h>
#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/SMLoc.h>

#include <cstddef>
#include <cstdint>
#include <limits>

namespace rq {

// Expression represents individual expressions in the AST. Each is identified
// by a keyword.
struct Expression;

static constexpr std::size_t KEYWORD_COUNT =
    static_cast<std::size_t>(rq::Keyword::LAST);

[[nodiscard]] inline llvm::StringRef getName(rq::Keyword keyword) {
  using namespace rq;
  using K = Keyword;
  switch (keyword) {
  case K::NONE:
    return "_none";

    // LITERALS
  case K::INTEGER_LITERAL:
    return "__integer_literal";
  case K::FLOAT_LITERAL:
    return "__float_literal";
  case K::STRING_LITERAL:
    return "__string_literal";
  case K::CODEUNIT_LITERAL:
    return "__codeunit_literal";
  case K::IDENTIFIER_LITERAL:
    return "__identifier_literal";
  case K::DECLARATION_LITERAL:
    return "__declaration_literal";
  case K::SEMANTIC_LITERAL:
    return "__semantic_literal";

  // ERRORS
  case K::ERROR:
    return "_error";

  // SITUATIONAL
  case K::UNSITUATED_PARENTHESIS_GROUP:
    return "_unsituated_parenthesis_group";
  case K::UNSITUATED_EQUAL_OPERATOR:
    return "_unsituated_equal_operator";
  case K::UNSITUATED_ASCRIBE_MODIFIER:
    return "_unsituated_ascribe_modifier";
  case K::UNSITUATED_ASCRIBE_QUALIFIER:
    return "_unsituated_ascribe_qualifier";
  case K::UNSITUATED_TRAIN:
    return "_unsituated_train";

  // LOGICAL
  case K::LOGICAL_AND:
    return "_logical_and";
  case K::LOGICAL_OR:
    return "_logical_or";
  case K::LOGICAL_COMPLEMENT:
    return "_logical_complement";

  // COMPARISON
  case K::GREATER:
    return "_greater";
  case K::GREATER_EQUAL:
    return "_greater_equal";
  case K::LESS:
    return "_less";
  case K::LESS_EQUAL:
    return "_less_equal";
  case K::EQUAL:
    return "_equal";
  case K::NOT_EQUAL:
    return "_not_equal";

  // APPLY
  case K::EXTEND:
    return "_extend";
  case K::INSTANTIATE_EXTENSION:
    return "_Extension";
  case K::INSTANTIATE_CONFORMITY:
    return "_Conformity";
  case K::INSTANTIATE_REALIZATION:
    return "_Realization";
  case K::INSTANTIATE_ADAPTION:
    return "Adaption";
  case K::BINDING:
    return "_binding";
  case K::UPBINDING:
    return "_upbinding";
  case K::ASCRIBE_QUALIFIER:
    return "_ascribe_qualifier";
  case K::ASCRIBE_MODIFIER:
    return "_ascribe_modifier";
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    return "_modifier_attachment";
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return "_qualifier_attachment";
  case K::AS_IDENTIFIER:
    return "as_identifier";
  case K::AS_IDENTIFIER_OF:
    return "_as_identifier_of";

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return "_concatenate";
  case K::INSTANTIATE_JUXT:
    return "_juxt";
  case K::INSTANTIATE_JUXT_TYPE:
    return "Juxt";
  case K::JUXT_RANGE:
    return "juxt_range";
  case K::JUXT_RANGE_OF:
    return "_juxt_range_of";
  case K::INSTANTIATE_TRIP:
    return "_trip";
  case K::TRIP_RANGE:
    return "trip_range";
  case K::TRIP_RANGE_OF:
    return "_trip_range_of";

  // ARITHMETIC
  case K::ADD:
    return "_add";
  case K::SUBTRACT:
    return "_subtract";
  case K::MULTIPLY:
    return "_multiply";
  case K::DIVIDE:
    return "_divide";
  case K::MODULUS:
    return "_modulus";
  case K::WRAPPING_ADD:
    return "_wrapping_add";
  case K::WRAPPING_SUBTRACT:
    return "_wrapping_subtract";
  case K::WRAPPING_MULTIPLY:
    return "_wrapping_multiply";
  case K::SATURATING_ADD:
    return "_saturating_add";
  case K::SATURATING_SUBTRACT:
    return "_saturating_subtract";
  case K::SATURATING_MULTIPLY:
    return "_saturating_multiply";
  case K::NEGATE:
    return "_negate";

  // CASTS
  case K::AS:
    return "as";
  case K::AS_OF:
    return "_as_of";
  case K::OF:
    return "of";
  case K::OF_OF:
    return "_of_of";
  case K::CAST:
    return "cast";
  case K::CAST_OF:
    return "_cast_of";
  case K::BITWISE_CAST:
    return "bitwise_cast";
  case K::BITWISE_CAST_OF:
    return "_bitwise_cast_of";
  case K::SIGNATURE_CAST:
    return "signature_cast";
  case K::SIGNATURE_CAST_OF:
    return "_signature_cast_of";

  // BITWISE
  case K::BITWISE_OR:
    return "_bitwise_or";
  case K::BITWISE_AND:
    return "_bitwise_and";
  case K::BITWISE_XOR:
    return "_bitwise_xor";
  case K::BITWISE_COMPLEMENT:
    return "_bitwise_complement";
  case K::BITWISE_SHIFT_LEFT:
    return "_bitwise_shift_left";
  case K::BITWISE_SHIFT_RIGHT:
    return "_bitwise_shift_right";
  case K::BITWISE_ROTATE_LEFT:
    return "bitwise_rotate_left";
  case K::BITWISE_ROTATE_RIGHT:
    return "bitwise_rotate_right";

  // MEMORY
  case K::ASSIGN:
    return "_assign";
  case K::INDETERMINATE_ASSIGN:
    return "_indeterminate_assign";
  case K::SPLIT:
    return "split";
  case K::RVALUE_LABEL:
    return "_rvalue_label";
  case K::POLYADIC_PARAMETER:
    return "_polyadic_parameter";
  case K::CONTENT:
    return "content";
  case K::CONTENT_OF:
    return "_content_of";
  case K::PTR:
    return "ptr";
  case K::PTR_OF:
    return "_ptr_of";
  case K::SLICE:
    return "slice";
  case K::SLICE_OF:
    return "_slice_of";
  case K::PROC_PTR:
    return "proc_ptr";
  case K::PROC_PTR_OF:
    return "_proc_ptr_of";
  case K::REF:
    return "ref";
  case K::REF_OF:
    return "_ref_of";
  case K::DATA_PTR:
    return "data_ptr";
  case K::DATA_PTR_OF:
    return "_data_ptr_of";
  case K::MOVE:
    return "move";
  case K::MOVE_OF:
    return "_move_of";
  case K::TAKE:
    return "take";
  case K::TAKE_OF:
    return "_take_of";
  case K::TO:
    return "to";
  case K::TO_OF:
    return "_to_of";
  case K::CALL:
    return "_call";
  case K::EMPLACE:
    return "emplace";
  case K::EMPLACE_OF:
    return "_emplace_of";
  case K::INVOKE:
    return "invoke";
  case K::INVOKE_OF:
    return "_invoke_of";
  case K::COMPOSE:
    return "compose";
  case K::COMPOSE_OF:
    return "_compose_of";
  case K::DECOMPOSE:
    return "decompose";
  case K::DECOMPOSE_OF:
    return "_decompose_of";
  case K::ADAPT:
    return "adapt";
  case K::ADAPT_OF:
    return "_adapt_of";
  case K::INPLACE_DESTROY:
    return "inplace_destroy";
  case K::INPLACE_DESTROY_OF:
    return "_inplace_destroy_of";
  case K::INIT:
    return "init";
  case K::INIT_OF:
    return "_init_of";
  case K::INPLACE_INIT:
    return "inplace_init";
  case K::INPLACE_INIT_OF:
    return "_inplace_init_of";

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    return "_wrap";
  case K::INSTANTIATE_ARRAY:
    return "Array";
  case K::INSTANTIATE_REF:
    return "Ref";
  case K::INSTANTIATE_PTR:
    return "Ptr";
  case K::INSTANTIATE_SLICE:
    return "Slice";
  case K::INSTANTIATE_SPLIT:
    return "Split";
  case K::INSTANTIATE_GENERIC:
    return "Generic";

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    return "_positional_parameters_end";
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    return "_nonpositional_parameters_begin";
  case K::LOCKED_PARAMETERS_BEGIN:
    return "_locked_parameters_begin";

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return "_tuple";
  case K::NAMED_ELEMENT:
    return "_named_element";
  case K::INSTANTIATE_LAYOUT:
    return "_layout";
  case K::SPECIALIZE:
    return "_specialize";

  // PROCS
  case K::NAMED_ARGUMENT:
    return "_named_argument";
  case K::INSTANTIATE_SIGNATURE:
    return "_Signature";
  case K::INSTANTIATE_PLACEMENT:
    return "Placement";
  case K::INSTANTIATE_COMPOSITION:
    return "Composition";
  case K::INSTANTIATE_PARAMETER:
    return "Parameter";
  case K::DEFAULT_VALUE_PARAMETER:
    return "_default_value_parameter";
  case K::PROC:
    return "proc";
  case K::IMPLEMENT_PROC:
    return "implement_proc";
  case K::USE_PROC:
    return "use_proc";
  case K::CONSTRUCTOR:
    return "constructor";
  case K::LAYOUT_CONSTRUCTOR:
    return "layout_constructor";

  // CONTROL FLOW
  case K::RETURN:
    return "return";

  // DECLARED TYPES
  case K::CLASS:
    return "class";
  case K::ENUM:
    return "enum";
  case K::INTERFACE:
    return "interface";
  case K::ADAPTER:
    return "adapter";
  case K::VARIANT:
    return "variant";

  // VALUES
  case K::ARRAY:
    return "array";
  case K::TRUE:
    return "true";
  case K::FALSE:
    return "false";
  case K::CALLSITE:
    return "callsite";

  // BUILTIN TYPES
  case K::SEQUENCE_CONDITION_TYPE:
    return "SequenceCondition";
  case K::SEQUENCE_STEP_TYPE:
    return "SequenceStep";
  case K::INTEGER_LITERAL_TYPE:
    return "_IntegerLiteral";
  case K::FLOAT_LITERAL_TYPE:
    return "_FloatLiteral";
  case K::STRING_LITERAL_TYPE:
    return "_StringLiteral";
  case K::CODEUNIT_LITERAL_TYPE:
    return "_CodeunitLiteral";
  case K::UNKNOWN:
    return "Unknown";
  case K::INFERENCE:
    return "_Inference";
  case K::EXPRESSION:
    return "Expression";
  case K::EXPRESSION_RANGE_TYPE:
    return "ExpressionRange";
  case K::SYMBOL_RANGE_TYPE:
    return "SymbolRange";
  case K::VOID:
    return "_Void";
  case K::NO_RETURN:
    return "NoReturn";
  case K::BOOL:
    return "Bool";
  case K::HALF:
    return "Half";
  case K::SINGLE:
    return "Single";
  case K::DOUBLE:
    return "Double";
  case K::QUADRUPLE:
    return "Quadruple";
  case K::BINARY16:
    return "Binary16";
  case K::BINARY32:
    return "Binary32";
  case K::BINARY64:
    return "Binary64";
  case K::BINARY128:
    return "Binary128";
  case K::BFLOAT16:
    return "BFloat16";
  case K::SINT:
    return "SInt";
  case K::UINT:
    return "UInt";
  case K::FSINT:
    return "FSInt";
  case K::FUINT:
    return "FUInt";
  case K::LSINT:
    return "LSInt";
  case K::LUINT:
    return "LUInt";
  case K::SSIZE:
    return "SSize";
  case K::USIZE:
    return "USize";
  case K::SINDEX:
    return "SIndex";
  case K::UINDEX:
    return "UIndex";
  case K::CHAR:
    return "Char";
  case K::ASCII:
    return "Ascii";
  case K::UTF8:
    return "Utf8";

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    return "VariadicArguments";
  case K::FIRST_VARIADIC_ARGUMENT:
    return "first_variadic_argument";
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    return "_first_variadic_argument_of";
  case K::NEXT_VARIADIC_ARGUMENT:
    return "next_variadic_argument";
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    return "_next_variadic_argument_of";
  case K::VARIADIC_ARGUMENTS:
    return "variadic_arguments";

  // SCOPES
  case K::IF:
    return "if";
  case K::ELSE_IF:
    return "else_if";
  case K::ELSE:
    return "else";
  case K::SWITCH:
    return "switch";
  case K::CASE:
    return "case";
  case K::MATCH:
    return "match";
  case K::ARM:
    return "arm";
  case K::TRY:
    return "try";
  case K::CATCH:
    return "catch";
  case K::FOR:
    return "for";
  case K::WHILE:
    return "while";
  case K::SCOPE:
    return "scope";
  case K::IDENTIFIED_IF:
    return "_identified_if";
  case K::IDENTIFIED_ELSE_IF:
    return "_identified_else_if";
  case K::IDENTIFIED_ELSE:
    return "_identified_else";
  case K::IDENTIFIED_SWITCH:
    return "_identified_switch";
  case K::IDENTIFIED_CASE:
    return "_identified_case";
  case K::IDENTIFIED_FOR:
    return "_identified_for";
  case K::IDENTIFIED_WHILE:
    return "_identified_while";
  case K::IDENTIFIED_SCOPE:
    return "_identified_scope";
  case K::FOLD:
    return "fold";
  case K::IDENTIFIED_FOLD:
    return "_identified_fold";
  case K::CHECK_GLOBAL:
    return "check_global";
  case K::CHECK_FRAME:
    return "check_frame";
  case K::VALIDATE:
    return "validate";
  case K::BREAK:
    return "break";
  case K::BREAK_OF:
    return "_break_of";
  case K::CONTINUE:
    return "continue";
  case K::CONTINUE_OF:
    return "_continue_of";

  // RANGES
  case K::INSTANTIATE_SEQUENCE:
    return "Sequence";
  case K::WHILST_FOREVER:
    return "whilst_forever";
  case K::WHILST_LESS:
    return "whilst_less";
  case K::WHILST_LESS_EQUAL:
    return "whilst_less_equal";
  case K::WHILST_GREATER:
    return "whilst_greater";
  case K::WHILST_GREATER_EQUAL:
    return "whilts_greater_equal";
  case K::WHILST_EQUAL:
    return "whilst_equal";
  case K::WHILST_NOT_EQUAL:
    return "whilst_not_equal";
  case K::DO_NOTHING:
    return "do_nothing";
  case K::DO_ADD:
    return "do_add";
  case K::DO_SUBTRACT:
    return "do_subtract";
  case K::DO_MULTIPLY:
    return "do_multiply";
  case K::DO_DIVIDE:
    return "do_divide";
  case K::DO_MODULUS:
    return "do_modulus";
  case K::DO_WRAPPING_ADD:
    return "do_wrapping_add";
  case K::DO_WRAPPING_SUBTRACT:
    return "do_wrapping_subtract";
  case K::DO_WRAPPING_MULTIPLY:
    return "do_wrapping_multiply";
  case K::DO_SATURATING_ADD:
    return "do_saturating_add";
  case K::DO_SATURATING_SUBTRACT:
    return "do_saturating_subtract";
  case K::DO_SATURATING_MULTIPLY:
    return "do_saturating_multiply";
  case K::ARITHMETIC_SEQUENCE:
    return "_arithmetic_sequence";
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS:
    return "_arithmetic_sequence_condition_less";
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER:
    return "_arithmetic_sequence_condition_greater";
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS_EQUAL:
    return "_arithmetic_sequence_condition_less_equal";
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER_EQUAL:
    return "_arithmetic_sequence_condition_greater_equal";
  case K::ARITHMETIC_SEQUENCE_CONDITION_EQUAL:
    return "_arithmetic_sequence_condition_equal";
  case K::ARITHMETIC_SEQUENCE_CONDITION_NOT_EQUAL:
    return "_arithmetic_sequence_condition_not_equal";
  case K::ARITHMETIC_SEQUENCE_STEP_ADD:
    return "_arithmetic_sequence_step_add";
  case K::ARITHMETIC_SEQUENCE_STEP_SUBTRACT:
    return "_arithmetic_sequence_step_subtract";
  case K::ARITHMETIC_SEQUENCE_STEP_MULTIPLY:
    return "_arithmetic_sequence_step_multiply";
  case K::ARITHMETIC_SEQUENCE_STEP_DIVIDE:
    return "_arithmetic_sequence_step_divide";
  case K::ARITHMETIC_SEQUENCE_STEP_MODULUS:
    return "_arithmetic_sequence_step_modulus";
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_ADD:
    return "_arithmetic_sequence_step_wrapping_add";
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_SUBTRACT:
    return "_arithmetic_sequence_step_wrapping_subtract";
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_MULTIPLY:
    return "_arithmetic_sequence_step_wrapping_multiply";
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_ADD:
    return "_arithmetic_sequence_step_saturating_add";
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_SUBTRACT:
    return "_arithmetic_sequence_step_saturating_subtract";
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_MULTIPLY:
    return "_arithmetic_sequence_step_saturating_multiply";

  // ENTITY GRAPH
  case K::IMPORT:
    return "import";
  case K::IMPORT_OF:
    return "_import_of";
  case K::NAMESPACE:
    return "namespace";
  case K::C:
    return "c";

  // HINTS
  case K::DEV_PRINT:
    return "dev_print";
  case K::DEBUG_BREAK:
    return "debug_break";
  case K::ABORT:
    return "abort";
  case K::ASSERT:
    return "assert";
  case K::UNREACHABLE:
    return "unreachable";
  case K::ASSUME:
    return "assume";

  // MODIFIERS
  case K::NO_MODIFIER:
    return "no_modifier";
  case K::ANCHOR:
    return "anchor";
  case K::INITS:
    return "inits";
  case K::RESIDENT:
    return "resident";
  case K::FLANK:
    return "flank";
  case K::TRANSPARENT:
    return "transparent";
  case K::OPAQUE:
    return "opaque";
  case K::PRIVATE:
    return "private";
  case K::PUBLIC:
    return "public";
  case K::INTERNAL:
    return "internal";
  case K::EXPORT:
    return "export";
  case K::MUTABLE:
    return "mutable";
  case K::PARTIALLY_MUTABLE:
    return "partially_mutable";
  case K::CONSTANT:
    return "constant";
  case K::EAGER:
    return "eager";
  case K::LAZY:
    return "lazy";
  case K::PRE:
    return "pre";
  case K::POST:
    return "post";
  case K::ALIAS:
    return "alias";
  case K::ENUMERATOR:
    return "enumerator";
  case K::CONCEPT:
    return "concept";
  case K::RUNTIME:
    return "runtime";
  case K::COMTIME:
    return "comtime";
  case K::ANYTIME:
    return "anytime";
  case K::PRESET:
    return "preset";
  case K::SINGLETON:
    return "singleton";
  case K::CAPTURE:
    return "capture";
  case K::LINKED:
    return "linked";
  case K::INLINE:
    return "inline";
  case K::PURE:
    return "pure";
  case K::IMPURE:
    return "impure";
  case K::STANDARD_MANGLE:
    return "standard_mangle";
  case K::MANGLE:
    return "mangle";
  case K::PAD:
    return "pad";
  case K::PACK:
    return "pack";
  case K::EQUIVOCAL:
    return "equivocal";
  case K::LIKELY:
    return "likely";
  case K::UNLIKELY:
    return "unlikely";
  case K::SUPPORTED:
    return "supported";
  case K::DEPRECIATED:
    return "depreciated";
  case K::EXPERIMENTAL:
    return "experimental";
  case K::MOVEABLE:
    return "moveable";
  case K::COPYABLE:
    return "copyable";
  case K::INVARIADIC:
    return "invariadic";
  case K::VARIADIC:
    return "variadic";
  case K::POLYADIC:
    return "polyadic";
  case K::BEST_LOCATION:
    return "best_location";
  case K::LOCATION:
    return "location";
  case K::TEMPLATE:
    return "template";
  case K::OVERLOAD:
    return "overload";
  case K::CONSTRAINT:
    return "constraint";
  case K::MANUAL:
    return "manual";
  case K::AUTO:
    return "auto";
  case K::DIRECT:
    return "direct";
  case K::VIRTUAL:
    return "virtual";
  case K::REQUIRE:
    return "require";
  case K::ENSURE:
    return "ensure";

  // TYPE MODIFIERS
  case K::NO_MUT:
    return "no_mut";
  case K::MUT:
    return "mut";
  case K::PARTIAL_MUT:
    return "partial_mut";
  case K::NO_VOLATILE:
    return "no_volatile";
  case K::VOLATILE:
    return "volatile";
  case K::NO_ATOMIC:
    return "no_atomic";
  case K::ATOMIC:
    return "atomic";
  case K::NO_NULL_TERMINATE:
    return "no_null_terminate";
  case K::NULL_TERMINATE:
    return "null_terminate";
  case K::NO_MARGIN:
    return "no_margin";
  case K::MARGIN:
    return "margin";
  case K::NO_THROWS:
    return "no_throws";
  case K::THROWS:
    return "throws";
  case K::NO_UNINIT:
    return "no_uninit";
  case K::UNINIT:
    return "uninit";

  // REFLECTIONS
  case K::MODULE:
    return "module";
  case K::MODULE_OF:
    return "_module_of";
  case K::MEMBER_OF:
    return "_member_of";
  case K::BAKE:
    return "bake";
  case K::BAKE_OF:
    return "_bake_of";
  case K::IGNORE:
    return "ignore";
  case K::IGNORE_OF:
    return "_ignore_of";
  case K::BYTE_SIZE:
    return "byte_size";
  case K::BYTE_SIZE_OF:
    return "_byte_size_of";
  case K::BIT_DEPTH:
    return "bit_depth";
  case K::BIT_DEPTH_OF:
    return "_bit_depth_of";
  case K::ELEMENT_COUNT:
    return "element_count";
  case K::ELEMENT_COUNT_OF:
    return "_element_count_of";
  case K::SNIPPET:
    return "snippet";
  case K::SNIPPET_OF:
    return "_snippet_of";
  case K::NAME:
    return "name";
  case K::NAME_OF:
    return "_name_of";
  case K::LINE:
    return "line";
  case K::LINE_OF:
    return "_line_of";
  case K::COLUMN:
    return "column";
  case K::COLUMN_OF:
    return "_column_of";
  case K::IS:
    return "is";
  case K::IS_OF:
    return "_is_of";
  case K::HOLDS:
    return "holds";
  case K::HOLDS_OF:
    return "_holds_of";
  case K::TYPE:
    return "type";
  case K::TYPE_OF:
    return "_type_of";
  case K::HAS_MEMBER:
    return "has_member";
  case K::HAS_MEMBER_OF:
    return "_has_member_of";
  case K::HAS:
    return "has";
  case K::HAS_OF:
    return "_has_of";
  case K::GET:
    return "get";
  case K::GET_OF:
    return "_get_of";
  case K::SIGNATURE:
    return "signature";
  case K::SIGNATURE_OF:
    return "_signature_of";
  case K::SYNONYM:
    return "synonym";
  case K::SYNONYM_OF:
    return "_synonym_of";
  case K::AT:
    return "at";
  case K::AT_OF:
    return "_at_of";
  case K::DESTRUCTOR:
    return "destructor";
  case K::DESTRUCTOR_OF:
    return "_destructor_of";
  case K::DESTROY:
    return "destroy";
  case K::DESTROY_OF:
    return "_destroy_of";
  case K::PEEKER:
    return "peeker";
  case K::PEEKER_OF:
    return "_peeker_of";
  case K::PEEK:
    return "peek";
  case K::PEEK_OF:
    return "_peek_of";
  case K::CONSUMER:
    return "consumer";
  case K::CONSUMER_OF:
    return "_consumer_of";
  case K::CONSUME:
    return "consume";
  case K::CONSUME_OF:
    return "_consume_of";
  case K::PROBER:
    return "prober";
  case K::PROBER_OF:
    return "_prober_of";
  case K::PROBE:
    return "probe";
  case K::PROBE_OF:
    return "_probe_of";
  case K::ITERATOR:
    return "iterator";
  case K::ITERATOR_OF:
    return "_iterator_of";
  case K::ITERATE:
    return "iterate";
  case K::ITERATE_OF:
    return "_iterate_of";
  case K::UNDERLYING_VALUE:
    return "underlying_value";
  case K::UNDERLYING_VALUE_OF:
    return "_underlying_value_of";
  case K::UNDERLYING_TYPE:
    return "underlying_type";
  case K::UNDERLYING_TYPE_OF:
    return "_underlying_type_of";
  case K::THROW:
    return "throw";
  case K::THROW_OF:
    return "_throw_of";
  case K::PASS:
    return "pass";
  case K::PASS_OF:
    return "_pass_of";
  case K::REFLECT:
    return "reflect";
  case K::REFLECT_OF:
    return "_reflect_of";
  case K::EAGER_OF:
    return "_eager_of";
  case K::OVERLOAD_OF:
    return "_overload_of";
  case K::POLYMORPH:
    return "_polymorph";
  case K::POLYMORPH_OF:
    return "_polymorph_of";
  case K::SCOPE_WITH_UID:
    return "_scope_with_uid";
  case K::SCOPE_WITH_UID_OF:
    return "_scope_with_uid_of";
  case K::SYNONYM_WITH_UID:
    return "_synonym_with_uid";
  case K::SYNONYM_WITH_UID_OF:
    return "_synonym_with_uid_of";
  case K::PARAMETER_RANGE:
    return "parameter_range";
  case K::PARAMETER_RANGE_OF:
    return "_parameter_range_of";
  case K::NEXT_AFTER:
    return "next_after";
  case K::NEXT_AFTER_OF:
    return "_next_after_of";
  case K::OVERLOAD_RANGE:
    return "overload_range";
  case K::OVERLOAD_RANGE_OF:
    return "_overload_range_of";
  case K::SPECIALIZATION_RANGE:
    return "specialization_range";
  case K::SPECIALIZATION_RANGE_OF:
    return "_specialization_range_of";
  case K::TEMPLATE_OF:
    return "_template_of";
  case K::TEMPLATE_RANGE:
    return "template_range";
  case K::TEMPLATE_RANGE_OF:
    return "_template_range_of";
  case K::CONSTRUCTOR_RANGE:
    return "constructor_range";
  case K::CONSTRUCTOR_RANGE_OF:
    return "_constructor_range_of";
  case K::RESOLVE_TEMPLATE:
    return "resolve_template";
  case K::RESOLVE_TEMPLATE_OF:
    return "_resolve_template_of";
  case K::RESOLVE_PROC:
    return "resolve_proc";
  case K::RESOLVE_PROC_OF:
    return "_resolve_proc_of";
  case K::RESOLVE_ADAPTER:
    return "resolve_adapter";
  case K::RESOLVE_ADAPTER_OF:
    return "_resolve_adapter_of";

  // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    return "ANY";
  case K::TYPE_CONCEPT:
    return "TYPE";
  case K::COMTIME_CONCEPT:
    return "COMTIME";
  case K::RUNTIME_CONCEPT:
    return "RUNTIME";
  case K::ANYTIME_CONCEPT:
    return "ANYTIME";
  case K::ITERATOR_CONCEPT:
    return "ITERATOR";
  case K::ROUTE_CONCEPT:
    return "ROUTE";
  case K::FIGURATIVE_CONCEPT:
    return "FIGURATIVE";
  case K::REFLECTION_CONCEPT:
    return "REFLECTION";
  case K::PRIMITIVE_CONCEPT:
    return "PRIMITIVE";
  case K::FITTING_PRIMITIVE_CONCEPT:
    return "FITTING_PRIMITIVE";
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    return "PLATFORM_PRIMITIVE";
  case K::STANDARD_PRIMITIVE_CONCEPT:
    return "STANDARD_PRIMITIVE";
  case K::SCALED_PRIMITIVE_CONCEPT:
    return "SCALED_PRIMITIVE";
  case K::SIGNED_CONCEPT:
    return "SIGNED";
  case K::UNSIGNED_CONCEPT:
    return "UNSIGNED";
  case K::INT_CONCEPT:
    return "INT";
  case K::EXACT_INT_CONCEPT:
    return "EXACT_INT";
  case K::FAST_INT_CONCEPT:
    return "FAST_INT";
  case K::LEAST_INT_CONCEPT:
    return "LEAST_INT";
  case K::FLOAT_CONCEPT:
    return "FLOAT";
  case K::BINARY_CONCEPT:
    return "BINARY";
  case K::BFLOAT_CONCEPT:
    return "BFLOAT";
  case K::CONCEPT_CONCEPT:
    return "CONCEPT";
  case K::SUBSYMBOL_CONCEPT:
    return "SUBSYMBOL";
  case K::ARRAY_CONCEPT:
    return "ARRAY";
  case K::REF_CONCEPT:
    return "REF";
  case K::PTR_CONCEPT:
    return "PTR";
  case K::SLICE_CONCEPT:
    return "SLICE";
  case K::SPLIT_CONCEPT:
    return "SPLIT";
  case K::MODULE_CONCEPT:
    return "MODULE";
  case K::IMPORT_CONCEPT:
    return "IMPORT";
  case K::PORTAL_CONCEPT:
    return "PORTAL";
  case K::REALIZATION_CONCEPT:
    return "REALIZATION";
  case K::CONFORMITY_CONCEPT:
    return "CONFORMITY";
  case K::ADAPTION_CONCEPT:
    return "ADAPTION";
  case K::TRIP_CONCEPT:
    return "TRIP";
  case K::JUXT_CONCEPT:
    return "JUXT";
  case K::ARITHMETIC_SEQUENCE_CONCEPT:
    return "ARITHMETIC_SEQUENCE";
  case K::ARITHMETIC_INTERVAL_CONCEPT:
    return "ARITHMETIC_INTERVAL";
  case K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return "INFINITE_ARITHMETIC_SEQUENCE";
  case K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return "FINITE_ARITHMETIC_SEQUENCE";
  case K::EAGER_DECLARATION_CONCEPT:
    return "EAGER_DECLARATION";
  case K::ANCHOR_CONCEPT:
    return "ANCHOR";
  case K::ENUMERATOR_CONCEPT:
    return "ENUMERATOR";
  case K::VARIABLE_CONCEPT:
    return "VARIABLE";
  case K::EAGER_VARIABLE_CONCEPT:
    return "EAGER_VARIABLE";
  case K::POST_EAGER_VARIABLE_CONCEPT:
    return "POST_EAGER_VARIABLE";
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    return "PRE_EAGER_VARIABLE";
  case K::PARAMETER_CONCEPT:
    return "PARAMETER";
  case K::SIGNATURE_PARAMETER_CONCEPT:
    return "SIGNATURE_PARAMETER";
  case K::LAYOUT_PARAMETER_CONCEPT:
    return "LAYOUT_PARAMETER";
  case K::PARAMETER_LIST_CONCEPT:
    return "PARAMETER_LIST";
  case K::SIGNATURE_CONCEPT:
    return "SIGNATURE";
  case K::LAYOUT_CONCEPT:
    return "LAYOUT_CONCEPT";
  case K::PLACEMENT_CONCEPT:
    return "PLACEMENT";
  case K::COMPOSITION_CONCEPT:
    return "COMPOSITION";
  case K::SYNONYM_CONCEPT:
    return "SYNONYM";
  case K::SYMBOL_TABLE_CONCEPT:
    return "SYMBOL_TABLE";
  case K::NAMESPACE_CONCEPT:
    return "NAMESPACE";
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    return "EAGER_SCOPING_STATEMENT";
  case K::IF_STATEMENT_CONCEPT:
    return "IF_STATEMENT";
  case K::ELSE_IF_STATEMENT_CONCEPT:
    return "ELSE_IF_STATEMENT";
  case K::ELSE_STATEMENT_CONCEPT:
    return "ELSE_STATEMENT";
  case K::SWITCH_STATEMENT_CONCEPT:
    return "SWITCH_STATEMENT";
  case K::CASE_STATEMENT_CONCEPT:
    return "CASE_STATEMENT";
  case K::FOR_STATEMENT_CONCEPT:
    return "FOR_STATEMENT";
  case K::WHILE_STATEMENT_CONCEPT:
    return "WHILE_STATEMENT";
  case K::SCOPE_STATEMENT_CONCEPT:
    return "SCOPE_STATEMENT";
  case K::IMPLEMENTATION_CONCEPT:
    return "IMPLEMENTATION";
  case K::OVERLOAD_CONCEPT:
    return "OVERLOAD";
  case K::SPECIALIZATION_CONCEPT:
    return "SPECIALIZATION";
  case K::TEMPLATE_CONCEPT:
    return "TEMPLATE";
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    return "CLASS_IMPLEMENTATION";
  case K::CLASS_OVERLOAD_CONCEPT:
    return "CLASS_OVERLOAD";
  case K::CLASS_SPECIALIZATION_CONCEPT:
    return "CLASS_SPECIALIZATION";
  case K::CLASS_TEMPLATE_CONCEPT:
    return "CLASS_TEMPLATE";
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    return "ENUM_IMPLEMENTATION";
  case K::ENUM_OVERLOAD_CONCEPT:
    return "ENUM_OVERLOAD";
  case K::ENUM_SPECIALIZATION_CONCEPT:
    return "ENUM_SPECIALIZATION";
  case K::ENUM_TEMPLATE_CONCEPT:
    return "ENUM_TEMPLATE";
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    return "INTERFACE_IMPLEMENTATION";
  case K::INTERFACE_OVERLOAD_CONCEPT:
    return "INTERFACE_OVERLOAD";
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    return "INTERFACE_SPECIALIZATION";
  case K::INTERFACE_TEMPLATE_CONCEPT:
    return "INTERFACE_TEMPLATE";
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    return "ADAPTER_IMPLEMENTATION";
  case K::ADAPTER_OVERLOAD_CONCEPT:
    return "ADAPTER_OVERLOAD";
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    return "ADAPTER_SPECIALIZATION";
  case K::ADAPTER_TEMPLATE_CONCEPT:
    return "ADAPTER_TEMPLATE";
  case K::PROC_IMPLEMENTATION_CONCEPT:
    return "PROC_IMPLEMENTATION";
  case K::PROC_OVERLOAD_CONCEPT:
    return "PROC_OVERLOAD";
  case K::PROC_SPECIALIZATION_CONCEPT:
    return "PROC_SPECIALIZATION";
  case K::PROC_TEMPLATE_CONCEPT:
    return "PROC_TEMPLATE";
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return "LAZY_VARIABLE_IMPLEMENTATION";
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    return "LAZY_VARIABLE_OVERLOAD";
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return "LAZY_VARIABLE_SPECIALIZATION";
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return "LAZY_VARIABLE_TEMPLATE";
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    return "ALIAS_IMPLEMENTATION";
  case K::ALIAS_OVERLOAD_CONCEPT:
    return "ALIAS_OVERLOAD";
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    return "ALIAS_SPECIALIZATION";
  case K::ALIAS_TEMPLATE_CONCEPT:
    return "ALIAS_TEMPLATE";
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    return "CONCEPT_IMPLEMENTATION";
  case K::CONCEPT_OVERLOAD_CONCEPT:
    return "CONCEPT_OVERLOAD";
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    return "CONCEPT_SPECIALIZATION";
  case K::CONCEPT_TEMPLATE_CONCEPT:
    return "CONCEPT_TEMPLATE";
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    return "VARIANT_IMPLEMENTATION";
  case K::VARIANT_OVERLOAD_CONCEPT:
    return "VARIANT_OVERLOAD";
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    return "VARIANT_SPECIALIZATION";
  case K::VARIANT_TEMPLATE_CONCEPT:
    return "VARIANT_TEMPLATE";
  case K::ATTRIBUTE_CONCEPT:
    return "ATTRIBUTE";
  case K::MODIFIER_CONCEPT:
    return "MODIFIER";
  case K::ANCHOR_MODIFIER_CONCEPT:
    return "ANCHOR_MODIFIER";
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    return "FORKED_INITIALIZATION_MODIFIER";
  case K::CONTAINER_MODIFIER_CONCEPT:
    return "CONTAINER_MODIFIER";
  case K::VISIBILITY_MODIFIER_CONCEPT:
    return "VISIBILITY_MODIFIER";
  case K::ACCESS_MODIFIER_CONCEPT:
    return "ACCESS_MODIFIER";
  case K::MUTABILITY_MODIFIER_CONCEPT:
    return "MUTABILITY_MODIFIER";
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    return "EVALUATION_TIME_MODIFIER";
  case K::DIALECT_MODIFIER_CONCEPT:
    return "DIALECT_MODIFIER";
  case K::TENURE_MODIFIER_CONCEPT:
    return "TENURE_MODIFIER";
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return "INITIALIZATION_TIME_MODIFIER";
  case K::CLOSURE_MODIFIER_CONCEPT:
    return "CLOSURE_MODIFIER";
  case K::LINKAGE_MODIFIER_CONCEPT:
    return "LINKAGE_MODIFIER";
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return "SIDE_EFFECTS_MODIFIER";
  case K::MANGLE_MODIFIER_CONCEPT:
    return "MANGLE_MODIFIER";
  case K::PACK_MODIFIER_CONCEPT:
    return "PACK_MODIFIER";
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    return "BRANCH_TREND_MODIFIER";
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return "SUPPORT_NOTICE_MODIFIER";
  case K::MOVABLE_MODIFIER_CONCEPT:
    return "MOVABLE_MODIFIER_CONCEPT";
  case K::COPYABLE_MODIFIER_CONCEPT:
    return "COPYABLE_MODIFIER_CONCEPT";
  case K::VARIADIC_MODIFIER_CONCEPT:
    return "VARIADIC_MODIFIER";
  case K::POLYADIC_MODIFIER_CONCEPT:
    return "POLYADIC_MODIFIER_CONCEPT";
  case K::OFFSET_MODIFIER_CONCEPT:
    return "OFFSET_MODIFIER";
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return "LAZY_DECLARATION_MODIFIER";
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    return "CONSTRAINT_MODIFIER";
  case K::DEDUCTION_MODIFIER_CONCEPT:
    return "DEDUCTION_MODIFIER";
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    return "VIRTUALITY_MODIFIER";
  case K::REQUIRE_MODIFIER_CONCEPT:
    return "REQUIRE_MODIFIER";
  case K::ENSURE_MODIFIER_CONCEPT:
    return "ENSURE_MODIFIER";
  case K::QUALIFIER_CONCEPT:
    return "QUALIFIER";
  case K::MUT_QUALIFIER_CONCEPT:
    return "MUT_QUALIFIER";
  case K::VOLATILE_QUALIFIER_CONCEPT:
    return "VOLATILE_QUALIFIER";
  case K::ATOMIC_QUALIFIER_CONCEPT:
    return "ATOMIC_QUALIFIER";
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT:
    return "NULL_TERMINATE_QUALIFIER";
  case K::MARGIN_QUALIFIER_CONCEPT:
    return "MARGIN_QUALIFIER";
  case K::THROWS_QUALIFIER_CONCEPT:
    return "THROWS_QUALIFIER";

  case K::LAST:
    break;

    // NOTE: don't add default case so compiler will warn if cases are missing!
  }
  RQ_UNREACHABLE();
}

enum class KeywordInfoFlags : std::uint32_t {
  NONE = 0,
  NORMATIVE = rq::getBit(1),
  DESCRIPTIVE = rq::getBit(2),
  GENERATED = rq::getBit(3),
  CONVERGING = rq::getBit(4),
  LITERAL = rq::getBit(5),
  INTERNAL = rq::getBit(6),
  STARTING_CHAINLINK = rq::getBit(7),
  CONTINUING_CHAINLINK = rq::getBit(8),
  FINISHING_CHAINLINK = rq::getBit(9),
  IF_CHAINLINK = rq::getBit(10),
  SWITCH_CHAINLINK = rq::getBit(11),
  MATCH_CHAINLINK = rq::getBit(12),
  TRY_CHAINLINK = rq::getBit(13),
  // TOP
  STATEMENT = rq::getBit(14),
  RVALUE = rq::getBit(15),
  LVALUE = rq::getBit(16),
  RAILCAR = rq::getBit(17),
  ARGUMENT = rq::getBit(18),
  PARAMETER = rq::getBit(19),
  TUPLE_ELEMENT = rq::getBit(20),
  BINDING = rq::getBit(21),
  NAME = rq::getBit(22),
  PATH = rq::getBit(23),
  ROUTE = rq::getBit(24),
  PORTAL = rq::getBit(25),
  ASCRIPTION = rq::getBit(26),
  MODIFIER = rq::getBit(27),
  QUALIFIER = rq::getBit(28),
  ARITHMETIC_SEQUENCE_STEP = rq::getBit(29),
  ARITHMETIC_SEQUENCE_CONDITION = rq::getBit(30),
  RAW_LITERAL_TEXT = rq::getBit(31),
  ALL_SITUATIONS = STATEMENT | RVALUE | LVALUE | RAILCAR | ARGUMENT |
                   PARAMETER | BINDING | NAME | PATH | ROUTE | PORTAL |
                   ASCRIPTION | MODIFIER | QUALIFIER |
                   ARITHMETIC_SEQUENCE_STEP | ARITHMETIC_SEQUENCE_CONDITION,
  ALL_CHAINLINKS = STARTING_CHAINLINK | CONTINUING_CHAINLINK |
                   FINISHING_CHAINLINK | IF_CHAINLINK | SWITCH_CHAINLINK |
                   MATCH_CHAINLINK | TRY_CHAINLINK
};

RQ_DEFINE_FLAGS(rq::KeywordInfoFlags);

[[nodiscard]] inline rq::KeywordInfoFlags getInfoFlags(rq::Keyword keyword) {
  using namespace rq;
  using K = Keyword;
  using KIF = KeywordInfoFlags;
  switch (keyword) {
  case K::NONE:
    return KIF::NONE;

  // LITERALS
  case K::INTEGER_LITERAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RAW_LITERAL_TEXT | KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::FLOAT_LITERAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RAW_LITERAL_TEXT | KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::STRING_LITERAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RAW_LITERAL_TEXT | KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CODEUNIT_LITERAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RAW_LITERAL_TEXT | KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::IDENTIFIER_LITERAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RAW_LITERAL_TEXT | KIF::INTERNAL | KIF::RVALUE | KIF::LVALUE |
           KIF::RAILCAR | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::NAME |
           KIF::PATH | KIF::STATEMENT | KIF::ROUTE | KIF::PORTAL;
  case K::DECLARATION_LITERAL:
    return KIF::GENERATED | KIF::LITERAL | KIF::STATEMENT;
  case K::SEMANTIC_LITERAL:
    return KIF::GENERATED | KIF::LITERAL | KIF::INTERNAL | KIF::STATEMENT |
           KIF::ARGUMENT | KIF::PARAMETER | KIF::LVALUE | KIF::RVALUE |
           KIF::TUPLE_ELEMENT;

  // ERRORS
  case K::ERROR:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NONE;

  // SITUATIONAL
  case K::UNSITUATED_PARENTHESIS_GROUP:
    // NOTE: not allowed in STATEMENT, PARAMETER, and ROUTE situations so that
    // modifiers do not get confused with _call.
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::RAILCAR | KIF::LVALUE |
           KIF::NAME | KIF::PATH | KIF::ARITHMETIC_SEQUENCE_STEP |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::UNSITUATED_EQUAL_OPERATOR:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT | KIF::ARGUMENT |
           KIF::PARAMETER | KIF::TUPLE_ELEMENT | KIF::PORTAL;
  case K::UNSITUATED_ASCRIBE_MODIFIER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT | KIF::RVALUE |
           KIF::PARAMETER | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::BINDING |
           KIF::ASCRIPTION | KIF::ROUTE | KIF::PORTAL | KIF::ALL_CHAINLINKS;
  case K::UNSITUATED_ASCRIBE_QUALIFIER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT | KIF::RAILCAR | KIF::ASCRIPTION;
  case K::UNSITUATED_TRAIN:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING |
           KIF::STATEMENT | KIF::RVALUE | KIF::LVALUE | KIF::RAILCAR |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::ARITHMETIC_SEQUENCE_STEP |
           KIF::ARITHMETIC_SEQUENCE_CONDITION | KIF::PATH | KIF::NAME |
           KIF::ROUTE | KIF::PORTAL;

  // LOGICAL
  case K::LOGICAL_AND:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LOGICAL_OR:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LOGICAL_COMPLEMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;

  // COMPARISON
  case K::GREATER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::GREATER_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LESS:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LESS_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NOT_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // APPLY
  case K::EXTEND:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::LVALUE |
           KIF::ARGUMENT | KIF::STATEMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_EXTENSION:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_CONFORMITY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_REALIZATION:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_ADAPTION:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINDING:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LVALUE | KIF::RVALUE |
           KIF::PARAMETER | KIF::ARGUMENT | KIF::BINDING | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::UPBINDING:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LVALUE;
  case K::ASCRIBE_QUALIFIER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT | KIF::RAILCAR | KIF::ASCRIPTION;
  case K::ASCRIBE_MODIFIER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT | KIF::PARAMETER |
           KIF::BINDING | KIF::ASCRIPTION | KIF::PORTAL | KIF::ALL_CHAINLINKS;
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::AS_IDENTIFIER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR |
           KIF::ASCRIPTION;
  case K::AS_IDENTIFIER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NAME | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::PATH |
           KIF::ROUTE | KIF::PORTAL;

  // JUXTAPOSITIONAL
  case K::CONCATENATE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_JUXT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_JUXT_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::JUXT_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR |
           KIF::ASCRIPTION;
  case K::JUXT_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NAME | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::PATH |
           KIF::ROUTE | KIF::PORTAL;
  case K::INSTANTIATE_TRIP:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TRIP_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR |
           KIF::ASCRIPTION;
  case K::TRIP_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NAME | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::PATH |
           KIF::ROUTE | KIF::PORTAL;

  // ARITHMETIC
  case K::ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DIVIDE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MODULUS:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WRAPPING_ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WRAPPING_SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WRAPPING_MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SATURATING_ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SATURATING_SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SATURATING_MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NEGATE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;

  // CASTS
  case K::AS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::AS_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::OF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::OF_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CAST:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::CAST_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::BITWISE_CAST:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::BITWISE_CAST_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SIGNATURE_CAST:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SIGNATURE_CAST_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;

  // BITWISE
  case K::BITWISE_OR:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BITWISE_AND:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BITWISE_XOR:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::CONVERGING | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BITWISE_COMPLEMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::BITWISE_SHIFT_LEFT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::BITWISE_SHIFT_RIGHT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::BITWISE_ROTATE_LEFT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BITWISE_ROTATE_RIGHT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // MEMORY
  case K::ASSIGN:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::INDETERMINATE_ASSIGN:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::SPLIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LVALUE;
  case K::RVALUE_LABEL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE;
  case K::POLYADIC_PARAMETER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::PARAMETER;
  case K::CONTENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::CONTENT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::LVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PTR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PTR_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SLICE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SLICE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::PROC_PTR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PROC_PTR_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::REF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::REF_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::DATA_PTR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::DATA_PTR_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::MOVE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::MOVE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::TAKE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::TAKE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::TO:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::TO_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CALL:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EMPLACE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::EMPLACE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INVOKE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::INVOKE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::COMPOSE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::COMPOSE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::DECOMPOSE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::DECOMPOSE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::ADAPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::ADAPT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::INIT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::STATEMENT;
  case K::INPLACE_DESTROY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::INPLACE_DESTROY_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::INPLACE_INIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::INPLACE_INIT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;

  // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::INTERNAL | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_ARRAY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_REF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_PTR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_SLICE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_SPLIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_GENERIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::PARAMETER;
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::PARAMETER;
  case K::LOCKED_PARAMETERS_BEGIN:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::PARAMETER;

  // BRACES
  case K::INSTANTIATE_TUPLE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NAMED_ELEMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_LAYOUT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SPECIALIZE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT | KIF::RAILCAR;

  // PROCS
  case K::NAMED_ARGUMENT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARGUMENT;
  case K::INSTANTIATE_SIGNATURE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_PLACEMENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_COMPOSITION:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INSTANTIATE_PARAMETER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DEFAULT_VALUE_PARAMETER:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::PARAMETER;
  case K::PROC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::IMPLEMENT_PROC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::USE_PROC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::CONSTRUCTOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::LAYOUT_CONSTRUCTOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::RAILCAR;

  // CONTROL FLOW
  case K::RETURN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;

  // DECLARED TYPES
  case K::CLASS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::ENUM:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::INTERFACE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::ADAPTER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::VARIANT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;

  // VALUES
  case K::ARRAY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TRUE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FALSE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CALLSITE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE;

  // BUILTIN TYPES
  case K::SEQUENCE_CONDITION_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SEQUENCE_STEP_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTEGER_LITERAL_TYPE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::FLOAT_LITERAL_TYPE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::STRING_LITERAL_TYPE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CODEUNIT_LITERAL_TYPE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::UNKNOWN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INFERENCE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NAME | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT;
  case K::EXPRESSION:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EXPRESSION_RANGE_TYPE:
  case K::SYMBOL_RANGE_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VOID:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NO_RETURN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BOOL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::HALF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SINGLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DOUBLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::QUADRUPLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINARY16:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINARY32:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINARY64:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINARY128:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BFLOAT16:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FSINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FUINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LSINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LUINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SSIZE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::USIZE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SINDEX:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UINDEX:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CHAR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ASCII:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UTF8:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FIRST_VARIADIC_ARGUMENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NEXT_VARIADIC_ARGUMENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::VARIADIC_ARGUMENTS_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // SCOPES
  case K::IF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT |
           KIF::STARTING_CHAINLINK | KIF::IF_CHAINLINK;
  case K::ELSE_IF:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT |
           KIF::CONTINUING_CHAINLINK | KIF::FINISHING_CHAINLINK |
           KIF::IF_CHAINLINK;
  case K::ELSE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT |
           KIF::FINISHING_CHAINLINK | KIF::IF_CHAINLINK | KIF::MATCH_CHAINLINK |
           KIF::SWITCH_CHAINLINK | KIF::TRY_CHAINLINK;
  case K::SWITCH:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STARTING_CHAINLINK |
           KIF::SWITCH_CHAINLINK;
  case K::CASE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::CONTINUING_CHAINLINK |
           KIF::FINISHING_CHAINLINK | KIF::SWITCH_CHAINLINK;
  case K::MATCH:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::STARTING_CHAINLINK | KIF::MATCH_CHAINLINK;
  case K::ARM:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::CONTINUING_CHAINLINK | KIF::FINISHING_CHAINLINK |
           KIF::MATCH_CHAINLINK;
  case K::TRY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::STARTING_CHAINLINK | KIF::TRY_CHAINLINK;
  case K::CATCH:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::CONTINUING_CHAINLINK | KIF::FINISHING_CHAINLINK |
           KIF::TRY_CHAINLINK;
  case K::FOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT |
           KIF::STARTING_CHAINLINK | KIF::IF_CHAINLINK;
  case K::WHILE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT |
           KIF::STARTING_CHAINLINK | KIF::IF_CHAINLINK;
  case K::SCOPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT;
  case K::IDENTIFIED_IF:
    return KIF::GENERATED | KIF::STATEMENT | KIF::STARTING_CHAINLINK |
           KIF::IF_CHAINLINK;
  case K::IDENTIFIED_ELSE_IF:
    return KIF::GENERATED | KIF::STATEMENT | KIF::CONTINUING_CHAINLINK |
           KIF::FINISHING_CHAINLINK | KIF::IF_CHAINLINK;
  case K::IDENTIFIED_ELSE:
    return KIF::GENERATED | KIF::STATEMENT | KIF::FINISHING_CHAINLINK |
           KIF::IF_CHAINLINK | KIF::MATCH_CHAINLINK | KIF::SWITCH_CHAINLINK |
           KIF::TRY_CHAINLINK;
  case K::IDENTIFIED_SWITCH:
    return KIF::GENERATED | KIF::STARTING_CHAINLINK | KIF::SWITCH_CHAINLINK;
  case K::IDENTIFIED_CASE:
    return KIF::GENERATED | KIF::CONTINUING_CHAINLINK |
           KIF::FINISHING_CHAINLINK | KIF::SWITCH_CHAINLINK;
  case K::IDENTIFIED_FOR:
    [[fallthrough]];
  case K::IDENTIFIED_WHILE:
    return KIF::GENERATED | KIF::STATEMENT | KIF::STARTING_CHAINLINK |
           KIF::IF_CHAINLINK;
  case K::IDENTIFIED_SCOPE:
    return KIF::GENERATED | KIF::STATEMENT;
  case K::FOLD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::STATEMENT;
  case K::IDENTIFIED_FOLD:
    return KIF::GENERATED | KIF::STATEMENT;
  case K::CHECK_GLOBAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CHECK_FRAME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VALIDATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BREAK:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::BREAK_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::CONTINUE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::CONTINUE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;

  // RANGES
  case K::INSTANTIATE_SEQUENCE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_FOREVER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_LESS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_LESS_EQUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_GREATER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_GREATER_EQUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_EQUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILST_NOT_EQUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_NOTHING:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_ADD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_SUBTRACT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_MULTIPLY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_DIVIDE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_MODULUS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_WRAPPING_ADD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_WRAPPING_SUBTRACT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_WRAPPING_MULTIPLY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_SATURATING_ADD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_SATURATING_SUBTRACT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DO_SATURATING_MULTIPLY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ARITHMETIC_SEQUENCE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_CONDITION_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_CONDITION_NOT_EQUAL:
    return KIF::DESCRIPTIVE | KIF::GENERATED |
           KIF::ARITHMETIC_SEQUENCE_CONDITION;
  case K::ARITHMETIC_SEQUENCE_STEP_ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_DIVIDE:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_MODULUS:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_ADD:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_SUBTRACT:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_MULTIPLY:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARITHMETIC_SEQUENCE_STEP;

  // ENTITY GRAPH
  case K::IMPORT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR |
           KIF::STATEMENT;
  case K::IMPORT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NAMESPACE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::ARGUMENT | KIF::RVALUE | KIF::TUPLE_ELEMENT;
  case K::C:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::ARGUMENT |
           KIF::RVALUE | KIF::TUPLE_ELEMENT;

  // HINTS
  case K::DEV_PRINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::DEBUG_BREAK:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::ABORT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::ASSERT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::UNREACHABLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::ASSUME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;

  // MODIFIERS
  case K::NO_MODIFIER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ANCHOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INITS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::RESIDENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FLANK:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TRANSPARENT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::OPAQUE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PRIVATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PUBLIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTERNAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EXPORT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MUTABLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PARTIALLY_MUTABLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONSTANT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EAGER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::RAILCAR;
  case K::LAZY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PRE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::POST:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ALIAS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUMERATOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::RUNTIME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::COMTIME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ANYTIME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PRESET:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SINGLETON:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CAPTURE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LINKED:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INLINE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PURE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::IMPURE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::STANDARD_MANGLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MANGLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PAD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PACK:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EQUIVOCAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LIKELY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UNLIKELY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SUPPORTED:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DEPRECIATED:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EXPERIMENTAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MOVEABLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::COPYABLE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INVARIADIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIADIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::POLYADIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BEST_LOCATION:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LOCATION:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TEMPLATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::RAILCAR;
  case K::OVERLOAD:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::RAILCAR;
  case K::CONSTRAINT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MANUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::AUTO:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DIRECT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VIRTUAL:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::REQUIRE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENSURE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::MODIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // QUALIFIERS
  case K::NO_MUT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MUT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PARTIAL_MUT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_VOLATILE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VOLATILE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_ATOMIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ATOMIC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_NULL_TERMINATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NULL_TERMINATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_MARGIN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MARGIN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_THROWS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::THROWS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NO_UNINIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UNINIT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::QUALIFIER |
           KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  // REFLECTIONS
  case K::MODULE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::RAILCAR;
  case K::MODULE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::LVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MEMBER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::LVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BAKE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::BAKE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::TUPLE_ELEMENT;
  case K::IGNORE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::IGNORE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT;
  case K::BYTE_SIZE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::BYTE_SIZE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::BIT_DEPTH:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::BIT_DEPTH_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::ELEMENT_COUNT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::ELEMENT_COUNT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SNIPPET:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SNIPPET_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NAME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::NAME_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::LINE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::LINE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::COLUMN:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::COLUMN_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::IS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::IS_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::HOLDS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::HOLDS_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR;
  case K::TYPE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::HAS_MEMBER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::HAS_MEMBER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::HAS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::HAS_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::GET:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::GET_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SIGNATURE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SIGNATURE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SYNONYM:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SYNONYM_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::AT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::AT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::LVALUE |
           KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DESTRUCTOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR | KIF::STATEMENT;
  case K::DESTRUCTOR_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::DESTROY:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::DESTROY_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::PEEKER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR | KIF::STATEMENT;
  case K::PEEKER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::PEEK:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PEEK_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::CONSUMER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR | KIF::STATEMENT;
  case K::CONSUMER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CONSUME:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::CONSUME_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::PROBER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR | KIF::STATEMENT;
  case K::PROBER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::PROBE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PROBE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::ITERATOR:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE |
           KIF::ARGUMENT | KIF::RAILCAR | KIF::STATEMENT;
  case K::ITERATOR_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::ITERATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::ITERATE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::STATEMENT |
           KIF::TUPLE_ELEMENT;
  case K::UNDERLYING_VALUE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::UNDERLYING_VALUE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::UNDERLYING_TYPE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::UNDERLYING_TYPE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::THROW:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::THROW_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT | KIF::STATEMENT;
  case K::PASS:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PASS_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT | KIF::STATEMENT;
  case K::REFLECT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::REFLECT_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::EAGER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::NAME | KIF::RVALUE |
           KIF::LVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT | KIF::PATH |
           KIF::ROUTE | KIF::PORTAL;
  case K::OVERLOAD_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::POLYMORPH:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::POLYMORPH_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SCOPE_WITH_UID:
    return KIF::GENERATED | KIF::RAILCAR;
  case K::SCOPE_WITH_UID_OF:
    return KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SYNONYM_WITH_UID:
    return KIF::GENERATED | KIF::RAILCAR;
  case K::SYNONYM_WITH_UID_OF:
    return KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PARAMETER_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::PARAMETER_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::NEXT_AFTER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::NEXT_AFTER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::OVERLOAD_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::OVERLOAD_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::SPECIALIZATION_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::SPECIALIZATION_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::TEMPLATE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::TEMPLATE_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::TEMPLATE_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::CONSTRUCTOR_RANGE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::CONSTRUCTOR_RANGE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::RESOLVE_TEMPLATE:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::RESOLVE_TEMPLATE_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::RESOLVE_PROC:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::RESOLVE_PROC_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;
  case K::RESOLVE_ADAPTER:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RAILCAR;
  case K::RESOLVE_ADAPTER_OF:
    return KIF::DESCRIPTIVE | KIF::GENERATED | KIF::RVALUE | KIF::ARGUMENT |
           KIF::TUPLE_ELEMENT;

  case K::ANY_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TYPE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::COMTIME_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::RUNTIME_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ANYTIME_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ITERATOR_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ROUTE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FIGURATIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::REFLECTION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PRIMITIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FITTING_PRIMITIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::STANDARD_PRIMITIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SCALED_PRIMITIVE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SIGNED_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::UNSIGNED_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EXACT_INT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FAST_INT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LEAST_INT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FLOAT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BINARY_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BFLOAT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SUBSYMBOL_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ARRAY_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::REF_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PTR_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SLICE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SPLIT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MODULE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::IMPORT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PORTAL_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::REALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONFORMITY_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ADAPTION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TRIP_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::JUXT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ARITHMETIC_SEQUENCE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ARITHMETIC_INTERVAL_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EAGER_DECLARATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ANCHOR_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUMERATOR_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIABLE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EAGER_VARIABLE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::POST_EAGER_VARIABLE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PARAMETER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SIGNATURE_PARAMETER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAYOUT_PARAMETER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PARAMETER_LIST_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SIGNATURE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAYOUT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PLACEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::COMPOSITION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SYNONYM_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SYMBOL_TABLE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NAMESPACE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::IF_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ELSE_IF_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ELSE_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SWITCH_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CASE_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FOR_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::WHILE_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SCOPE_STATEMENT_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CLASS_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CLASS_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CLASS_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUM_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUM_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENUM_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTERFACE_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INTERFACE_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ADAPTER_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ADAPTER_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PROC_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PROC_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PROC_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PROC_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ALIAS_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ALIAS_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONCEPT_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIANT_OVERLOAD_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIANT_TEMPLATE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ATTRIBUTE_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ANCHOR_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONTAINER_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VISIBILITY_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ACCESS_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MUTABILITY_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DIALECT_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::TENURE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CLOSURE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LINKAGE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MANGLE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::PACK_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MOVABLE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::COPYABLE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VARIADIC_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::POLYADIC_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::OFFSET_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::DEDUCTION_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::REQUIRE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ENSURE_MODIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MUT_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::VOLATILE_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::ATOMIC_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::MARGIN_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;
  case K::THROWS_QUALIFIER_CONCEPT:
    return KIF::NORMATIVE | KIF::DESCRIPTIVE | KIF::GENERATED | KIF::LITERAL |
           KIF::INTERNAL | KIF::RVALUE | KIF::ARGUMENT | KIF::TUPLE_ELEMENT;

  case K::LAST:
    break;

    // NOTE: don't add default case so compiler will warn if cases are missing!
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getIsParameterMarkKeyword(rq::Keyword keyword) {
  return keyword == rq::Keyword::NONPOSITIONAL_PARAMETERS_BEGIN ||
         keyword == rq::Keyword::POSITIONAL_PARAMETERS_END ||
         keyword == rq::Keyword::LOCKED_PARAMETERS_BEGIN;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsLiteralKeyword(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::LITERAL);
}

[[nodiscard]] inline rq::Keyword
getSituatedAscribeKeyword(rq::Keyword keyword) {
  switch (keyword) {
  case rq::Keyword::UNSITUATED_ASCRIBE_MODIFIER:
    return rq::Keyword::ASCRIBE_MODIFIER;
  case rq::Keyword::UNSITUATED_ASCRIBE_QUALIFIER:
    return rq::Keyword::ASCRIBE_QUALIFIER;
  default:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsConverging(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::CONVERGING);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsNormative(rq::Keyword keyword) {
  return rq::getHasAll(rq::getInfoFlags(keyword),
                       rq::KeywordInfoFlags::NORMATIVE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsDescriptive(rq::Keyword keyword) {
  return rq::getHasAll(rq::getInfoFlags(keyword),
                       rq::KeywordInfoFlags::DESCRIPTIVE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsGenerated(rq::Keyword keyword) {
  return rq::getHasAll(rq::getInfoFlags(keyword),
                       rq::KeywordInfoFlags::GENERATED);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsInternal(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::INTERNAL);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsNumericLiteral(rq::Keyword keyword) {
  return keyword == rq::Keyword::INTEGER_LITERAL ||
         keyword == rq::Keyword::FLOAT_LITERAL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeChainLink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasSome(flags, rq::KeywordInfoFlags::STARTING_CHAINLINK |
                                   rq::KeywordInfoFlags::CONTINUING_CHAINLINK |
                                   rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingChainLink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingChainLink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingChainLink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsQualifier(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::QUALIFIER);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsModifier(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::MODIFIER);
}

enum class Situation : std::uint_fast8_t {
  NONE,
  STATEMENT,
  LVALUE,
  RVALUE,
  RAILCAR,
  ARGUMENT,
  PARAMETER,
  TUPLE_ELEMENT,
  BINDING,
  NAME,
  PATH,
  ROUTE,
  PORTAL,
  ASCRIPTION,
  ARITHMETIC_SEQUENCE_STAGE,
  STARTING_CHAINLINK,
  CONTINUING_CHAINLINK,
  FINISHING_CHAINLINK,
  IF_CHAINLINK,
  SWITCH_CHAINLINK,
  MATCH_CHAINLINK,
  TRY_CHAINLINK,
  STARTING_IF_CHAINLINK,
  CONTINUING_IF_CHAINLINK,
  FINISHING_IF_CHAINLINK,
  STARTING_SWITCH_CHAINLINK,
  CONTINUING_SWITCH_CHAINLINK,
  FINISHING_SWITCH_CHAINLINK,
  STARTING_MATCH_CHAINLINK,
  CONTINUING_MATCH_CHAINLINK,
  FINISHING_MATCH_CHAINLINK,
  STARTING_TRY_CHAINLINK,
  CONTINUING_TRY_CHAINLINK,
  FINISHING_TRY_CHAINLINK
};

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
getDescription(rq::Situation situation) {
  using namespace rq;
  using S = Situation;
  switch (situation) {
  case S::NONE:
    return "no expression";
  case S::STATEMENT:
    return "statement";
  case S::LVALUE:
    return "lvalue expression";
  case S::RVALUE:
    return "rvalue expression";
  case S::RAILCAR:
    return "railcar expression";
  case S::ARGUMENT:
    return "argument expression";
  case S::PARAMETER:
    return "parameter expression";
  case S::TUPLE_ELEMENT:
    return "tuple element expression";
  case S::BINDING:
    return "binding expression";
  case S::NAME:
    return "name expression";
  case S::PATH:
    return "path expression";
  case S::ROUTE:
    return "route expression";
  case S::PORTAL:
    return "portal expression";
  case S::ASCRIPTION:
    return "ascription expression";
  case S::ARITHMETIC_SEQUENCE_STAGE:
    return "sequence stage expression";
  case S::STARTING_CHAINLINK:
    return "starting chainlink";
  case S::CONTINUING_CHAINLINK:
    return "continuing chainlink";
  case S::FINISHING_CHAINLINK:
    return "finishing chainlink";
  case S::IF_CHAINLINK:
    return "if chainlink";
  case S::SWITCH_CHAINLINK:
    return "switch chainlink";
  case S::MATCH_CHAINLINK:
    return "match chainlink";
  case S::TRY_CHAINLINK:
    return "try chainlink";
  case S::STARTING_IF_CHAINLINK:
    return "starting if chainlink";
  case S::CONTINUING_IF_CHAINLINK:
    return "continuing if chainlink";
  case S::FINISHING_IF_CHAINLINK:
    return "finishing if chainlink";
  case S::STARTING_SWITCH_CHAINLINK:
    return "starting swtich chainlink";
  case S::CONTINUING_SWITCH_CHAINLINK:
    return "continuing switch chainlink";
  case S::FINISHING_SWITCH_CHAINLINK:
    return "finishing switch chainlink";
  case S::STARTING_MATCH_CHAINLINK:
    return "starting match chainlink";
  case S::CONTINUING_MATCH_CHAINLINK:
    return "continuing match chainlink";
  case S::FINISHING_MATCH_CHAINLINK:
    return "finishing match chainlink";
  case S::STARTING_TRY_CHAINLINK:
    return "starting try chainlink";
  case S::CONTINUING_TRY_CHAINLINK:
    return "continuing try chainlink";
  case S::FINISHING_TRY_CHAINLINK:
    return "finishing try chainlink";
  }
  return "error expression";
}

[[nodiscard]] inline rq::Keyword getUniversalized(rq::Keyword keyword) {
  using namespace rq;
  using K = Keyword;
  switch (keyword) {
  case K::REF:
    return K::REF_OF;
  case K::AS_IDENTIFIER:
    return K::AS_IDENTIFIER_OF;
  case K::JUXT_RANGE:
    return K::JUXT_RANGE_OF;
  case K::TRIP_RANGE:
    return K::TRIP_RANGE_OF;
  case K::AS:
    return K::AS_OF;
  case K::OF:
    return K::OF_OF;
  case K::CAST:
    return K::CAST_OF;
  case K::BITWISE_CAST:
    return K::BITWISE_CAST_OF;
  case K::SIGNATURE_CAST:
    return K::SIGNATURE_CAST_OF;
  case K::CONTENT:
    return K::CONTENT_OF;
  case K::PTR:
    return K::PTR_OF;
  case K::PROC_PTR:
    return K::PROC_PTR_OF;
  case K::DATA_PTR:
    return K::DATA_PTR_OF;
  case K::MOVE:
    return K::MOVE_OF;
  case K::TAKE:
    return K::TAKE_OF;
  case K::TO:
    return K::TO_OF;
  case K::EMPLACE:
    return K::EMPLACE_OF;
  case K::INVOKE:
    return K::INVOKE_OF;
  case K::COMPOSE:
    return K::COMPOSE_OF;
  case K::DECOMPOSE:
    return K::DECOMPOSE_OF;
  case K::ADAPT:
    return K::ADAPT_OF;
  case K::INIT:
    return K::INIT_OF;
  case K::INPLACE_DESTROY:
    return K::INPLACE_DESTROY_OF;
  case K::INPLACE_INIT:
    return K::INPLACE_INIT_OF;
  case K::FIRST_VARIADIC_ARGUMENT:
    return K::FIRST_VARIADIC_ARGUMENT_OF;
  case K::NEXT_VARIADIC_ARGUMENT:
    return K::NEXT_VARIADIC_ARGUMENT_OF;
  case K::BREAK:
    return K::BREAK_OF;
  case K::CONTINUE:
    return K::CONTINUE_OF;
  case K::MODULE:
    return K::MODULE_OF;
  case K::IMPORT:
    return K::IMPORT_OF;
  case K::BAKE:
    return K::BAKE_OF;
  case K::IGNORE:
    return K::IGNORE_OF;
  case K::BYTE_SIZE:
    return K::BYTE_SIZE_OF;
  case K::BIT_DEPTH:
    return K::BIT_DEPTH_OF;
  case K::ELEMENT_COUNT:
    return K::ELEMENT_COUNT_OF;
  case K::SNIPPET:
    return K::SNIPPET_OF;
  case K::NAME:
    return K::NAME_OF;
  case K::LINE:
    return K::LINE_OF;
  case K::COLUMN:
    return K::COLUMN_OF;
  case K::IS:
    return K::IS_OF;
  case K::HOLDS:
    return K::HOLDS_OF;
  case K::TYPE:
    return K::TYPE_OF;
  case K::HAS_MEMBER:
    return K::HAS_MEMBER_OF;
  case K::HAS:
    return K::HAS_OF;
  case K::GET:
    return K::GET_OF;
  case K::SIGNATURE:
    return K::SIGNATURE_OF;
  case K::SYNONYM:
    return K::SYNONYM_OF;
  case K::AT:
    return K::AT_OF;
  case K::DESTRUCTOR:
    return K::DESTRUCTOR_OF;
  case K::DESTROY:
    return K::DESTROY_OF;
  case K::PEEKER:
    return K::PEEKER_OF;
  case K::PEEK:
    return K::PEEK_OF;
  case K::CONSUMER:
    return K::CONSUMER_OF;
  case K::CONSUME:
    return K::CONSUME_OF;
  case K::PROBER:
    return K::PROBER_OF;
  case K::PROBE:
    return K::PROBE_OF;
  case K::ITERATOR:
    return K::ITERATOR_OF;
  case K::ITERATE:
    return K::ITERATE_OF;
  case K::UNDERLYING_VALUE:
    return K::UNDERLYING_VALUE_OF;
  case K::UNDERLYING_TYPE:
    return K::UNDERLYING_TYPE_OF;
  case K::THROW:
    return K::THROW_OF;
  case K::PASS:
    return K::PASS_OF;
  case K::REFLECT:
    return K::REFLECT_OF;
  case K::EAGER:
    return K::EAGER_OF;
  case K::OVERLOAD:
    return K::OVERLOAD_OF;
  case K::POLYMORPH:
    return K::POLYMORPH_OF;
  case K::SCOPE_WITH_UID:
    return K::SCOPE_WITH_UID_OF;
  case K::SYNONYM_WITH_UID:
    return K::SYNONYM_WITH_UID_OF;
  case K::PARAMETER_RANGE:
    return K::PARAMETER_RANGE_OF;
  case K::NEXT_AFTER:
    return K::NEXT_AFTER_OF;
  case K::OVERLOAD_RANGE:
    return K::OVERLOAD_RANGE_OF;
  case K::SPECIALIZATION_RANGE:
    return K::SPECIALIZATION_RANGE_OF;
  case K::TEMPLATE:
    return K::TEMPLATE_OF;
  case K::TEMPLATE_RANGE:
    return K::TEMPLATE_RANGE_OF;
  case K::CONSTRUCTOR_RANGE:
    return K::CONSTRUCTOR_RANGE_OF;
  case K::RESOLVE_TEMPLATE:
    return K::RESOLVE_TEMPLATE_OF;
  case K::RESOLVE_PROC:
    return K::RESOLVE_PROC_OF;
  case K::RESOLVE_ADAPTER:
    return K::RESOLVE_ADAPTER_OF;
  default:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getIsNone(rq::Keyword keyword) {
  return keyword == rq::Keyword::NONE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStatement(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::STATEMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeLvalue(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::LVALUE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRvalue(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::RVALUE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRailcar(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::RAILCAR);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeArgument(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::ARGUMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeParameter(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::PARAMETER);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeTupleElement(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::TUPLE_ELEMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeBinding(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::BINDING);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeName(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::NAME);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBePath(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::PATH);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRoute(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::ROUTE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBePortal(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::PORTAL);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeAscription(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::ASCRIPTION);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeArithmeticSequenceStage(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasSome(flags,
                        rq::KeywordInfoFlags::ARITHMETIC_SEQUENCE_CONDITION |
                            rq::KeywordInfoFlags::ARITHMETIC_SEQUENCE_STEP);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeWhilst(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags,
                       rq::KeywordInfoFlags::ARITHMETIC_SEQUENCE_CONDITION);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeDo(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::ARITHMETIC_SEQUENCE_STEP);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeIfChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::IF_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeSwitchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::SWITCH_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeMatchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::MATCH_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeTryChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::TRY_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingIfChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::IF_CHAINLINK |
                                  rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingIfChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::IF_CHAINLINK |
                                  rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingIfChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::IF_CHAINLINK |
                                  rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingSwitchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::SWITCH_CHAINLINK |
                                  rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingSwitchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::SWITCH_CHAINLINK |
                                  rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingSwitchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::SWITCH_CHAINLINK |
                                  rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingMatchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::MATCH_CHAINLINK |
                                  rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingMatchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::MATCH_CHAINLINK |
                                  rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingMatchChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::MATCH_CHAINLINK |
                                  rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeStartingTryChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::TRY_CHAINLINK |
                                  rq::KeywordInfoFlags::STARTING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeContinuingTryChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::TRY_CHAINLINK |
                                  rq::KeywordInfoFlags::CONTINUING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getCanBeFinishingTryChainlink(rq::Keyword keyword) {
  const rq::KeywordInfoFlags flags = rq::getInfoFlags(keyword);
  return rq::getHasAll(flags, rq::KeywordInfoFlags::TRY_CHAINLINK |
                                  rq::KeywordInfoFlags::FINISHING_CHAINLINK);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getIsChainlinkKind(rq::Situation situation) {
  using S = rq::Situation;
  return situation == S::IF_CHAINLINK || situation == S::SWITCH_CHAINLINK ||
         situation == S::MATCH_CHAINLINK || situation == S::TRY_CHAINLINK;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getIsChainlinkPosition(rq::Situation situation) {
  using S = rq::Situation;
  return situation == S::STARTING_CHAINLINK ||
         situation == S::CONTINUING_CHAINLINK ||
         situation == S::FINISHING_CHAINLINK;
}

[[nodiscard]] inline bool getCanBeSituation(rq::Keyword keyword,
                                            rq::Situation situation) {
  using S = rq::Situation;
  switch (situation) {
  case S::NONE:
    return rq::getIsNone(keyword);
  case S::STATEMENT:
    return rq::getCanBeStatement(keyword);
  case S::LVALUE:
    return rq::getCanBeLvalue(keyword);
  case S::RVALUE:
    return rq::getCanBeRvalue(keyword);
  case S::RAILCAR:
    return rq::getCanBeRailcar(keyword);
  case S::ARGUMENT:
    return rq::getCanBeArgument(keyword);
  case S::PARAMETER:
    return rq::getCanBeParameter(keyword);
  case S::TUPLE_ELEMENT:
    return rq::getCanBeTupleElement(keyword);
  case S::BINDING:
    return rq::getCanBeBinding(keyword);
  case S::NAME:
    return rq::getCanBeName(keyword);
  case S::PATH:
    return rq::getCanBePath(keyword);
  case S::ROUTE:
    return rq::getCanBeRoute(keyword);
  case S::PORTAL:
    return rq::getCanBePortal(keyword);
  case S::ASCRIPTION:
    return rq::getCanBeAscription(keyword);
  case S::ARITHMETIC_SEQUENCE_STAGE:
    return rq::getCanBeArithmeticSequenceStage(keyword);
  case S::STARTING_CHAINLINK:
    return rq::getCanBeStartingChainlink(keyword);
  case S::CONTINUING_CHAINLINK:
    return rq::getCanBeContinuingChainLink(keyword);
  case S::FINISHING_CHAINLINK:
    return rq::getCanBeFinishingChainLink(keyword);
  case S::IF_CHAINLINK:
    return rq::getCanBeIfChainlink(keyword);
  case S::SWITCH_CHAINLINK:
    return rq::getCanBeSwitchChainlink(keyword);
  case S::MATCH_CHAINLINK:
    return rq::getCanBeMatchChainlink(keyword);
  case S::TRY_CHAINLINK:
    return rq::getCanBeTryChainlink(keyword);
  case S::STARTING_IF_CHAINLINK:
    return rq::getCanBeStartingIfChainlink(keyword);
  case S::CONTINUING_IF_CHAINLINK:
    return rq::getCanBeContinuingIfChainlink(keyword);
  case S::FINISHING_IF_CHAINLINK:
    return rq::getCanBeFinishingIfChainlink(keyword);
  case S::STARTING_SWITCH_CHAINLINK:
    return rq::getCanBeStartingSwitchChainlink(keyword);
  case S::CONTINUING_SWITCH_CHAINLINK:
    return rq::getCanBeContinuingSwitchChainlink(keyword);
  case S::FINISHING_SWITCH_CHAINLINK:
    return rq::getCanBeFinishingSwitchChainlink(keyword);
  case S::STARTING_MATCH_CHAINLINK:
    return rq::getCanBeStartingMatchChainlink(keyword);
  case S::CONTINUING_MATCH_CHAINLINK:
    return rq::getCanBeContinuingMatchChainlink(keyword);
  case S::FINISHING_MATCH_CHAINLINK:
    return rq::getCanBeFinishingMatchChainlink(keyword);
  case S::STARTING_TRY_CHAINLINK:
    return rq::getCanBeStartingTryChainlink(keyword);
  case S::CONTINUING_TRY_CHAINLINK:
    return rq::getCanBeContinuingTryChainlink(keyword);
  case S::FINISHING_TRY_CHAINLINK:
    return rq::getCanBeFinishingTryChainlink(keyword);
  }
  return false;
}

enum class ModifierKind : std::uint_fast8_t {
  NO_MODIFIER,
  // anchor
  ANCHOR,
  // forked_initializer
  INITS,
  // container
  RESIDENT,
  FLANK,
  // visibility
  TRANSPARENT,
  OPAQUE,
  // access
  PRIVATE,
  PUBLIC,
  INTERNAL,
  EXPORT,
  // mutability
  MUTABLE,
  PARTIALLY_MUTABLE,
  CONSTANT,
  // evaluation_time
  EAGER,
  LAZY,
  // dialect
  PRE,
  POST,
  ALIAS,
  ENUMERATOR,
  CONCEPT,
  // tenure
  RUNTIME,
  COMTIME,
  ANYTIME,
  // initialization_time
  PRESET,
  SINGLETON,
  // closure
  CAPTURE,
  // linkage
  LINKED,
  INLINE,
  // side effects
  PURE,
  IMPURE,
  // mangle
  STANDARD_MANGLE,
  MANGLE,
  // pack
  PAD,
  PACK,
  // branch_trend
  EQUIVOCAL,
  LIKELY,
  UNLIKELY,
  // support_notice
  SUPPORTED,
  DEPRECIATED,
  EXPERIMENTAL,
  // moving
  MOVEABLE,
  // copying
  COPYABLE,
  // variadic
  INVARIADIC,
  VARIADIC,
  // polyadic
  POLYADIC,
  // offset
  BEST_LOCATION,
  LOCATION,
  // declaration
  TEMPLATE,
  OVERLOAD,
  // constraint
  CONSTRAINT,
  // deduction
  MANUAL,
  AUTO,
  // virtuality
  DIRECT,
  VIRTUAL,
  // require
  REQUIRE,
  // ensure
  ENSURE,
  LAST
};

[[nodiscard]] inline llvm::StringRef getName(rq::ModifierKind modifier) {
  using namespace rq;
  using M = ModifierKind;
  switch (modifier) {
  case M::NO_MODIFIER:
    return "no_modifier";
  case M::ANCHOR:
    return "anchor";
  case M::INITS:
    return "inits";
  case M::RESIDENT:
    return "resident";
  case M::FLANK:
    return "flank";
  case M::TRANSPARENT:
    return "transparent";
  case M::OPAQUE:
    return "opaque";
  case M::PRIVATE:
    return "private";
  case M::PUBLIC:
    return "public";
  case M::INTERNAL:
    return "internal";
  case M::EXPORT:
    return "export";
  case M::MUTABLE:
    return "mutable";
  case M::PARTIALLY_MUTABLE:
    return "partially_mutable";
  case M::CONSTANT:
    return "constant";
  case M::EAGER:
    return "eager";
  case M::LAZY:
    return "lazy";
  case M::PRE:
    return "pre";
  case M::POST:
    return "post";
  case M::ALIAS:
    return "alias";
  case M::ENUMERATOR:
    return "enumerator";
  case M::CONCEPT:
    return "concept";
  case M::RUNTIME:
    return "runtime";
  case M::COMTIME:
    return "comtime";
  case M::ANYTIME:
    return "anytime";
  case M::PRESET:
    return "preset";
  case M::SINGLETON:
    return "singleton";
  case M::CAPTURE:
    return "capture";
  case M::LINKED:
    return "linked";
  case M::INLINE:
    return "inline";
  case M::PURE:
    return "pure";
  case M::IMPURE:
    return "impure";
  case M::STANDARD_MANGLE:
    return "standard_mangle";
  case M::MANGLE:
    return "mangle";
  case M::PAD:
    return "pad";
  case M::PACK:
    return "pack";
  case M::EQUIVOCAL:
    return "equivocal";
  case M::LIKELY:
    return "likely";
  case M::UNLIKELY:
    return "unlikely";
  case M::SUPPORTED:
    return "supported";
  case M::DEPRECIATED:
    return "depreciated";
  case M::EXPERIMENTAL:
    return "experimental";
  case M::MOVEABLE:
    return "moveable";
  case M::COPYABLE:
    return "copyable";
  case M::INVARIADIC:
    return "invariadic";
  case M::VARIADIC:
    return "variadic";
  case M::POLYADIC:
    return "polyadic";
  case M::BEST_LOCATION:
    return "best_location";
  case M::LOCATION:
    return "location";
  case M::TEMPLATE:
    return "template";
  case M::OVERLOAD:
    return "overload";
  case M::CONSTRAINT:
    return "constraint";
  case M::MANUAL:
    return "manual";
  case M::AUTO:
    return "auto";
  case M::DIRECT:
    return "direct";
  case M::VIRTUAL:
    return "virtual";
  case M::REQUIRE:
    return "require";
  case M::ENSURE:
    return "ensure";
  case M::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::ModifierKind getModifierKind(rq::Keyword keyword) {
  using namespace rq;
  using K = Keyword;
  using M = ModifierKind;
  switch (keyword) {
  case K::NO_MODIFIER:
    return M::NO_MODIFIER;
  case K::ANCHOR:
    return M::ANCHOR;
  case K::INITS:
    return M::INITS;
  case K::RESIDENT:
    return M::RESIDENT;
  case K::FLANK:
    return M::FLANK;
  case K::TRANSPARENT:
    return M::TRANSPARENT;
  case K::OPAQUE:
    return M::OPAQUE;
  case K::PRIVATE:
    return M::PRIVATE;
  case K::PUBLIC:
    return M::PUBLIC;
  case K::INTERNAL:
    return M::INTERNAL;
  case K::EXPORT:
    return M::EXPORT;
  case K::MUTABLE:
    return M::MUTABLE;
  case K::PARTIALLY_MUTABLE:
    return M::PARTIALLY_MUTABLE;
  case K::CONSTANT:
    return M::CONSTANT;
  case K::EAGER:
    return M::EAGER;
  case K::LAZY:
    return M::LAZY;
  case K::PRE:
    return M::PRE;
  case K::POST:
    return M::POST;
  case K::ALIAS:
    return M::ALIAS;
  case K::ENUMERATOR:
    return M::ENUMERATOR;
  case K::CONCEPT:
    return M::CONCEPT;
  case K::RUNTIME:
    return M::RUNTIME;
  case K::COMTIME:
    return M::COMTIME;
  case K::ANYTIME:
    return M::ANYTIME;
  case K::PRESET:
    return M::PRESET;
  case K::SINGLETON:
    return M::SINGLETON;
  case K::CAPTURE:
    return M::CAPTURE;
  case K::LINKED:
    return M::LINKED;
  case K::INLINE:
    return M::INLINE;
  case K::STANDARD_MANGLE:
    return M::STANDARD_MANGLE;
  case K::MANGLE:
    return M::MANGLE;
  case K::PAD:
    return M::PAD;
  case K::PACK:
    return M::PACK;
  case K::EQUIVOCAL:
    return M::EQUIVOCAL;
  case K::LIKELY:
    return M::LIKELY;
  case K::UNLIKELY:
    return M::UNLIKELY;
  case K::SUPPORTED:
    return M::SUPPORTED;
  case K::DEPRECIATED:
    return M::DEPRECIATED;
  case K::EXPERIMENTAL:
    return M::EXPERIMENTAL;
  case K::MOVEABLE:
    return M::MOVEABLE;
  case K::COPYABLE:
    return M::COPYABLE;
  case K::INVARIADIC:
    return M::INVARIADIC;
  case K::VARIADIC:
    return M::VARIADIC;
  case K::POLYADIC:
    return M::POLYADIC;
  case K::BEST_LOCATION:
    return M::BEST_LOCATION;
  case K::LOCATION:
    return M::LOCATION;
  case K::TEMPLATE:
    return M::TEMPLATE;
  case K::OVERLOAD:
    return M::OVERLOAD;
  case K::CONSTRAINT:
    return M::CONSTRAINT;
  case K::MANUAL:
    return M::MANUAL;
  case K::AUTO:
    return M::AUTO;
  case K::DIRECT:
    return M::DIRECT;
  case K::VIRTUAL:
    return M::VIRTUAL;
  case K::REQUIRE:
    return M::REQUIRE;
  case K::ENSURE:
    return M::ENSURE;
  default:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::ModifierKind getModifierKind(rq::SymbolKind kind) {
  using S = rq::SymbolKind;
  using M = rq::ModifierKind;
  switch (kind) {
  case S::NO_MODIFIER:
    return M::NO_MODIFIER;
  case S::ANCHOR_MODIFIER:
    return M::ANCHOR;
  case S::INITS_MODIFIER:
    return M::INITS;
  case S::RESIDENT_MODIFIER:
    return M::RESIDENT;
  case S::FLANK_MODIFIER:
    return M::FLANK;
  case S::TRANSPARENT_MODIFIER:
    return M::TRANSPARENT;
  case S::OPAQUE_MODIFIER:
    return M::OPAQUE;
  case S::PRIVATE_MODIFIER:
    return M::PRIVATE;
  case S::PUBLIC_MODIFIER:
    return M::PUBLIC;
  case S::INTERNAL_MODIFIER:
    return M::INTERNAL;
  case S::EXPORT_MODIFIER:
    return M::EXPORT;
  case S::MUTABLE_MODIFIER:
    return M::MUTABLE;
  case S::PARTIALLY_MUTABLE_MODIFIER:
    return M::PARTIALLY_MUTABLE;
  case S::CONSTANT_MODIFIER:
    return M::CONSTANT;
  case S::EAGER_MODIFIER:
    return M::EAGER;
  case S::LAZY_MODIFIER:
    return M::LAZY;
  case S::PRE_MODIFIER:
    return M::PRE;
  case S::POST_MODIFIER:
    return M::POST;
  case S::ALIAS_MODIFIER:
    return M::ALIAS;
  case S::ENUMERATOR_MODIFIER:
    return M::ENUMERATOR;
  case S::CONCEPT_MODIFIER:
    return M::CONCEPT;
  case S::RUNTIME_MODIFIER:
    return M::RUNTIME;
  case S::COMTIME_MODIFIER:
    return M::COMTIME;
  case S::ANYTIME_MODIFIER:
    return M::ANYTIME;
  case S::PRESET_MODIFIER:
    return M::PRESET;
  case S::SINGLETON_MODIFIER:
    return M::SINGLETON;
  case S::CAPTURE_MODIFIER:
    return M::CAPTURE;
  case S::LINKED_MODIFIER:
    return M::LINKED;
  case S::INLINE_MODIFIER:
    return M::INLINE;
  case S::STANDARD_MANGLE_MODIFIER:
    return M::STANDARD_MANGLE;
  case S::MANGLE_MODIFIER:
    return M::MANGLE;
  case S::PAD_MODIFIER:
    return M::PAD;
  case S::PACK_MODIFIER:
    return M::PACK;
  case S::EQUIVOCAL_MODIFIER:
    return M::EQUIVOCAL;
  case S::LIKELY_MODIFIER:
    return M::LIKELY;
  case S::UNLIKELY_MODIFIER:
    return M::UNLIKELY;
  case S::SUPPORTED_MODIFIER:
    return M::SUPPORTED;
  case S::DEPRECIATED_MODIFIER:
    return M::DEPRECIATED;
  case S::EXPERIMENTAL_MODIFIER:
    return M::EXPERIMENTAL;
  case S::MOVABLE_MODIFIER:
    return M::MOVEABLE;
  case S::COPYABLE_MODIFIER:
    return M::COPYABLE;
  case S::INVARIADIC_MODIFIER:
    return M::INVARIADIC;
  case S::VARIADIC_MODIFIER:
    return M::VARIADIC;
  case S::POLYADIC_MODIFIER:
    return M::POLYADIC;
  case S::BEST_LOCATION_MODIFIER:
    return M::BEST_LOCATION;
  case S::LOCATION_MODIFIER:
    return M::LOCATION;
  case S::TEMPLATE_MODIFIER:
    return M::TEMPLATE;
  case S::OVERLOAD_MODIFIER:
    return M::OVERLOAD;
  case S::CONSTRAINT_MODIFIER:
    return M::CONSTRAINT;
  case S::MANUAL_MODIFIER:
    return M::MANUAL;
  case S::AUTO_MODIFIER:
    return M::AUTO;
  case S::DIRECT_MODIFIER:
    return M::DIRECT;
  case S::VIRTUAL_MODIFIER:
    return M::VIRTUAL;
  case S::REQUIRE_MODIFIER:
    return M::REQUIRE;
  case S::ENSURE_MODIFIER:
    return M::ENSURE;
  default:
    RQ_UNREACHABLE();
  }
}

enum class ModifierFuseFlags : std::uint_fast64_t {
  NONE = 0,

  NO_MODIFIER = 0,

  ANCHOR = rq::getBit(0),
  ANCHOR_MODIFIER_MASK = ANCHOR,

  INITS = rq::getBit(1),
  FORKED_INITIALIZER_MODIFIER_MASK = INITS,

  RESIDENT = rq::getBit(2),
  FLANK = rq::getBit(3),
  CONTAINER_MODIFIER_MASK = RESIDENT | FLANK,

  TRANSPARENT = rq::getBit(4),
  OPAQUE = rq::getBit(5),
  VISIBILITY_MODIFIER_MASK = TRANSPARENT | OPAQUE,

  PRIVATE = rq::getBit(6),
  PUBLIC = rq::getBit(7),
  EXPORT = rq::getBit(8),
  INTERNAL = rq::getBit(53),
  ACCESS_MODIFIER_MASK = PRIVATE | PUBLIC | INTERNAL | EXPORT,

  MUTABLE = rq::getBit(9),
  PARTIALLY_MUTABLE = rq::getBit(10),
  CONSTANT = rq::getBit(11),
  MUTATE_MODIFIER_MASK = MUTABLE | PARTIALLY_MUTABLE | CONSTANT,

  EAGER = rq::getBit(12),
  LAZY = rq::getBit(13),
  EVALUATION_TIME_MASK = EAGER | LAZY,

  PRE = rq::getBit(14),
  POST = rq::getBit(15),
  ALIAS = rq::getBit(16),
  ENUMERATOR = rq::getBit(17),
  CONCEPT = rq::getBit(18),
  DIALECT_MODIFIER_MASK = PRE | POST | ALIAS | ENUMERATOR | CONCEPT,

  RUNTIME = rq::getBit(19),
  COMTIME = rq::getBit(20),
  ANYTIME = rq::getBit(21),
  TENURE_MODIFIER_MASK = RUNTIME | COMTIME | ANYTIME,

  PRESET = rq::getBit(22),
  SINGLETON = rq::getBit(23),
  INITIALIZATION_TIME_MASK = PRESET | SINGLETON,

  CAPTURE = rq::getBit(24),
  CLOSURE_MODIFIER_MASK = CAPTURE,

  LINKED = rq::getBit(25),
  INLINE = rq::getBit(26),
  LINKAGE_MODIFIER_MASK = LINKED | INLINE,

  PURE = rq::getBit(27),
  IMPURE = rq::getBit(28),
  SIDE_EFFECTS_MODIFIER_MASK = PURE | IMPURE,

  STANDARD_MANGLE = rq::getBit(29),
  MANGLE = rq::getBit(30),
  MANGLE_MODIFIER_MASK = STANDARD_MANGLE | MANGLE,

  PAD = rq::getBit(31),
  PACK = rq::getBit(32),
  PACK_MODIFIER_MASK = PAD | PACK,

  EQUIVOCAL = rq::getBit(33),
  LIKELY = rq::getBit(34),
  UNLIKELY = rq::getBit(35),
  BRANCH_TREND_MODIFIER_MASK = EQUIVOCAL | LIKELY | UNLIKELY,

  SUPPORTED = rq::getBit(36),
  DEPRECIATED = rq::getBit(37),
  EXPERIMENTAL = rq::getBit(38),
  SUPPORT_NOTICE_MODIFIER_MASK = SUPPORTED | DEPRECIATED | EXPERIMENTAL,

  MOVEABLE = rq::getBit(39),
  MOVING_MODIFIER_MASK = MOVEABLE,

  COPYABLE = rq::getBit(40),
  COPYING_MODIFIER_MASK = COPYABLE,

  INVARIADIC = rq::getBit(41),
  VARIADIC = rq::getBit(42),
  VARIADIC_MODIFIER_MASK = INVARIADIC | VARIADIC,

  POLYADIC = rq::getBit(43),
  POLYADIC_MODIFIER_MASK = POLYADIC,

  BEST_LOCATION = rq::getBit(44),
  LOCATION = rq::getBit(45),
  OFFSET_MODIFIER_MASK = BEST_LOCATION | LOCATION,

  TEMPLATE = rq::getBit(46),
  OVERLOAD = rq::getBit(47),
  LAZY_DECLARATION_KIND_MODIFIER_MASK = TEMPLATE | OVERLOAD,

  CONSTRAINT = rq::getBit(48),
  CONSTRAINT_MODIFIER_MASK = CONSTRAINT,

  MANUAL = rq::getBit(49),
  AUTO = rq::getBit(50),
  DEDUCTION_MODIFIER_MASK = MANUAL | AUTO,

  DIRECT = rq::getBit(51),
  VIRTUAL = rq::getBit(52),
  VIRTUALITY_MODIFIER_MASK = DIRECT | VIRTUAL,

  REQUIRE = rq::getBit(53),
  REQUIRE_MODIFIER_MASK = REQUIRE,

  ENSURE = rq::getBit(54),
  ENSURE_MODIFIER_MASK = ENSURE,

  EAGER_MODIFIER_MASK = EAGER | PRE | POST,
  LAZY_MODIFIER_MASK = LAZY | ALIAS | ENUMERATOR | CONCEPT |
                       TENURE_MODIFIER_MASK | INITIALIZATION_TIME_MASK |
                       LAZY_DECLARATION_KIND_MODIFIER_MASK
};

RQ_DEFINE_FLAGS(rq::ModifierFuseFlags);

[[nodiscard]] inline rq::ModifierFuseFlags
getFuseFlags(rq::ModifierKind modifier) {
  using namespace rq;
  using M = ModifierKind;
  using MFF = ModifierFuseFlags;
  switch (modifier) {
  case M::NO_MODIFIER:
    return MFF::NO_MODIFIER;
  case M::ANCHOR:
    return MFF::ANCHOR;
  case M::INITS:
    return MFF::INITS;
  case M::RESIDENT:
    return MFF::RESIDENT;
  case M::FLANK:
    return MFF::FLANK;
  case M::TRANSPARENT:
    return MFF::TRANSPARENT;
  case M::OPAQUE:
    return MFF::OPAQUE;
  case M::PRIVATE:
    return MFF::PRIVATE;
  case M::PUBLIC:
    return MFF::PUBLIC;
  case M::INTERNAL:
    return MFF::INTERNAL;
  case M::EXPORT:
    return MFF::EXPORT;
  case M::MUTABLE:
    return MFF::MUTABLE;
  case M::PARTIALLY_MUTABLE:
    return MFF::PARTIALLY_MUTABLE;
  case M::CONSTANT:
    return MFF::CONSTANT;
  case M::PRE:
    return MFF::PRE;
  case M::POST:
    return MFF::POST;
  case M::ALIAS:
    return MFF::ALIAS;
  case M::ENUMERATOR:
    return MFF::ENUMERATOR;
  case M::CONCEPT:
    return MFF::CONCEPT;
  case M::RUNTIME:
    return MFF::RUNTIME;
  case M::COMTIME:
    return MFF::COMTIME;
  case M::ANYTIME:
    return MFF::ANYTIME;
  case M::EAGER:
    return MFF::EAGER;
  case M::LAZY:
    return MFF::LAZY;
  case M::PRESET:
    return MFF::PRESET;
  case M::SINGLETON:
    return MFF::SINGLETON;
  case M::CAPTURE:
    return MFF::CAPTURE;
  case M::LINKED:
    return MFF::LINKED;
  case M::INLINE:
    return MFF::INLINE;
  case M::PURE:
    return MFF::PURE;
  case M::IMPURE:
    return MFF::IMPURE;
  case M::STANDARD_MANGLE:
    return MFF::STANDARD_MANGLE;
  case M::MANGLE:
    return MFF::MANGLE;
  case M::PAD:
    return MFF::PAD;
  case M::PACK:
    return MFF::PACK;
  case M::EQUIVOCAL:
    return MFF::EQUIVOCAL;
  case M::LIKELY:
    return MFF::LIKELY;
  case M::UNLIKELY:
    return MFF::UNLIKELY;
  case M::SUPPORTED:
    return MFF::SUPPORTED;
  case M::DEPRECIATED:
    return MFF::DEPRECIATED;
  case M::EXPERIMENTAL:
    return MFF::EXPERIMENTAL;
  case M::MOVEABLE:
    return MFF::MOVEABLE;
  case M::COPYABLE:
    return MFF::COPYABLE;
  case M::INVARIADIC:
    return MFF::INVARIADIC;
  case M::VARIADIC:
    return MFF::VARIADIC;
  case M::POLYADIC:
    return MFF::POLYADIC;
  case M::BEST_LOCATION:
    return MFF::BEST_LOCATION;
  case M::LOCATION:
    return MFF::LOCATION;
  case M::TEMPLATE:
    return MFF::TEMPLATE;
  case M::OVERLOAD:
    return MFF::OVERLOAD;
  case M::CONSTRAINT:
    return MFF::CONSTRAINT;
  case M::MANUAL:
    return MFF::MANUAL;
  case M::AUTO:
    return MFF::AUTO;
  case M::DIRECT:
    return MFF::DIRECT;
  case M::VIRTUAL:
    return MFF::VIRTUAL;
  case M::REQUIRE:
    return MFF::REQUIRE;
  case M::ENSURE:
    return MFF::ENSURE;
  case M::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

enum class ModifierInfoFlags : std::uint_fast8_t {
  NONE = 0,

  ATTACHMENT = rq::getBit(0),
  NO_ATTACHMENT = rq::getBit(1)
};

RQ_DEFINE_FLAGS(rq::ModifierInfoFlags);

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierInfoFlags
getInfoFlags(rq::ModifierKind modifier) {
  using M = rq::ModifierKind;
  using MIF = rq::ModifierInfoFlags;
  switch (modifier) {
  case M::NO_MODIFIER:
    return MIF::NO_ATTACHMENT;
  case M::ANCHOR:
    return MIF::ATTACHMENT;
  case M::INITS:
    return MIF::ATTACHMENT;
  case M::RESIDENT:
    return MIF::NO_ATTACHMENT;
  case M::FLANK:
    return MIF::ATTACHMENT;
  case M::TRANSPARENT:
    return MIF::NO_ATTACHMENT;
  case M::OPAQUE:
    return MIF::NO_ATTACHMENT;
  case M::PRIVATE:
    return MIF::NO_ATTACHMENT;
  case M::PUBLIC:
    return MIF::NO_ATTACHMENT;
  case M::INTERNAL:
    return MIF::NO_ATTACHMENT;
  case M::EXPORT:
    return MIF::NO_ATTACHMENT;
  case M::MUTABLE:
    return MIF::NO_ATTACHMENT;
  case M::PARTIALLY_MUTABLE:
    return MIF::NO_ATTACHMENT;
  case M::CONSTANT:
    return MIF::NO_ATTACHMENT;
  case M::PRE:
    return MIF::NO_ATTACHMENT;
  case M::POST:
    return MIF::NO_ATTACHMENT;
  case M::ALIAS:
    return MIF::NO_ATTACHMENT;
  case M::ENUMERATOR:
    return MIF::NO_ATTACHMENT;
  case M::CONCEPT:
    return MIF::NO_ATTACHMENT;
  case M::RUNTIME:
    return MIF::NO_ATTACHMENT;
  case M::COMTIME:
    return MIF::NO_ATTACHMENT;
  case M::ANYTIME:
    return MIF::NO_ATTACHMENT;
  case M::EAGER:
    return MIF::NO_ATTACHMENT;
  case M::LAZY:
    return MIF::NO_ATTACHMENT;
  case M::PRESET:
    return MIF::NO_ATTACHMENT;
  case M::SINGLETON:
    return MIF::NO_ATTACHMENT;
  case M::CAPTURE:
    return MIF::ATTACHMENT;
  case M::LINKED:
    return MIF::NO_ATTACHMENT;
  case M::INLINE:
    return MIF::NO_ATTACHMENT;
  case M::PURE:
    return MIF::NO_ATTACHMENT;
  case M::IMPURE:
    return MIF::NO_ATTACHMENT;
  case M::STANDARD_MANGLE:
    return MIF::NO_ATTACHMENT;
  case M::MANGLE:
    return MIF::ATTACHMENT;
  case M::PAD:
    return MIF::NO_ATTACHMENT;
  case M::PACK:
    return MIF::NO_ATTACHMENT;
  case M::EQUIVOCAL:
    return MIF::NO_ATTACHMENT;
  case M::LIKELY:
    return MIF::NO_ATTACHMENT;
  case M::UNLIKELY:
    return MIF::NO_ATTACHMENT;
  case M::SUPPORTED:
    return MIF::NO_ATTACHMENT;
  case M::DEPRECIATED:
    return MIF::ATTACHMENT;
  case M::EXPERIMENTAL:
    return MIF::ATTACHMENT;
  case M::MOVEABLE:
    return MIF::NO_ATTACHMENT;
  case M::COPYABLE:
    return MIF::NO_ATTACHMENT;
  case M::INVARIADIC:
    return MIF::NO_ATTACHMENT;
  case M::VARIADIC:
    return MIF::NO_ATTACHMENT;
  case M::POLYADIC:
    return MIF::NO_ATTACHMENT;
  case M::BEST_LOCATION:
    return MIF::NO_ATTACHMENT;
  case M::LOCATION:
    return MIF::ATTACHMENT;
  case M::TEMPLATE:
    return MIF::ATTACHMENT;
  case M::OVERLOAD:
    return MIF::NO_ATTACHMENT;
  case M::CONSTRAINT:
    return MIF::ATTACHMENT;
  case M::MANUAL:
    return MIF::NO_ATTACHMENT;
  case M::AUTO:
    return MIF::NO_ATTACHMENT;
  case M::DIRECT:
    return MIF::NO_ATTACHMENT;
  case M::VIRTUAL:
    return MIF::NO_ATTACHMENT;
  case M::REQUIRE:
    return MIF::NO_ATTACHMENT;
  case M::ENSURE:
    return MIF::NO_ATTACHMENT;
  case M::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getMustHaveAttachment(rq::ModifierKind modifier) {
  rq::ModifierInfoFlags flags = rq::getInfoFlags(modifier);
  return rq::getHasAll(flags, rq::ModifierInfoFlags::ATTACHMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getMustNotHaveAttachment(rq::ModifierKind modifier) {
  rq::ModifierInfoFlags flags = rq::getInfoFlags(modifier);
  return rq::getHasAll(flags, rq::ModifierInfoFlags::NO_ATTACHMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
getMayOrMayNotHaveAttachment(rq::ModifierKind modifier) {
  rq::ModifierInfoFlags flags = rq::getInfoFlags(modifier);
  return rq::getHasNone(flags, rq::ModifierInfoFlags::ATTACHMENT |
                                   rq::ModifierInfoFlags::NO_ATTACHMENT);
}

enum class ModifierCategory : std::uint_fast8_t {
  NONE,
  ANCHOR,
  FORKED_INITIALIZER,
  CONTAINER,
  VISIBIITY,
  ACCESS,
  MUTABILITY,
  EVALUATION_TIME,
  DIALECT,
  TENURE,
  INITIALIZATION_TIME,
  CLOSURE,
  LINKAGE,
  SIDE_EFFECTS,
  MANGLE,
  PACK,
  BRANCH_TREND,
  SUPPORT_NOTICE,
  MOVING,
  COPYING,
  VARIADIC,
  POLYADIC,
  OFFSET,
  LAZY_DECLARATION_KIND,
  CONSTRAINT,
  DEDUCTION,
  VIRTUALITY,
  REQUIRE,
  ENSURE,
  LAST
};

[[nodiscard]] inline llvm::StringRef
getDescription(rq::ModifierCategory category) {
  using MC = rq::ModifierCategory;
  switch (category) {
  case MC::NONE:
    return "no modifier";
  case MC::ANCHOR:
    return "anchor modifier";
  case MC::FORKED_INITIALIZER:
    return "forked initializer modifier";
  case MC::CONTAINER:
    return "container modifier";
  case MC::VISIBIITY:
    return "visibility modifier";
  case MC::ACCESS:
    return "access modifier";
  case MC::MUTABILITY:
    return "mutability modifier";
  case MC::EVALUATION_TIME:
    return "evaluation time modifier";
  case MC::DIALECT:
    return "dialect modifier";
  case MC::TENURE:
    return "execution time modifier";
  case MC::INITIALIZATION_TIME:
    return "initialization time modifier";
  case MC::CLOSURE:
    return "static closure modifier";
  case MC::LINKAGE:
    return "linkage modifier";
  case MC::SIDE_EFFECTS:
    return "side effects modifier";
  case MC::MANGLE:
    return "mangle modifier";
  case MC::PACK:
    return "pack modifier";
  case MC::BRANCH_TREND:
    return "branch trend modifier";
  case MC::SUPPORT_NOTICE:
    return "support modifier";
  case MC::MOVING:
    return "moving modifier";
  case MC::COPYING:
    return "copying modifier";
  case MC::VARIADIC:
    return "variadic modifier";
  case MC::POLYADIC:
    return "polyadic modifier";
  case MC::OFFSET:
    return "offset modifier";
  case MC::LAZY_DECLARATION_KIND:
    return "lazy declaration kind modifier";
  case MC::CONSTRAINT:
    return "constraint modifier";
  case MC::DEDUCTION:
    return "deduction modifier";
  case MC::VIRTUALITY:
    return "virtuality modifier";
  case MC::REQUIRE:
    return "require modifier";
  case MC::ENSURE:
    return "ensure modifier";
  case MC::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::ModifierFuseFlags
getMask(rq::ModifierCategory category) {
  using MC = rq::ModifierCategory;
  using MFF = rq::ModifierFuseFlags;
  switch (category) {
  case MC::NONE:
    return MFF::NO_MODIFIER;
  case MC::ANCHOR:
    return MFF::ANCHOR_MODIFIER_MASK;
  case MC::FORKED_INITIALIZER:
    return MFF::FORKED_INITIALIZER_MODIFIER_MASK;
  case MC::CONTAINER:
    return MFF::CONTAINER_MODIFIER_MASK;
  case MC::VISIBIITY:
    return MFF::VISIBILITY_MODIFIER_MASK;
  case MC::ACCESS:
    return MFF::ACCESS_MODIFIER_MASK;
  case MC::MUTABILITY:
    return MFF::MUTATE_MODIFIER_MASK;
  case MC::EVALUATION_TIME:
    return MFF::EVALUATION_TIME_MASK;
  case MC::DIALECT:
    return MFF::DIALECT_MODIFIER_MASK;
  case MC::TENURE:
    return MFF::TENURE_MODIFIER_MASK;
  case MC::INITIALIZATION_TIME:
    return MFF::INITIALIZATION_TIME_MASK;
  case MC::CLOSURE:
    return MFF::CLOSURE_MODIFIER_MASK;
  case MC::LINKAGE:
    return MFF::LINKAGE_MODIFIER_MASK;
  case MC::SIDE_EFFECTS:
    return MFF::SIDE_EFFECTS_MODIFIER_MASK;
  case MC::MANGLE:
    return MFF::MANGLE_MODIFIER_MASK;
  case MC::PACK:
    return MFF::PACK_MODIFIER_MASK;
  case MC::BRANCH_TREND:
    return MFF::BRANCH_TREND_MODIFIER_MASK;
  case MC::SUPPORT_NOTICE:
    return MFF::SUPPORT_NOTICE_MODIFIER_MASK;
  case MC::MOVING:
    return MFF::MOVING_MODIFIER_MASK;
  case MC::COPYING:
    return MFF::COPYING_MODIFIER_MASK;
  case MC::VARIADIC:
    return MFF::VARIADIC_MODIFIER_MASK;
  case MC::POLYADIC:
    return MFF::POLYADIC_MODIFIER_MASK;
  case MC::OFFSET:
    return MFF::OFFSET_MODIFIER_MASK;
  case MC::LAZY_DECLARATION_KIND:
    return MFF::LAZY_DECLARATION_KIND_MODIFIER_MASK;
  case MC::CONSTRAINT:
    return MFF::CONSTRAINT_MODIFIER_MASK;
  case MC::DEDUCTION:
    return MFF::DEDUCTION_MODIFIER_MASK;
  case MC::VIRTUALITY:
    return MFF::VIRTUALITY_MODIFIER_MASK;
  case MC::REQUIRE:
    return MFF::REQUIRE_MODIFIER_MASK;
  case MC::ENSURE:
    return MFF::ENSURE_MODIFIER_MASK;
  case MC::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::ModifierCategory
getCategory(rq::ModifierKind modifier) {
  using M = rq::ModifierKind;
  using MC = rq::ModifierCategory;
  switch (modifier) {
  case M::NO_MODIFIER:
    return MC::NONE;
  case M::ANCHOR:
    return MC::ANCHOR;
  case M::INITS:
    return MC::FORKED_INITIALIZER;
  case M::RESIDENT:
    [[fallthrough]];
  case M::FLANK:
    return MC::CONTAINER;
  case M::TRANSPARENT:
    [[fallthrough]];
  case M::OPAQUE:
    return MC::VISIBIITY;
  case M::PRIVATE:
    [[fallthrough]];
  case M::PUBLIC:
    [[fallthrough]];
  case M::INTERNAL:
    [[fallthrough]];
  case M::EXPORT:
    return MC::ACCESS;
  case M::MUTABLE:
    [[fallthrough]];
  case M::PARTIALLY_MUTABLE:
    [[fallthrough]];
  case M::CONSTANT:
    return MC::MUTABILITY;
  case M::PRE:
    [[fallthrough]];
  case M::POST:
    [[fallthrough]];
  case M::ALIAS:
    [[fallthrough]];
  case M::ENUMERATOR:
    [[fallthrough]];
  case M::CONCEPT:
    return MC::DIALECT;
  case M::RUNTIME:
    [[fallthrough]];
  case M::COMTIME:
    [[fallthrough]];
  case M::ANYTIME:
    return MC::TENURE;
  case M::EAGER:
    [[fallthrough]];
  case M::LAZY:
    return MC::EVALUATION_TIME;
  case M::PRESET:
    [[fallthrough]];
  case M::SINGLETON:
    return MC::INITIALIZATION_TIME;
  case M::CAPTURE:
    return MC::CLOSURE;
  case M::LINKED:
    [[fallthrough]];
  case M::INLINE:
    return MC::LINKAGE;
  case M::PURE:
    [[fallthrough]];
  case M::IMPURE:
    return MC::SIDE_EFFECTS;
  case M::STANDARD_MANGLE:
    [[fallthrough]];
  case M::MANGLE:
    return MC::MANGLE;
  case M::PAD:
    [[fallthrough]];
  case M::PACK:
    return MC::PACK;
  case M::EQUIVOCAL:
    [[fallthrough]];
  case M::LIKELY:
    [[fallthrough]];
  case M::UNLIKELY:
    return MC::BRANCH_TREND;
  case M::SUPPORTED:
    [[fallthrough]];
  case M::DEPRECIATED:
    [[fallthrough]];
  case M::EXPERIMENTAL:
    return MC::SUPPORT_NOTICE;
  case M::MOVEABLE:
    return MC::MOVING;
  case M::COPYABLE:
    return MC::COPYING;
  case M::INVARIADIC:
    [[fallthrough]];
  case M::VARIADIC:
    return MC::VARIADIC;
  case M::POLYADIC:
    return MC::POLYADIC;
  case M::BEST_LOCATION:
    [[fallthrough]];
  case M::LOCATION:
    return MC::OFFSET;
  case M::TEMPLATE:
    [[fallthrough]];
  case M::OVERLOAD:
    return MC::LAZY_DECLARATION_KIND;
  case M::CONSTRAINT:
    return MC::CONSTRAINT;
  case M::MANUAL:
    [[fallthrough]];
  case M::AUTO:
    return MC::DEDUCTION;
  case M::DIRECT:
    [[fallthrough]];
  case M::VIRTUAL:
    return MC::VIRTUALITY;
  case M::REQUIRE:
    return MC::REQUIRE;
  case M::ENSURE:
    return MC::ENSURE;
  case M::LAST:
    break;
  }
  RQ_UNREACHABLE();
}

struct ModifierExpressionPair final {
  using Self = rq::ModifierExpressionPair;

  const rq::Expression *_instantiation_ex_ptr{nullptr};
  const rq::Expression *_attachment_ex_ptr{nullptr};
  const rq::Entity *_symbol_ptr{nullptr};

  explicit ModifierExpressionPair() = default;
  explicit ModifierExpressionPair(const rq::Expression &instantiation_ex,
                                  const rq::Expression *attachment_ex_ptr,
                                  const rq::Entity &symbol)
      : _instantiation_ex_ptr(&instantiation_ex),
        _attachment_ex_ptr(attachment_ex_ptr), _symbol_ptr(&symbol) {}

  [[nodiscard]] bool getIsEmpty() const {
    return this->_instantiation_ex_ptr == nullptr;
  }

  [[nodiscard]] const rq::Expression &getInstantiationEx() const {
    return rq::dereferencePtr(this->_instantiation_ex_ptr);
  }

  [[nodiscard]] const rq::Expression *getAttachmentExPtr() const {
    return this->_attachment_ex_ptr;
  }

  [[nodiscard]] const rq::Entity &getSymbol() const {
    return rq::dereferencePtr(this->_symbol_ptr);
  }
};

struct ModifierFactory final {
  using Self = rq::ModifierFactory;
  using PtrMap =
      llvm::SmallDenseMap<rq::ModifierCategory, rq::ModifierExpressionPair>;

  rq::ModifierFuseFlags _flags{};
  PtrMap _ptr_map{};

  ModifierFactory() = default;
  ModifierFactory(const Self &) = delete;
  ModifierFactory(Self &&) = delete;
  ~ModifierFactory() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const {
    return this->_flags == rq::ModifierFuseFlags::NONE;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags getFuseFlags() const {
    return this->_flags;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getHasAll(rq::ModifierFuseFlags flags) const {
    return rq::getHasAll(this->_flags, flags);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getHasSome(rq::ModifierFuseFlags flags) const {
    return rq::getHasSome(this->_flags, flags);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getHasNone(rq::ModifierFuseFlags flags) const {
    return rq::getHasNone(this->_flags, flags);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasEagerModifiers() const {
    return this->getHasSome(rq::ModifierFuseFlags::EAGER_MODIFIER_MASK);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasLazyModifiers() const {
    return this->getHasSome(rq::ModifierFuseFlags::LAZY_MODIFIER_MASK);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const PtrMap &getPtrMap() const {
    return this->_ptr_map;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierExpressionPair
  getExpressionPair(rq::ModifierCategory category) const {
    auto it = this->_ptr_map.find(category);
    if (it == this->_ptr_map.end()) {
      return rq::ModifierExpressionPair();
    }
    return it->getSecond();
  }
  [[nodiscard]] inline bool addFlag(rq::ModifierKind modifier,
                                    const rq::Expression &instantiation_ex,
                                    const rq::Expression *attachment_ex_ptr,
                                    const rq::Entity &symbol) {
    const rq::ModifierFuseFlags flag = rq::getFuseFlags(modifier);
    this->_flags |= flag;
    const rq::ModifierCategory category = rq::getCategory(modifier);
    auto it = this->_ptr_map.find(category);
    if (it == this->_ptr_map.end()) {
      this->_ptr_map.emplace_or_assign(
          category,
          ModifierExpressionPair(instantiation_ex, attachment_ex_ptr, symbol));
    } else {
      return false;
    }
    return true;
  }
};

enum class QualifierKind : std::uint_fast8_t {
  NONE,
  NO_MUT,
  MUT,
  PARTIAL_MUT,
  NO_VOLATILE,
  VOLATILE,
  NO_ATOMIC,
  ATOMIC,
  NO_NULL_TERMINATE,
  NULL_TERMINATE,
  NO_MARGIN,
  MARGIN,
  NO_THROWS,
  THROWS
};

[[nodiscard]] inline llvm::StringRef getName(rq::QualifierKind qualifier) {
  using namespace rq;
  using Q = QualifierKind;
  switch (qualifier) {
  case Q::NONE:
    return "none";
  case Q::NO_MUT:
    return "no_mut";
  case Q::MUT:
    return "mut";
  case Q::PARTIAL_MUT:
    return "partial_mut";
  case Q::NO_VOLATILE:
    return "no_volatile";
  case Q::VOLATILE:
    return "volatile";
  case Q::NO_ATOMIC:
    return "no_atomic";
  case Q::ATOMIC:
    return "atomic";
  case Q::NO_NULL_TERMINATE:
    return "no_null_terminate";
  case Q::NULL_TERMINATE:
    return "null_terminate";
  case Q::NO_MARGIN:
    return "no_margin";
  case Q::MARGIN:
    return "margin";
  case Q::NO_THROWS:
    return "no_throws";
  case Q::THROWS:
    return "throws";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::QualifierKind getQualifierKind(rq::Keyword keyword) {
  using namespace rq;
  using K = Keyword;
  using Q = QualifierKind;
  switch (keyword) {
  case K::NO_MUT:
    return Q::NO_MUT;
  case K::MUT:
    return Q::MUT;
  case K::PARTIAL_MUT:
    return Q::PARTIAL_MUT;
  case K::NO_VOLATILE:
    return Q::NO_VOLATILE;
  case K::VOLATILE:
    return Q::VOLATILE;
  case K::NO_ATOMIC:
    return Q::NO_ATOMIC;
  case K::ATOMIC:
    return Q::ATOMIC;
  case K::NO_NULL_TERMINATE:
    return Q::NO_NULL_TERMINATE;
  case K::NULL_TERMINATE:
    return Q::NULL_TERMINATE;
  case K::NO_MARGIN:
    return Q::NO_MARGIN;
  case K::MARGIN:
    return Q::MARGIN;
  case K::NO_THROWS:
    return Q::NO_THROWS;
  case K::THROWS:
    return Q::THROWS;
  default:
    break;
  }
  return Q::NONE;
}

enum class QualifierFuseFlags : std::uint_fast16_t {
  NONE = 0,

  NO_MUT = rq::getBit(0),
  MUT = rq::getBit(1),
  PARTIAL_MUT = rq::getBit(2),
  MUT_MASK = NO_MUT | MUT | PARTIAL_MUT,

  NO_VOLATILE = rq::getBit(3),
  VOLATILE = rq::getBit(4),
  VOLATILE_MASK = NO_VOLATILE | VOLATILE,

  NO_ATOMIC = rq::getBit(5),
  ATOMIC = rq::getBit(6),
  ATOMIC_MASK = NO_ATOMIC | ATOMIC,

  NO_NULL_TERMINATE = rq::getBit(7),
  NULL_TERMINATE = rq::getBit(8),
  NULL_TERMINATE_MASK = NO_NULL_TERMINATE | NULL_TERMINATE,

  NO_MARGIN = rq::getBit(11),
  MARGIN = rq::getBit(12),
  MARGIN_WITH_ATTACHMENT = rq::getBit(13),
  MARGIN_MASK = NO_MARGIN | MARGIN | MARGIN_WITH_ATTACHMENT,

  NO_THROWS = rq::getBit(14),
  THROWS = rq::getBit(15),
  THROWS_MASK = NO_THROWS | THROWS
};

RQ_DEFINE_FLAGS(rq::QualifierFuseFlags);

[[nodiscard]] inline rq::QualifierFuseFlags
getFuseFlags(rq::QualifierKind qualifier) {
  using namespace rq;
  using Q = QualifierKind;
  using QFF = QualifierFuseFlags;
  switch (qualifier) {
  case Q::NONE:
    return QFF::NONE;
  case Q::NO_MUT:
    return QFF::NO_MUT;
  case Q::MUT:
    return QFF::MUT;
  case Q::PARTIAL_MUT:
    return QFF::PARTIAL_MUT;
  case Q::NO_VOLATILE:
    return QFF::NO_VOLATILE;
  case Q::VOLATILE:
    return QFF::VOLATILE;
  case Q::NO_ATOMIC:
    return QFF::NO_ATOMIC;
  case Q::ATOMIC:
    return QFF::ATOMIC;
  case Q::NO_NULL_TERMINATE:
    return QFF::NO_NULL_TERMINATE;
  case Q::NULL_TERMINATE:
    return QFF::NULL_TERMINATE;
  case Q::NO_MARGIN:
    return QFF::NO_MARGIN;
  case Q::MARGIN:
    return QFF::MARGIN;
  case Q::NO_THROWS:
    return QFF::NO_THROWS;
  case Q::THROWS:
    return QFF::THROWS;
  }
  RQ_UNREACHABLE();
}

enum class QualifierCategory : std::uint_fast8_t {
  NONE,
  MUT,
  VOLATILE,
  ATOMIC,
  NULL_TERMINATE,
  MARGIN,
  THROWS
};

[[nodiscard]] inline llvm::StringRef
getDescription(rq::QualifierCategory category) {
  using QC = rq::QualifierCategory;
  switch (category) {
  case QC::NONE:
    return "no qualifier";
  case QC::MUT:
    return "mut qualifier";
  case QC::VOLATILE:
    return "volatile qualifier";
  case QC::ATOMIC:
    return "atomic qualifier";
  case QC::NULL_TERMINATE:
    return "null terminate qualifier";
  case QC::MARGIN:
    return "margin qualifier";
  case QC::THROWS:
    return "throws qualifier";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::QualifierCategory
getCategory(rq::QualifierKind qualifier) {
  using Q = rq::QualifierKind;
  using QC = rq::QualifierCategory;
  switch (qualifier) {
  case Q::NONE:
    return QC::NONE;
  case Q::NO_MUT:
    [[fallthrough]];
  case Q::MUT:
    [[fallthrough]];
  case Q::PARTIAL_MUT:
    return QC::MUT;
  case Q::NO_VOLATILE:
    [[fallthrough]];
  case Q::VOLATILE:
    return QC::VOLATILE;
  case Q::NO_ATOMIC:
    [[fallthrough]];
  case Q::ATOMIC:
    return QC::ATOMIC;
  case Q::NO_NULL_TERMINATE:
    [[fallthrough]];
  case Q::NULL_TERMINATE:
    return QC::NULL_TERMINATE;
  case Q::NO_MARGIN:
    [[fallthrough]];
  case Q::MARGIN:
    return QC::MARGIN;
  case Q::NO_THROWS:
    [[fallthrough]];
  case Q::THROWS:
    return QC::THROWS;
  }
  RQ_UNREACHABLE();
}

struct QualifierFactory final {
  using Self = rq::QualifierFactory;
  using PtrMap = llvm::SmallDenseMap<rq::QualifierCategory, rq::Expression *>;

  rq::QualifierFuseFlags _flags{};
  PtrMap _ptr_map{};

  QualifierFactory() = default;
  QualifierFactory(const Self &) = delete;
  QualifierFactory(Self &&) = delete;
  ~QualifierFactory() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierFuseFlags getFuseFlags() const {
    return this->_flags;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const PtrMap &getPtrMap() const {
    return this->_ptr_map;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
  getExpressionPtr(rq::QualifierCategory category) {
    auto it = this->_ptr_map.find(category);
    if (it == this->_ptr_map.end()) {
      return nullptr;
    }
    return it->getSecond();
  }
  [[nodiscard]] inline bool addFlag(rq::QualifierKind qualifier,
                                    rq::Expression *expression_ptr) {
    const rq::QualifierFuseFlags flag = rq::getFuseFlags(qualifier);
    this->_flags |= flag;
    const rq::QualifierCategory category = rq::getCategory(qualifier);
    auto it = this->_ptr_map.find(category);
    if (it == this->_ptr_map.end()) {
      this->_ptr_map.emplace_or_assign(category, expression_ptr);
    } else {
      return false;
    }
    return true;
  }
};

enum class DoKind : std::uint_fast8_t {
  NONE,
  ADD,
  SUBTRACT,
  MULTIPLY,
  DIVIDE,
  MODULUS,
  WRAPPING_ADD,
  WRAPPING_SUBTRACT,
  WRAPPING_MULTIPLY,
  SATURATING_ADD,
  SATURATING_SUBTRACT,
  SATURATING_MULTIPLY
};

[[nodiscard]] inline llvm::StringRef getDescription(rq::DoKind step) {
  using namespace rq;
  using AS = DoKind;
  switch (step) {
  case AS::NONE:
    return "no step";
  case AS::ADD:
    return "add step";
  case AS::SUBTRACT:
    return "subtract step";
  case AS::MULTIPLY:
    return "multiply step";
  case AS::DIVIDE:
    return "divide step";
  case AS::MODULUS:
    return "modulus step";
  case AS::WRAPPING_ADD:
    return "wrapping add step";
  case AS::WRAPPING_SUBTRACT:
    return "wrapping subtract step";
  case AS::WRAPPING_MULTIPLY:
    return "wrapping multiply step";
  case AS::SATURATING_ADD:
    return "saturating add step";
  case AS::SATURATING_SUBTRACT:
    return "saturating subtract step";
  case AS::SATURATING_MULTIPLY:
    return "saturating multiply step";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::DoKind getDo(rq::Keyword keyword) {
  using namespace rq;
  using AS = DoKind;
  using K = Keyword;
  switch (keyword) {
  case K::DO_NOTHING:
    return AS::NONE;
  case K::DO_ADD:
    return AS::ADD;
  case K::DO_SUBTRACT:
    return AS::SUBTRACT;
  case K::DO_MULTIPLY:
    return AS::MULTIPLY;
  case K::DO_DIVIDE:
    return AS::DIVIDE;
  case K::DO_MODULUS:
    return AS::MODULUS;
  case K::DO_WRAPPING_ADD:
    return AS::WRAPPING_ADD;
  case K::DO_WRAPPING_SUBTRACT:
    return AS::WRAPPING_SUBTRACT;
  case K::DO_WRAPPING_MULTIPLY:
    return AS::WRAPPING_MULTIPLY;
  case K::DO_SATURATING_ADD:
    return AS::SATURATING_ADD;
  case K::DO_SATURATING_SUBTRACT:
    return AS::SATURATING_SUBTRACT;
  case K::DO_SATURATING_MULTIPLY:
    return AS::SATURATING_MULTIPLY;
  case K::ARITHMETIC_SEQUENCE_STEP_ADD:
    return AS::ADD;
  case K::ARITHMETIC_SEQUENCE_STEP_SUBTRACT:
    return AS::SUBTRACT;
  case K::ARITHMETIC_SEQUENCE_STEP_MULTIPLY:
    return AS::MULTIPLY;
  case K::ARITHMETIC_SEQUENCE_STEP_DIVIDE:
    return AS::DIVIDE;
  case K::ARITHMETIC_SEQUENCE_STEP_MODULUS:
    return AS::MODULUS;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_ADD:
    return AS::WRAPPING_ADD;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_SUBTRACT:
    return AS::WRAPPING_SUBTRACT;
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_MULTIPLY:
    return AS::WRAPPING_MULTIPLY;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_ADD:
    return AS::SATURATING_ADD;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_SUBTRACT:
    return AS::SATURATING_SUBTRACT;
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_MULTIPLY:
    return AS::SATURATING_MULTIPLY;
  default:
    break;
  }
  RQ_UNREACHABLE();
}

enum class WhilstKind : std::uint_fast8_t {
  NONE,
  LESS,
  LESS_EQUAL,
  GREATER,
  GREATER_EQUAL,
  EQUAL,
  NOT_EQUAL
};

[[nodiscard]] inline llvm::StringRef getDescription(rq::WhilstKind condition) {
  using namespace rq;
  using ASC = WhilstKind;
  switch (condition) {
  case ASC::NONE:
    return "no condition";
  case ASC::LESS:
    return "less condition";
  case ASC::LESS_EQUAL:
    return "less equal condition";
  case ASC::GREATER:
    return "greater condition";
  case ASC::GREATER_EQUAL:
    return "greater equal condition";
  case ASC::EQUAL:
    return "equal condition";
  case ASC::NOT_EQUAL:
    return "not equal condition";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::WhilstKind getWhilst(rq::Keyword keyword) {
  using namespace rq;
  using ASC = WhilstKind;
  using K = Keyword;
  switch (keyword) {
  case K::WHILST_FOREVER:
    return ASC::NONE;
  case K::WHILST_LESS:
    return ASC::LESS;
  case K::WHILST_LESS_EQUAL:
    return ASC::LESS_EQUAL;
  case K::WHILST_GREATER:
    return ASC::GREATER;
  case K::WHILST_GREATER_EQUAL:
    return ASC::GREATER_EQUAL;
  case K::WHILST_EQUAL:
    return ASC::EQUAL;
  case K::WHILST_NOT_EQUAL:
    return ASC::NOT_EQUAL;
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS:
    return ASC::LESS;
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS_EQUAL:
    return ASC::LESS_EQUAL;
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER:
    return ASC::GREATER;
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER_EQUAL:
    return ASC::GREATER_EQUAL;
  case K::ARITHMETIC_SEQUENCE_CONDITION_EQUAL:
    return ASC::EQUAL;
  case K::ARITHMETIC_SEQUENCE_CONDITION_NOT_EQUAL:
    return ASC::NOT_EQUAL;
  default:
    break;
  }
  RQ_UNREACHABLE();
}

enum class ChainKind : std::uint_fast8_t {
  NONE,
  IF,
  SWITCH,
  MATCH,
  TRY,
  INVALID
};

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
getDescription(rq::ChainKind chain) {
  using C = rq::ChainKind;
  switch (chain) {
  case C::NONE:
    return "no chain";
  case C::IF:
    return "if chain";
  case C::SWITCH:
    return "switch case chain";
  case C::MATCH:
    return "match arm chain";
  case C::TRY:
    return "try catch chain";
  case C::INVALID:
    return "invalid chain";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ChainKind
getStartingChainKind(rq::Keyword keyword) {
  using K = rq::Keyword;
  using C = rq::ChainKind;
  switch (keyword) {
  case K::IF:
    return C::IF;
  case K::SWITCH:
    return C::SWITCH;
  case K::MATCH:
    return C::MATCH;
  case K::TRY:
    return C::TRY;
  case K::FOR:
    [[fallthrough]];
  case K::WHILE:
    return C::IF;
  case K::IDENTIFIED_IF:
    return C::IF;
  case K::IDENTIFIED_SWITCH:
    return C::SWITCH;
  case K::IDENTIFIED_FOR:
    [[fallthrough]];
  case K::IDENTIFIED_WHILE:
    return C::IF;
  default:
    break;
  }
  return C::NONE;
}

[[nodiscard]] inline rq::Situation
getStartingChainSituation(rq::ChainKind chain) {
  using C = rq::ChainKind;
  using S = rq::Situation;
  switch (chain) {
  case C::NONE:
    break;
  case C::IF:
    return S::STARTING_IF_CHAINLINK;
  case C::SWITCH:
    return S::STARTING_SWITCH_CHAINLINK;
  case C::MATCH:
    return S::STARTING_MATCH_CHAINLINK;
  case C::TRY:
    return S::STARTING_TRY_CHAINLINK;
  case C::INVALID:
    return S::STARTING_CHAINLINK;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::Situation
getContinuingChainSituation(rq::ChainKind chain) {
  using C = rq::ChainKind;
  using S = rq::Situation;
  switch (chain) {
  case C::NONE:
    break;
  case C::IF:
    return S::CONTINUING_IF_CHAINLINK;
  case C::SWITCH:
    return S::CONTINUING_SWITCH_CHAINLINK;
  case C::MATCH:
    return S::CONTINUING_MATCH_CHAINLINK;
  case C::TRY:
    return S::CONTINUING_TRY_CHAINLINK;
  case C::INVALID:
    return S::CONTINUING_CHAINLINK;
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline rq::Situation
getFinishingChainSituation(rq::ChainKind chain) {
  using C = rq::ChainKind;
  using S = rq::Situation;
  switch (chain) {
  case C::NONE:
    break;
  case C::IF:
    return S::FINISHING_IF_CHAINLINK;
  case C::SWITCH:
    return S::FINISHING_SWITCH_CHAINLINK;
  case C::MATCH:
    return S::FINISHING_MATCH_CHAINLINK;
  case C::TRY:
    return S::FINISHING_TRY_CHAINLINK;
  case C::INVALID:
    return S::FINISHING_CHAINLINK;
  }
  RQ_UNREACHABLE();
}

template <typename SourceAParam, typename SourceBParam>
[[nodiscard]] inline unsigned getSourceLengthBetween(const SourceAParam &first,
                                                     const SourceBParam &last) {
  RQ_ASSERT(first.getSourceTextPtr() != nullptr, "first must have source");
  RQ_ASSERT(last.getSourceTextPtr() != nullptr, "last must have source");
  RQ_ASSERT(first.getSourceTextPtr() <= last.getSourceTextPtr(),
            "last source must start after first source");
  return static_cast<unsigned>(last.getSourceTextPtr() -
                               first.getSourceTextPtr()) +
         last.getSourceTextLength();
}

struct Expression;

enum class ExpressionInfoFlags : std::uint16_t {
  NONE = 0,
  // NOTE: a "statement" expression is one that terminates with a semicolon
  STATEMENT = rq::getBit(0),
  // NOTE: a "chain" is an expression with no terminator seperating it from
  // the next
  CHAIN = rq::getBit(1),
  ORIGINAL_SOURCE = rq::getBit(2),
  INSERTED = rq::getBit(3),
  SITUATOR_ERROR = rq::getBit(4),
  TAG = rq::getBit(5)
};

RQ_DEFINE_FLAGS(rq::ExpressionInfoFlags);

struct Expression final : public rq::Entity {
  using Self = rq::Expression;

  rq::Expression *_next_ptr{nullptr};
  void *_branch_ptr{nullptr};
  const char *_source_ptr{nullptr};
  std::uint32_t _source_text_length{0};
  std::uint16_t _literal_branch_text_length{0};
  rq::ExpressionInfoFlags _info_flags{rq::ExpressionInfoFlags::NONE};

  explicit Expression() : Entity(rq::getId(rq::Keyword::NONE)) {}
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Keyword getKeyword() const {
    return rq::getKeyword(this->getId());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getName() const {
    return rq::getName(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsParameterMark() const {
    return rq::getIsParameterMarkKeyword(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLiteral() const {
    return rq::getIsLiteralKeyword(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTextLiteral() const {
    return rq::getHasAll(rq::getInfoFlags(this->getKeyword()),
                         rq::KeywordInfoFlags::RAW_LITERAL_TEXT);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConverging() const {
    return rq::getIsConverging(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInternal() const {
    return rq::getIsInternal(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsNumericLiteral() const {
    return rq::getIsNumericLiteral(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Keyword getSituatedAscribe() const {
    return rq::getSituatedAscribeKeyword(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeChainLink() const {
    return rq::getCanBeChainLink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingChainLink() const {
    return rq::getCanBeStartingChainLink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeContinuingChainLink() const {
    return rq::getCanBeContinuingChainLink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingChainLink() const {
    return rq::getCanBeFinishingChainLink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsQualifier() const {
    return rq::getIsQualifier(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsModifier() const {
    return rq::getIsModifier(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Keyword getUniversalized() const {
    return rq::getUniversalized(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsNone() const {
    return rq::getIsNone(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStatement() const {
    return rq::getCanBeStatement(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeLvalue() const {
    return rq::getCanBeLvalue(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRvalue() const {
    return rq::getCanBeRvalue(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRailcar() const {
    return rq::getCanBeRailcar(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeArgument() const {
    return rq::getCanBeArgument(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeParameter() const {
    return rq::getCanBeParameter(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeTupleElement() const {
    return rq::getCanBeTupleElement(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeBinding() const {
    return rq::getCanBeBinding(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeName() const {
    return rq::getCanBeName(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBePath() const {
    return rq::getCanBePath(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeRoute() const {
    return rq::getCanBePath(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBePortal() const {
    return rq::getCanBePortal(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeAscription() const {
    return rq::getCanBeAscription(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeArithmeticSequenceStage() const {
    return rq::getCanBeArithmeticSequenceStage(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeWhilst() const {
    return rq::getCanBeWhilst(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeDo() const {
    return rq::getCanBeDo(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingChainlink() const {
    return rq::getCanBeStartingChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeContinuingChainlink() const {
    return rq::getCanBeContinuingChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingChainlink() const {
    return rq::getCanBeFinishingChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeIfChainlink() const {
    return rq::getCanBeIfChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeSwitchChainlink() const {
    return rq::getCanBeSwitchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeMatchChainlink() const {
    return rq::getCanBeMatchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeTryChainlink() const {
    return rq::getCanBeTryChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingIfChainlink() const {
    return rq::getCanBeStartingIfChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeContinuingIfChainlink() const {
    return rq::getCanBeContinuingIfChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingIfChainlink() const {
    return rq::getCanBeFinishingIfChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingSwitchChainlink() const {
    return rq::getCanBeStartingSwitchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getCanBeContinuingSwitchChainlink() const {
    return rq::getCanBeContinuingSwitchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingSwitchChainlink() const {
    return rq::getCanBeFinishingSwitchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingMatchChainlink() const {
    return rq::getCanBeStartingMatchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeContinuingMatchChainlink() const {
    return rq::getCanBeContinuingMatchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingMatchChainlink() const {
    return rq::getCanBeFinishingMatchChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeStartingTryChainlink() const {
    return rq::getCanBeStartingTryChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeContinuingTryChainlink() const {
    return rq::getCanBeContinuingTryChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getCanBeFinishingTryChainlink() const {
    return rq::getCanBeFinishingTryChainlink(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getCanBeSituation(rq::Situation situation) const {
    return rq::getCanBeSituation(this->getKeyword(), situation);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ChainKind getStartingChainKind() const {
    const rq::Expression &unascribed = this->getUnascribed();
    return rq::getStartingChainKind(unascribed.getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierKind getModifier() const {
    return rq::getModifierKind(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierKind getQualifier() const {
    return rq::getQualifierKind(this->getKeyword());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsStatement() const {
    return rq::getHasAll(this->_info_flags, rq::ExpressionInfoFlags::STATEMENT);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTag() const {
    return rq::getHasAll(this->_info_flags, rq::ExpressionInfoFlags::TAG);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsChain() const {
    return rq::getHasAll(this->_info_flags, rq::ExpressionInfoFlags::CHAIN);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ExpressionInfoFlags getInfoFlags() const {
    return this->_info_flags;
  }
  RQ_ALWAYS_INLINE void setInfoFlags(rq::ExpressionInfoFlags flags) {
    this->_info_flags = flags;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getUsesOriginalSource() const {
    return rq::getHasAll(this->_info_flags,
                         rq::ExpressionInfoFlags::ORIGINAL_SOURCE);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInserted() const {
    return rq::getHasAll(this->_info_flags, rq::ExpressionInfoFlags::INSERTED);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasSituatorError() const {
    return rq::getHasAll(this->_info_flags,
                         rq::ExpressionInfoFlags::SITUATOR_ERROR);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasSourceText() const {
    return this->_source_ptr != nullptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getSourceText() const {
    RQ_ASSERT(this->getHasSourceText(), "expression source was not set");
    return llvm::StringRef(this->_source_ptr, this->_source_text_length);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const char *getSourceTextPtr() const {
    return this->_source_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE std::uint32_t getSourceTextLength() const {
    return this->_source_text_length;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::SMLoc getLlvmSourceBegin() const {
    return llvm::SMLoc::getFromPointer(this->_source_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::SMLoc getLlvmSourceEnd() const {
    return llvm::SMLoc::getFromPointer(this->_source_ptr +
                                       this->_source_text_length);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::SMRange getLlvmSourceRange() const {
    return llvm::SMRange(this->getLlvmSourceBegin(), this->getLlvmSourceEnd());
  }
  RQ_ALWAYS_INLINE const char *getBeforeSourceTextPtr() const {
    return this->getSourceTextPtr();
  }
  RQ_ALWAYS_INLINE const char *getAfterSourceTextPtr() const {
    return this->getSourceTextPtr() + this->getSourceTextLength();
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const char *getEndSourceTextPtr() const {
    if (this->getSourceTextLength() == 0) {
      return this->getSourceTextPtr();
    }
    return this->getSourceTextPtr() + this->getSourceTextLength() - 1;
  }
  RQ_ALWAYS_INLINE void clearData() {
    this->_id = rq::getId(rq::Keyword::NONE);
#if !defined(NDEBUG)
    this->_debug_keyword = rq::Keyword::NONE;
    this->_debug_symbol_kind = rq::SymbolKind::NONE;
    this->_debug_constant_kind = rq::ConstantKind::NONE;
#endif
    this->_next_ptr = nullptr;
    this->_branch_ptr = nullptr;
    this->_source_ptr = nullptr;
    this->_source_text_length = 0;
    this->_literal_branch_text_length = 0;
    this->_info_flags = rq::ExpressionInfoFlags::NONE;
  }
  RQ_ALWAYS_INLINE void setKeyword(rq::Keyword keyword) {
    RQ_ASSERT(this->_id == rq::getId(rq::Keyword::NONE),
              "keyword must not already be set");
#if !defined(NDEBUG)
    this->_debug_keyword = keyword;
#endif
    this->_id = rq::getId(keyword);
  }
  RQ_ALWAYS_INLINE void changeKeyword(rq::Keyword keyword) {
    RQ_ASSERT(this->_id != rq::getId(rq::Keyword::NONE),
              "keyword must already be set");
#if !defined(NDEBUG)
    this->_debug_keyword = keyword;
#endif
    this->_id = rq::getId(keyword);
  }
  void RQ_ALWAYS_INLINE setIsStatement() {
    RQ_ASSERT(!this->getIsTag(), "is tag");
    this->_info_flags |= rq::ExpressionInfoFlags::STATEMENT;
  }
  void RQ_ALWAYS_INLINE setIsTag() {
    RQ_ASSERT(!this->getIsStatement(), "is statement");
    this->_info_flags |= rq::ExpressionInfoFlags::TAG;
  }
  void RQ_ALWAYS_INLINE setIsChain() {
    this->_info_flags |= rq::ExpressionInfoFlags::CHAIN;
  }
  RQ_ALWAYS_INLINE void setUsesOriginalSource() {
    this->_info_flags |= rq::ExpressionInfoFlags::ORIGINAL_SOURCE;
  }
  RQ_ALWAYS_INLINE void setIsInserted() {
    this->_info_flags |= rq::ExpressionInfoFlags::INSERTED;
  }
  RQ_ALWAYS_INLINE void setHasSituatorError() {
    this->_info_flags |= rq::ExpressionInfoFlags::SITUATOR_ERROR;
  }
  RQ_ALWAYS_INLINE void setSource(llvm::StringRef source) {
    RQ_ASSERT(!this->getHasSourceText(), "expression source already set");
    RQ_ASSERT(!source.empty(), "source text is empty");
    this->_source_ptr = source.data();
    this->_source_text_length = static_cast<std::uint32_t>(source.size());
  }
  template <typename SourceParam>
  RQ_ALWAYS_INLINE void setSource(const SourceParam &source) {
    if (source.getSourceTextLength() == 0) {
      this->setSourceAt(source.getSourceTextPtr());
    } else {
      this->setSource(source.getSourceText());
    }
    if (source.getUsesOriginalSource()) {
      this->setUsesOriginalSource();
    }
  }
  template <typename FirstSourceParam, typename LastSourceParam>
  inline void setSource(const FirstSourceParam &first,
                        const LastSourceParam &last) {
    this->setSource(first);
    this->extendSourceOver(last);
  }
  template <typename SourceParam>
  inline void extendSourceOver(const SourceParam &source) {
    RQ_ASSERT(this->getHasSourceText(), "expression source not set");
    if (this->getUsesOriginalSource() || source.getUsesOriginalSource()) {
      return;
    }
    RQ_ASSERT(source.getHasSourceText(), "source not set");
    const char *begin = this->getSourceTextPtr();
    const char *end = begin + this->getSourceTextLength();
    const char *source_begin = source.getSourceTextPtr();
    const char *source_end = source_begin + source.getSourceTextLength();
    if (source_begin < begin) {
      begin = source_begin;
    }
    if (source_end > end) {
      end = source_end;
    }
    RQ_ASSERT(static_cast<std::uint64_t>(end - begin) <=
                  std::numeric_limits<std::uint32_t>::max(),
              "source text too long");
    this->_source_ptr = begin;
    this->_source_text_length = static_cast<std::uint32_t>(end - begin);
  }
  RQ_ALWAYS_INLINE void setSourceAt(const char *source_ptr) {
    RQ_ASSERT(!this->getHasSourceText(), "source text already set");
    this->_source_ptr = source_ptr;
  }
  template <typename SourceParam>
  RQ_ALWAYS_INLINE void setSourceBefore(const SourceParam &source) {
    this->setSourceAt(source.getBeforeSourceTextPtr());
  }
  template <typename SourceParam>
  RQ_ALWAYS_INLINE void setSourceAfter(const SourceParam &source) {
    this->setSourceAt(source.getAfterSourceTextPtr());
  }
  template <typename SourceParam>
  RQ_ALWAYS_INLINE void setSourceAtEnd(const SourceParam &source) {
    this->setSourceAt(source.getEndSourceTextPtr());
  }
  // NOTE: no getBranchCount and getNextCount because bad performance!
  RQ_ALWAYS_INLINE rq::Expression *getBranchPtr() {
    if (this->getIsLiteral()) {
      return nullptr;
    }
    return static_cast<rq::Expression *>(this->_branch_ptr);
  }
  RQ_ALWAYS_INLINE const rq::Expression *getBranchPtr() const {
    if (this->getIsLiteral()) {
      return nullptr;
    }
    return static_cast<rq::Expression *>(this->_branch_ptr);
  }
  RQ_ALWAYS_INLINE rq::Expression *getNextPtr() {
    return static_cast<rq::Expression *>(this->_next_ptr);
  }
  RQ_ALWAYS_INLINE const rq::Expression *getNextPtr() const {
    return static_cast<rq::Expression *>(this->_next_ptr);
  }
  RQ_ALWAYS_INLINE rq::Expression &getBranch() {
    return rq::dereferencePtr(this->getBranchPtr());
  }
  RQ_ALWAYS_INLINE const rq::Expression &getBranch() const {
    return rq::dereferencePtr(this->getBranchPtr());
  }
  RQ_ALWAYS_INLINE rq::Expression &getNext() {
    return rq::dereferencePtr(this->getNextPtr());
  }
  RQ_ALWAYS_INLINE const rq::Expression &getNext() const {
    return rq::dereferencePtr(this->getNextPtr());
  }
  // TODO: get rid of the getLastNext and getLastBranch functions to avoid
  // excessive pointer chasing
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getLastNext() {
    rq::Expression *expression_ptr = this;
    while (expression_ptr->getNextPtr() != nullptr) {
      expression_ptr = expression_ptr->getNextPtr();
    }
    return rq::dereferencePtr(expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getLastNext() const {
    const rq::Expression *expression_ptr = this;
    while (expression_ptr->getNextPtr() != nullptr) {
      expression_ptr = expression_ptr->getNextPtr();
    }
    return rq::dereferencePtr(expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getLastBranch() {
    RQ_ASSERT(this->getHasBranch(), "does not have branch");
    rq::Expression *expression_ptr = this->getBranchPtr();
    while (expression_ptr->getNextPtr() != nullptr) {
      expression_ptr = expression_ptr->getNextPtr();
    }
    return rq::dereferencePtr(expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getLastBranch() const {
    RQ_ASSERT(this->getHasBranch(), "does not have branch");
    const rq::Expression *expression_ptr = this->getBranchPtr();
    while (expression_ptr->getNextPtr() != nullptr) {
      expression_ptr = expression_ptr->getNextPtr();
    }
    return rq::dereferencePtr(expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const char *getLiteralTextPtr() const {
    RQ_ASSERT(this->getIsTextLiteral(), "not a text literal");
    return static_cast<const char *>(this->_branch_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getLiteralText() const {
    return llvm::StringRef(this->getLiteralTextPtr(),
                           this->_literal_branch_text_length);
  }
  RQ_ALWAYS_INLINE void setLiteralText(rq::BumpPtrAllocator &allocator,
                                       llvm::StringRef text) {
    RQ_ASSERT(this->getIsTextLiteral(), "not a text literal");
    RQ_ASSERT(this->_branch_ptr == nullptr, "literal text already set");
    RQ_ASSERT(text.size() <= std::numeric_limits<std::uint16_t>::max(),
              "literal text is too long");
    this->_branch_ptr = const_cast<char *>(allocator.saveString(text).data());
    this->_literal_branch_text_length = static_cast<std::uint16_t>(text.size());
  }
  RQ_ALWAYS_INLINE void replaceLiteralText(rq::BumpPtrAllocator &allocator,
                                           llvm::StringRef text) {
    RQ_ASSERT(this->getIsTextLiteral(), "not a text literal");
    this->_branch_ptr = nullptr;
    this->setLiteralText(allocator, text);
  }
  RQ_ALWAYS_INLINE void setSemantic(rq::Entity &semantic) {
    RQ_ASSERT(this->getKeyword() == rq::Keyword::SEMANTIC_LITERAL,
              "not semantic literal");
    rq::assignSingleValue(this->_branch_ptr, &semantic);
  }
  RQ_ALWAYS_INLINE void setDeclaration(rq::Entity &declaration) {
    RQ_ASSERT(this->getKeyword() == rq::Keyword::DECLARATION_LITERAL,
              "not declaration literal");
    rq::assignSingleValue(this->_branch_ptr, &declaration);
  }
  RQ_ALWAYS_INLINE void setBranch(rq::Expression &branch) {
    RQ_ASSERT(!this->getIsLiteral(), "literal has no branches");
    rq::assignSingleValue(this->_branch_ptr, &branch);
  }
  RQ_ALWAYS_INLINE void setNext(rq::Expression &next) {
    RQ_ASSERT(!this->getHasNext(), "next already set");
    this->_next_ptr = &next;
  }
  RQ_ALWAYS_INLINE void setSemantic(rq::Entity *semantic_ptr) {
    RQ_ASSERT(this->getKeyword() == rq::Keyword::SEMANTIC_LITERAL,
              "not semantic literal");
    rq::assignSingleValue(this->_branch_ptr, semantic_ptr);
  }
  RQ_ALWAYS_INLINE void setBranch(rq::Expression *branch_ptr) {
    RQ_ASSERT(!this->getIsLiteral(), "text literal has no branches");
    rq::assignSingleValue(this->_branch_ptr, branch_ptr);
  }
  RQ_ALWAYS_INLINE void setDeclaration(rq::Entity *declaration_ptr) {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::DECLARATION_LITERAL,
              "not declaration literal");
    rq::assignSingleValue(this->_branch_ptr, declaration_ptr);
  }
  RQ_ALWAYS_INLINE void setNext(rq::Expression *next_ptr) {
    RQ_ASSERT(!this->getHasNext(), "next already set");
    this->_next_ptr = next_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &
  replaceBranch(rq::Expression &branch) {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "semantic literal has no branches");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression &entity = this->getBranch();
    this->_branch_ptr = &branch;
    return llvm::cast<rq::Expression>(entity);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &
  replaceNext(rq::Expression &next) {
    rq::Expression &replaced_next = this->getNext();
    this->_next_ptr = &next;
    return replaced_next;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &
  replaceBranch(rq::Expression *branch_ptr) {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "semantic literal has no branches");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression &entity = this->getBranch();
    this->_branch_ptr = branch_ptr;
    return llvm::cast<rq::Expression>(entity);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &
  replaceNext(rq::Expression *next_ptr) {
    rq::Expression &replaced_next = this->getNext();
    this->_next_ptr = next_ptr;
    return replaced_next;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
  replaceBranchPtr(rq::Expression &branch) {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "semantic literal has no branches");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression *entity_ptr = this->getBranchPtr();
    this->_branch_ptr = &branch;
    return llvm::cast_or_null<rq::Expression>(entity_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
  replaceNextPtr(rq::Expression &next) {
    rq::Expression *replaced_next_ptr = this->getNextPtr();
    this->_next_ptr = &next;
    return replaced_next_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
  replaceBranchPtr(rq::Expression *branch_ptr) {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "semantic literal has no branches");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression *entity_ptr = this->getBranchPtr();
    this->_branch_ptr = branch_ptr;
    return llvm::cast_or_null<rq::Expression>(entity_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
  replaceNextPtr(rq::Expression *next_ptr) {
    rq::Expression *replaced_next_ptr = this->getNextPtr();
    this->_next_ptr = next_ptr;
    return replaced_next_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasSemantic() const {
    return this->getKeyword() == rq::Keyword::SEMANTIC_LITERAL &&
           this->_branch_ptr != nullptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getSemantic() const {
    RQ_ASSERT(this->getHasSemantic(), "missing semantic");
    return rq::dereferencePtr(static_cast<rq::Entity *>(this->_branch_ptr));
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasBranch() const {
    return !this->getIsLiteral() && this->_branch_ptr != nullptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasDeclaration() const {
    return this->getKeyword() == rq::Keyword::DECLARATION_LITERAL &&
           this->_branch_ptr != nullptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasNext() const {
    return this->_next_ptr != nullptr;
  }
  [[nodiscard]] inline rq::Expression &popBranch() {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "is semantic literal");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression &entity = this->getBranch();
    this->_branch_ptr = nullptr;
    return llvm::cast<rq::Expression>(entity);
  }
  [[nodiscard]] inline rq::Expression *popBranchPtr() {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "is semantic literal");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression *entity_ptr = this->getBranchPtr();
    this->_branch_ptr = nullptr;
    return llvm::cast<rq::Expression>(entity_ptr);
  }
  [[nodiscard]] inline rq::Expression &popNext() {
    RQ_ASSERT(this->getHasNext(), "does not have next");
    rq::Expression *old_next_ptr = this->getNextPtr();
    this->_next_ptr = nullptr;
    return rq::dereferencePtr(old_next_ptr);
  }
  [[nodiscard]] inline rq::Expression *popNextPtr() {
    rq::Expression *old_next_ptr = this->getNextPtr();
    this->_next_ptr = nullptr;
    return old_next_ptr;
  }
  [[nodiscard]] inline rq::Expression &mergeAndPopBranch() {
    RQ_ASSERT(this->getKeyword() != rq::Keyword::SEMANTIC_LITERAL,
              "is semantic literal");
    RQ_ASSERT(!this->getIsTextLiteral(), "text literal has no branches");
    rq::Expression &branch = this->popBranch();
    if (this->getHasNext()) {
      rq::Expression &branch_last_next = branch.getLastNext();
      branch_last_next.setNext(this->popNext());
    }
    const bool was_statement = this->getIsStatement();
    const bool was_tag = this->getIsTag();
    const bool was_chain = this->getIsChain();
    const bool was_inserted = this->getIsInserted() || branch.getIsInserted();
    const bool had_situator_error =
        this->getHasSituatorError() || branch.getHasSituatorError();
    this->clearData();
    this->setKeyword(branch.getKeyword());
    if (branch.getIsTextLiteral()) {
      this->_branch_ptr = branch._branch_ptr;
      this->_literal_branch_text_length = branch._literal_branch_text_length;
      branch._branch_ptr = nullptr;
    }
    if (branch.getHasBranch()) {
      this->setBranch(branch.popBranch());
    }
    if (branch.getHasNext()) {
      this->setNext(branch.popNext());
    }
    this->setSource(branch);
    if (was_statement) {
      this->setIsStatement();
    }
    if (was_tag) {
      this->setIsTag();
    }
    if (was_chain) {
      this->setIsChain();
    }
    if (was_inserted) {
      this->setIsInserted();
    }
    if (had_situator_error) {
      this->setHasSituatorError();
    }
    branch.clearData();
    return branch;
  }
  [[nodiscard]] inline rq::Expression &mergeAndPopNext() {
    rq::Expression &next = this->popNext();
    RQ_ASSERT(!this->getHasBranch(), "has branch");
    const bool was_statement = this->getIsStatement();
    const bool was_tag = this->getIsTag();
    const bool was_chain = this->getIsChain();
    const bool was_inserted = this->getIsInserted() || next.getIsInserted();
    const bool had_situator_error =
        this->getHasSituatorError() || next.getHasSituatorError();
    this->clearData();
    this->setKeyword(next.getKeyword());
    if (next.getIsTextLiteral()) {
      this->_branch_ptr = next._branch_ptr;
      this->_literal_branch_text_length = next._literal_branch_text_length;
      next._branch_ptr = nullptr;
    }
    if (next.getHasBranch()) {
      this->setBranch(next.popBranch());
    }
    if (next.getHasNext()) {
      this->setNext(next.popNext());
    }
    this->setSource(next);
    if (was_statement) {
      this->setIsStatement();
    }
    if (was_tag) {
      this->setIsTag();
    }
    if (was_chain) {
      this->setIsChain();
    }
    if (was_inserted) {
      this->setIsInserted();
    }
    if (had_situator_error) {
      this->setHasSituatorError();
    }
    next.clearData();
    return next;
  }
  [[nodiscard]] inline rq::Expression *resolve(rq::Entity &semantic) {
    rq::Expression *branch_ptr = nullptr;
    if (this->getIsTextLiteral()) {
      this->_branch_ptr = nullptr;
      this->_literal_branch_text_length = 0;
    } else if (this->getHasBranch()) {
      branch_ptr = this->popBranchPtr();
    }
    this->changeKeyword(rq::Keyword::SEMANTIC_LITERAL);
    this->setSemantic(semantic);
    return branch_ptr;
  }
  [[nodiscard]] inline rq::Expression &getUnascribed() {
    if (this->getCanBeAscription()) {
      return this->getBranch().getUnascribed();
    }
    return *this;
  }
  [[nodiscard]] inline const rq::Expression &getUnascribed() const {
    if (this->getCanBeAscription()) {
      return this->getBranch().getUnascribed();
    }
    return *this;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Expression>
  getInclusiveNextSubrange() {
    return rq::NextSubrange<rq::Expression>(
        rq::NextIterator<rq::Expression>(this),
        rq::NextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Expression>
  getInclusiveNextSubrange() const {
    return rq::ConstNextSubrange<rq::Expression>(
        rq::ConstNextIterator<rq::Expression>(this),
        rq::ConstNextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Expression>
  getNextSubrange() {
    return rq::NextSubrange<rq::Expression>(
        rq::NextIterator<rq::Expression>(this->getNextPtr()),
        rq::NextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Expression>
  getNextSubrange() const {
    return rq::ConstNextSubrange<rq::Expression>(
        rq::ConstNextIterator<rq::Expression>(this->getNextPtr()),
        rq::ConstNextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Expression>
  getBranchSubrange() {
    return rq::NextSubrange<rq::Expression>(
        rq::NextIterator<rq::Expression>(this->getBranchPtr()),
        rq::NextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Expression>
  getBranchSubrange() const {
    return rq::ConstNextSubrange<rq::Expression>(
        rq::ConstNextIterator<rq::Expression>(this->getBranchPtr()),
        rq::ConstNextIterator<rq::Expression>());
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Expression>
  getConstBranchSubrange() const {
    return rq::ConstNextSubrange<rq::Expression>(
        rq::ConstNextIterator<rq::Expression>(this->getBranchPtr()),
        rq::ConstNextIterator<rq::Expression>());
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr) {
    const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
    const rq::EntityId id = entity.getId();
    return id >= rq::KEYWORD_OFFSET && id < rq::SYMBOL_OFFSET;
  }

  inline void Profile(llvm::FoldingSetNodeID &inout_id) const {
    inout_id.AddInteger(rq::getUnderlyingValue(this->getKeyword()));
    if (this->getIsStatement()) {
      inout_id.AddInteger(1);
    } else {
      inout_id.AddInteger(0);
    }
    if (this->getIsTag()) {
      inout_id.AddInteger(1);
    } else {
      inout_id.AddInteger(0);
    }
    if (this->getHasBranch()) {
      inout_id.Add(this->getBranch());
    } else {
      inout_id.AddInteger(0);
    }
    if (this->getHasNext()) {
      inout_id.Add(this->getNext());
    } else {
      inout_id.AddInteger(0);
    }
    if (this->getIsTextLiteral()) {
      inout_id.AddString(this->getLiteralText());
    } else if (this->getIsLiteral()) {
      inout_id.AddString(this->getSourceText());
    } else {
      inout_id.AddString("");
    }
  }
};

struct Forest final {
  using Self = rq::Forest;

  rq::Expression *_first_ptr{nullptr};
  rq::Expression *_last_ptr{nullptr};

  RQ_ALWAYS_INLINE Forest() = default;
  explicit RQ_ALWAYS_INLINE Forest(rq::Expression &expression)
      : Forest(expression, expression) {}
  RQ_ALWAYS_INLINE Forest(rq::Expression &first, rq::Expression &last)
      : _first_ptr{&first}, _last_ptr{&last} {}

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getFirstPtr() const {
    return this->_first_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getFirstPtr() {
    return this->_first_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getLastPtr() const {
    return this->_last_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getLastPtr() {
    return this->_last_ptr;
  }
};

struct ForestFactory final {
  using Self = rq::ForestFactory;

  rq::Expression *_first_ptr = nullptr;
  rq::Expression *_last_ptr = nullptr;

  ForestFactory() = default;
  ForestFactory(const Self &) = delete;
  ForestFactory(Self &&) = delete;
  ~ForestFactory() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getFirstPtr() {
    return this->_first_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getFirstPtr() const {
    return this->_first_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getLastPtr() {
    return this->_last_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getLastPtr() const {
    return this->_last_ptr;
  }
  RQ_ALWAYS_INLINE void appendTree(rq::Expression &branch) {
    [[unlikely]] if (this->_first_ptr == nullptr) {
      this->_first_ptr = &branch;
      this->_last_ptr = &branch;
      return;
    }
    rq::Expression &previous_last = rq::dereferencePtr(this->_last_ptr);
    previous_last.setNext(branch);
    this->_last_ptr = &branch;
  }
  RQ_ALWAYS_INLINE void appendForest(rq::Forest forest) {
    if (forest.getFirstPtr() == nullptr) {
      return;
    }
    [[unlikely]] if (this->_first_ptr == nullptr) {
      this->_first_ptr = forest.getFirstPtr();
      this->_last_ptr = forest.getLastPtr();
      return;
    }
    rq::Expression &previous_last = rq::dereferencePtr(this->_last_ptr);
    previous_last.setNext(rq::dereferencePtr(forest.getFirstPtr()));
    this->_last_ptr = forest.getLastPtr();
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Forest getForest() {
    if (this->_first_ptr == nullptr) {
      return rq::Forest{};
    }
    rq::Expression &first = rq::dereferencePtr(this->_first_ptr);
    rq::Expression &last = rq::dereferencePtr(this->_last_ptr);
    return rq::Forest{first, last};
  }
};

} // namespace rq
