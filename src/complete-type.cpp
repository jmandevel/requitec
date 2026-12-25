#include "rq/entity.hpp"
#include "rq/symbols.hpp"
#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallVector.h>

namespace rq {

[[nodiscard]] rq::QualifiedType *
Generator::completeQualifiedType(rq::QualifiedType &qtype) {
  using S = rq::SymbolKind;
  rq::Symbol &type = qtype.getType();
  switch (type.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    return &this->getContext().acquireSIntQtype(qtype.getFlags(),
                                                qtype.getMargin());
  case S::FLOAT_LITERAL_TYPE:
    return &this->getContext().acquireSingleQtype(qtype.getFlags(),
                                                  qtype.getMargin());
  case S::STRING_LITERAL_TYPE:
    return &this->getContext().acquireUtf8SliceQtype(
        qtype.getFlags() | rq::QualifierFuseFlags::TEXTUAL, qtype.getMargin());
  case S::GLYPH_LITERAL_TYPE:
    return &this->getContext().acquireUtf32Qtype(qtype.getFlags(),
                                                 qtype.getMargin());
  case S::RANDOM_SYMBOL_TYPE:
    return &this->getContext().acquireAnyQtype(qtype.getFlags(),
                                               qtype.getMargin());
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
    RQ_UNHANDLED_ERROR("fitting primitive type binding");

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
  case S::SPLIT_MODIFIER:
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

  // QUALIFIERS
  case S::NO_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::PARTIAL_MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::MUT_QUALIFIER:
    RQ_UNREACHABLE();
  case S::NO_MARGIN_QUALIFIER:
    RQ_UNREACHABLE();
  case S::MARGIN_QUALIFIER:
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
  case S::QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::MUT_QUALIFIER_CONCEPT:
    [[fallthrough]];
  case S::MARGIN_QUALIFIER_CONCEPT:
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
  case S::PARAMETER:
    RQ_UNREACHABLE();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    return &qtype;
  case S::LAYOUT_TYPE:
    return &qtype;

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
      complete_wrap, qtype.getFlags(), qtype.getMargin());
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
      complete_juxt, qtype.getFlags(), qtype.getMargin());
  return &complete_qtype;
}

} // namespace rq
