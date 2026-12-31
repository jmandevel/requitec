#pragma once

#include <rq/allocator.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <limits>
#include <utility>

namespace rq {

[[nodiscard]] inline llvm::StringRef getName(rq::LazyState state) {
  using L = rq::LazyState;
  switch (state) {
  case L::NONE:
    break;
  case L::SURVEYED:
    return "surveyed";
  case L::DECLARING:
    return "declaring";
  case L::DECLARED:
    return "declared";
  case L::IMPLEMENTING:
    return "implementing";
  case L::IMPLEMENTED:
    return "implemented";
  case L::ERROR:
    return "error";
  }
  RQ_UNREACHABLE();
}

[[nodiscard]] inline unsigned getSlotCount(const rq::Symbol &symbol) {
  using S = rq::SymbolKind;
  switch (symbol.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::FLOAT_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::STRING_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::GLYPH_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::RANDOM_SYMBOL_TYPE:
    RQ_UNREACHABLE();
  case S::UNINIT_TYPE:
    RQ_UNREACHABLE();
  case S::INDETERMINATE_TYPE:
    RQ_UNREACHABLE();

  // SEQUENCE TYPES
  case S::WHILST_TYPE:
    return 1;
  case S::DO_TYPE:
    return 1;

  // FIGURATIVE
  case S::UNKNOWN_TYPE:
    RQ_UNREACHABLE();
  case S::INFERENCE_TYPE:
    RQ_UNREACHABLE();
  case S::VOID_TYPE:
    RQ_UNREACHABLE();
  case S::NO_RETURN_TYPE:
    RQ_UNREACHABLE();

  // REFLECTION TYPES
  case S::EXPRESSION_TYPE:
    return 1;
  case S::EXPRESSION_RANGE_TYPE:
    return 1;
  case S::SYMBOL_RANGE_TYPE:
    return 1;

  // FITTING PRIMITIVE TYPES
  case S::FITTING_FSINT_TYPE:
    RQ_UNREACHABLE();
  case S::FITTING_FUINT_TYPE:
    RQ_UNREACHABLE();
  case S::FITTING_LSINT_TYPE:
    RQ_UNREACHABLE();
  case S::FITTING_LUINT_TYPE:
    RQ_UNREACHABLE();

  // PLATFORM PRIMITIVE TYPES
  case S::BOOLEAN_TYPE:
    return 1;
  case S::FLOAT_TYPE:
  case S::HALF_TYPE:
    return 1;
  case S::SINGLE_TYPE:
    return 1;
  case S::DOUBLE_TYPE:
    return 1;
  case S::QUADRUPLE_TYPE:
    return 1;
  case S::SINT_TYPE:
    return 1;
  case S::UINT_TYPE:
    return 1;
  case S::SSIZE_TYPE:
    return 1;
  case S::USIZE_TYPE:
    return 1;
  case S::SINDEX_TYPE:
    return 1;
  case S::UINDEX_TYPE:
    return 1;
  case S::CHAR_TYPE:
    return 1;

  // STANDARD PRIMITIVE TYPE
  case S::BINARY16_TYPE:
    return 1;
  case S::BINARY32_TYPE:
    return 1;
  case S::BINARY64_TYPE:
    return 1;
  case S::BINARY128_TYPE:
    return 1;
  case S::BFLOAT16_TYPE:
    return 1;
  case S::ASCII_TYPE:
    return 1;
  case S::UTF8_TYPE:
    return 1;
  case S::UTF32_TYPE:
    return 1;

  // SCALED PRIMITIVE TYPES
  case S::SCALED_SINT_TYPE:
    return 1;
  case S::SCALED_UINT_TYPE:
    return 1;
  case S::SCALED_FSINT_TYPE:
    return 1;
  case S::SCALED_FUINT_TYPE:
    return 1;
  case S::SCALED_LSINT_TYPE:
    return 1;
  case S::SCALED_LUINT_TYPE:
    return 1;

  // MODIFIERS
  case S::NO_MODIFIER:
    RQ_UNREACHABLE();
  case S::ANCHOR_MODIFIER:
    RQ_UNREACHABLE();
  case S::INITS_MODIFIER:
    RQ_UNREACHABLE();
  case S::FLANK_MODIFIER:
    RQ_UNREACHABLE();
  case S::OPAQUE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PUBLIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPORT_MODIFIER:
    RQ_UNREACHABLE();
  case S::PARTIALLY_MUTABLE_MODIFIER:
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
  case S::STARTUP_MODIFIER:
    RQ_UNREACHABLE();
  case S::SINGLETON_MODIFIER:
    RQ_UNREACHABLE();
  case S::CAPTURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::INLINE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PURE_MODIFIER:
    RQ_UNREACHABLE();
  case S::MANGLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::PACK_MODIFIER:
    RQ_UNREACHABLE();
  case S::LIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::UNLIKELY_MODIFIER:
    RQ_UNREACHABLE();
  case S::DEPRECIATED_MODIFIER:
    RQ_UNREACHABLE();
  case S::EXPERIMENTAL_MODIFIER:
    RQ_UNREACHABLE();
  case S::MOVABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::COPYABLE_MODIFIER:
    RQ_UNREACHABLE();
  case S::VARIADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::POLYADIC_MODIFIER:
    RQ_UNREACHABLE();
  case S::LOCATION_MODIFIER:
    RQ_UNREACHABLE();
  case S::TEMPLATE_MODIFIER:
    RQ_UNREACHABLE();
  case S::CONSTRAINT_MODIFIER:
    RQ_UNREACHABLE();
  case S::AUTO_MODIFIER:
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
  case S::INHERENT_SLICE_MODIFIER:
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
    return 1;
  case S::TYPE_CONCEPT:
    return 1;
  case S::COMTIME_CONCEPT:
    return 1;
  case S::RUNTIME_CONCEPT:
    return 1;
  case S::ANYTIME_CONCEPT:
    return 1;
  case S::ITERATOR_CONCEPT:
    return 1;
  case S::ROUTE_CONCEPT:
    return 1;
  case S::FIGURATIVE_CONCEPT:
    return 1;
  case S::REFLECTION_CONCEPT:
    return 1;
  case S::PRIMITIVE_CONCEPT:
    return 1;
  case S::FITTING_PRIMITIVE_CONCEPT:
    return 1;
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    return 1;
  case S::STANDARD_PRIMITIVE_CONCEPT:
    return 1;
  case S::SCALED_PRIMITIVE_CONCEPT:
    return 1;
  case S::SIGNED_CONCEPT:
    return 1;
  case S::UNSIGNED_CONCEPT:
    return 1;
  case S::INT_CONCEPT:
    return 1;
  case S::EXACT_INT_CONCEPT:
    return 1;
  case S::FAST_INT_CONCEPT:
    return 1;
  case S::LEAST_INT_CONCEPT:
    return 1;
  case S::FLOAT_CONCEPT:
    return 1;
  case S::BINARY_CONCEPT:
    return 1;
  case S::BFLOAT_CONCEPT:
    return 1;
  case S::GLYPH_CONCEPT:
    return 1;
  case S::CONCEPT_CONCEPT:
    return 1;
  case S::SUBSYMBOL_CONCEPT:
    return 1;
  case S::ARRAY_CONCEPT:
    return 1;
  case S::STACK_ARRAY_CONCEPT:
    return 1;
  case S::REF_CONCEPT:
    return 1;
  case S::PTR_CONCEPT:
    return 1;
  case S::SLICE_CONCEPT:
    return 1;
  case S::SPLIT_CONCEPT:
    return 1;
  case S::COMPOSITION_CONCEPT:
    return 1;
  case S::ADAPTION_CONCEPT:
    return 1;
  case S::MODULE_CONCEPT:
    return 1;
  case S::IMPORT_CONCEPT:
    return 1;
  case S::PORTAL_CONCEPT:
    return 1;
  case S::REALIZATION_CONCEPT:
    return 1;
  case S::CONFORMITY_CONCEPT:
    return 1;
  case S::TRIP_CONCEPT:
    return 1;
  case S::JUXT_CONCEPT:
    return 1;
  case S::SEQUENCE_CONCEPT:
    return 1;
  case S::INTERVAL_CONCEPT:
    return 1;
  case S::INFINITE_SEQUENCE_CONCEPT:
    return 1;
  case S::FINITE_SEQUENCE_CONCEPT:
    return 1;
  case S::EAGER_DECLARATION_CONCEPT:
    return 1;
  case S::ANCHOR_CONCEPT:
    return 1;
  case S::ENUMERATOR_CONCEPT:
    return 1;
  case S::VARIABLE_CONCEPT:
    return 1;
  case S::EAGER_VARIABLE_CONCEPT:
    return 1;
  case S::POST_EAGER_VARIABLE_CONCEPT:
    return 1;
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    return 1;
  case S::PARAMETER_CONCEPT:
    return 1;
  case S::SIGNATURE_PARAMETER_CONCEPT:
    return 1;
  case S::LAYOUT_PARAMETER_CONCEPT:
    return 1;
  case S::PARAMETER_LIST_CONCEPT:
    return 1;
  case S::SIGNATURE_CONCEPT:
    return 1;
  case S::LAYOUT_CONCEPT:
    return 1;
  case S::PLACEMENT_CONCEPT:
    return 1;
  case S::SYNONYM_CONCEPT:
    return 1;
  case S::SYMBOL_TABLE_CONCEPT:
    return 1;
  case S::NAMESPACE_CONCEPT:
    return 1;
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    return 1;
  case S::IF_STATEMENT_CONCEPT:
    return 1;
  case S::ELSE_IF_STATEMENT_CONCEPT:
    return 1;
  case S::ELSE_STATEMENT_CONCEPT:
    return 1;
  case S::SWITCH_STATEMENT_CONCEPT:
    return 1;
  case S::CASE_STATEMENT_CONCEPT:
    return 1;
  case S::FOR_STATEMENT_CONCEPT:
    return 1;
  case S::WHILE_STATEMENT_CONCEPT:
    return 1;
  case S::SCOPE_STATEMENT_CONCEPT:
    return 1;
  case S::IMPLEMENTATION_CONCEPT:
    return 1;
  case S::OVERLOAD_CONCEPT:
    return 1;
  case S::SPECIALIZATION_CONCEPT:
    return 1;
  case S::TEMPLATE_CONCEPT:
    return 1;
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::CLASS_OVERLOAD_CONCEPT:
    return 1;
  case S::CLASS_SPECIALIZATION_CONCEPT:
    return 1;
  case S::CLASS_TEMPLATE_CONCEPT:
    return 1;
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::ENUM_OVERLOAD_CONCEPT:
    return 1;
  case S::ENUM_SPECIALIZATION_CONCEPT:
    return 1;
  case S::ENUM_TEMPLATE_CONCEPT:
    return 1;
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::INTERFACE_OVERLOAD_CONCEPT:
    return 1;
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    return 1;
  case S::INTERFACE_TEMPLATE_CONCEPT:
    return 1;
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::ADAPTER_OVERLOAD_CONCEPT:
    return 1;
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    return 1;
  case S::ADAPTER_TEMPLATE_CONCEPT:
    return 1;
  case S::PROC_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::PROC_OVERLOAD_CONCEPT:
    return 1;
  case S::PROC_SPECIALIZATION_CONCEPT:
    return 1;
  case S::PROC_TEMPLATE_CONCEPT:
    return 1;
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    return 1;
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return 1;
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return 1;
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::ALIAS_OVERLOAD_CONCEPT:
    return 1;
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    return 1;
  case S::ALIAS_TEMPLATE_CONCEPT:
    return 1;
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::CONCEPT_OVERLOAD_CONCEPT:
    return 1;
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    return 1;
  case S::CONCEPT_TEMPLATE_CONCEPT:
    return 1;
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    return 1;
  case S::VARIANT_OVERLOAD_CONCEPT:
    return 1;
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    return 1;
  case S::VARIANT_TEMPLATE_CONCEPT:
    return 1;
  case S::ATTRIBUTE_CONCEPT:
    return 1;
  case S::MODIFIER_CONCEPT:
    return 1;
  case S::ANCHOR_MODIFIER_CONCEPT:
    return 1;
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    return 1;
  case S::CONTAINER_MODIFIER_CONCEPT:
    return 1;
  case S::VISIBILITY_MODIFIER_CONCEPT:
    return 1;
  case S::ACCESS_MODIFIER_CONCEPT:
    return 1;
  case S::MUTABILITY_MODIFIER_CONCEPT:
    return 1;
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    return 1;
  case S::DIALECT_MODIFIER_CONCEPT:
    return 1;
  case S::TENURE_MODIFIER_CONCEPT:
    return 1;
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return 1;
  case S::CLOSURE_MODIFIER_CONCEPT:
    return 1;
  case S::LINKAGE_MODIFIER_CONCEPT:
    return 1;
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return 1;
  case S::MANGLE_MODIFIER_CONCEPT:
    return 1;
  case S::PACK_MODIFIER_CONCEPT:
    return 1;
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    return 1;
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return 1;
  case S::MOVABLE_MODIFIER_CONCEPT:
    return 1;
  case S::COPYABLE_MODIFIER_CONCEPT:
    return 1;
  case S::VARIADIC_MODIFIER_CONCEPT:
    return 1;
  case S::POLYADIC_MODIFIER_CONCEPT:
    return 1;
  case S::OFFSET_MODIFIER_CONCEPT:
    return 1;
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return 1;
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    return 1;
  case S::DEDUCTION_MODIFIER_CONCEPT:
    return 1;
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    return 1;
  case S::REQUIRE_MODIFIER_CONCEPT:
    return 1;
  case S::ENSURE_MODIFIER_CONCEPT:
    return 1;
  case S::INHERENT_MODIFIER_CONCEPT:
    return 1;
  case S::QUALIFIER_CONCEPT:
    return 1;
  case S::MUT_QUALIFIER_CONCEPT:
    return 1;
  case S::BOUND_QUALIFIER_CONCEPT:
    return 1;
  case S::ALIGN_QUALIFIER_CONCEPT:
    return 1;
  case S::UNINIT_QUALIFIER_CONCEPT:
    return 1;
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    return 1;
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    return 1;
  case S::ATTACHED_MODIFIER_CONCEPT:
    return 1;
  case S::ATTACHED_QUALIFIER_CONCEPT:
    return 1;

  // VARIADIC ARGUMENTS
  case S::VARIADIC_ARGUMENTS_TYPE:
    return 1;

  // QUALIFIED TYPE
  case S::QUALIFIED_TYPE: {
    const rq::QualifiedType &qtype = llvm::cast<rq::QualifiedType>(symbol);
    const rq::Symbol &type = qtype.getType();
    return rq::getSlotCount(type);
  }

  // WRAP
  case S::WRAP:
    RQ_TODO_IMPLEMENTATION();

  // SUBSYMBOLS
  case S::ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::STACK_ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::REF_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::PTR_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SLICE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPLIT_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::GENERIC_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::COMPOSITION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERVAL_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();

  // MODULES
  case S::MODULE:
    RQ_TODO_IMPLEMENTATION();

  // IMPORTS
  case S::IMPORT:
    RQ_TODO_IMPLEMENTATION();

  // REALIZATION
  case S::REALIZATION:
    RQ_TODO_IMPLEMENTATION();

  // CONFORMITY
  case S::CONFORMITY:
    RQ_TODO_IMPLEMENTATION();

  // JUXT LIST
  case S::JUXT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // TRIP
  case S::TRIP:
    RQ_TODO_IMPLEMENTATION();

  // EAGER DECLARATIONS
  case S::ANCHOR:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUMERATOR:
    RQ_TODO_IMPLEMENTATION();
  case S::POST_EAGER_VARIABLE:
    RQ_TODO_IMPLEMENTATION();
  case S::PRE_EAGER_VARIABLE:
    RQ_TODO_IMPLEMENTATION();

  // PARAMETERS
  case S::SIGNATURE_PARAMETER:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_PARAMETER:
    RQ_TODO_IMPLEMENTATION();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // PLACEMENTS
  case S::PLACEMENT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // SYNONYMS
  case S::SYNONYM_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::IDENTIFIED_SYNONYM_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // SYMBOL TABLES
  case S::C_TABLE:
    RQ_TODO_IMPLEMENTATION();
  case S::NAMESPACE:
    RQ_TODO_IMPLEMENTATION();

  // EAGER SCOPING STATEMENTS
  case S::IF_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_IF_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::SWITCH_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::CASE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::FOR_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::WHILE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::SCOPE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::FOLD_STATEMENT:
    RQ_TODO_IMPLEMENTATION();

  // OVERLOADS
  case S::CLASS_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::PORTAL:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();

  // SPECIALIZATIONS
  case S::CLASS_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();

  // TEMPLATES
  case S::CLASS_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();

  // POLYMORPHS
  case S::CLASS_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();

  case S::LAST:
    RQ_TODO_IMPLEMENTATION();
  }
  RQ_UNREACHABLE();
}

RQ_ALWAYS_INLINE Symbol::Symbol(rq::SymbolKind kind) : Entity(rq::getId(kind)) {
  RQ_ASSERT(rq::getIsInRange(kind), "symbol kind out of range");
}

[[nodiscard]] RQ_ALWAYS_INLINE unsigned Symbol::getSlotCount() const {
  return rq::getSlotCount(*this);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsSymbolKind(entity.getId());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolKind
Symbol::getOuterSymbolKind() const {
  if (this->getIsWrap()) {
    return llvm::cast<rq::Wrap>(*this).getWrapper().getSymbolKind();
  }
  return this->getSymbolKind();
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierCategory
Symbol::getModifierCategory() const {
  if (!this->getIsModifier()) {
    return rq::ModifierCategory::NONE;
  }
  return rq::getCategory(rq::getModifierKind(this->getSymbolKind()));
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierCategory
Symbol::getQualifierCategory() const {
  if (!this->getIsQualifier()) {
    return rq::QualifierCategory::NONE;
  }
  return rq::getCategory(rq::getQualifierKind(this->getSymbolKind()));
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPartialType() const {
  return rq::getIsPartialType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsWrap() const {
  return this->getSymbolKind() == rq::SymbolKind::WRAP;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAny() const { return true; }

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsIterator() const {
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsRoute() const {
  return this->getIsAliasImplementation() || this->getIsPortal();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsFigurative() const {
  return rq::getIsFigurative(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsReflectionType() const {
  return rq::getIsReflectionType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPrimitiveType() const {
  return rq::getIsPrimitiveType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsFittingPrimitiveType() const {
  return rq::getIsFittingPrimitiveType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPlatformPrimitiveType() const {
  return rq::getIsPlatformPrimitiveType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsStandardPrimitiveType() const {
  return rq::getIsStandardPrimitiveType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsScaledPrimitiveType() const {
  return rq::getIsScaledPrimitiveType(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConcept() const {
  return rq::getHasAll(this->getSymbolInfoFlags(),
                       rq::SymbolInfoFlags::BUILTIN_CONCEPT) ||
         this->getIsConceptImplementation();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSubsymbol() const {
  return rq::getIsSubsymbol(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsArray() const {
  using S = rq::SymbolKind;
  S kind = this->getOuterSymbolKind();
  return kind == S::ARRAY_SUBSYMBOL || kind == S::SPECIALIZED_ARRAY_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsStackArray() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::STACK_ARRAY_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsRef() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::REF_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPtr() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::PTR_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSlice() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::SLICE_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSplit() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::SPLIT_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsComposition() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::COMPOSITION_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAdaption() const {
  using S = rq::SymbolKind;
  S kind = this->getOuterSymbolKind();
  return kind == S::ADAPTION_SUBSYMBOL ||
         kind == S::SPECIALIZED_ADAPTION_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsModule() const {
  return this->getSymbolKind() == rq::SymbolKind::MODULE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsImport() const {
  return this->getSymbolKind() == rq::SymbolKind::IMPORT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPortal() const {
  return this->getSymbolKind() == rq::SymbolKind::PORTAL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsRealization() const {
  return this->getSymbolKind() == rq::SymbolKind::REALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConformity() const {
  return this->getSymbolKind() == rq::SymbolKind::CONFORMITY;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsTrip() const {
  return this->getSymbolKind() == rq::SymbolKind::TRIP;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsJuxtType() const {
  return this->getSymbolKind() == rq::SymbolKind::JUXT_TYPE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSequence() const {
  return rq::getIsSequenceSubsymbol(this->getOuterSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsInterval() const {
  return this->getOuterSymbolKind() == rq::SymbolKind::INTERVAL_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsInfiniteSequence() const {
  return this->getOuterSymbolKind() ==
         rq::SymbolKind::INFINITE_SEQUENCE_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsFiniteSequence() const {
  return this->getOuterSymbolKind() ==
         rq::SymbolKind::FINITE_SEQUENCE_SUBSYMBOL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEagerDeclaration() const {
  return rq::getIsEagerDeclaration(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAnchor() const {
  return this->getSymbolKind() == rq::SymbolKind::ANCHOR;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnumerator() const {
  return this->getSymbolKind() == rq::SymbolKind::ENUMERATOR;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariable() const {
  return this->getIsEagerVariable() || this->getIsLazyVariableImplementation();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEagerVariable() const {
  return rq::getIsEagerVariable(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPostEagerVariable() const {
  return this->getSymbolKind() == rq::SymbolKind::POST_EAGER_VARIABLE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPreEagerVariable() const {
  return this->getSymbolKind() == rq::SymbolKind::PRE_EAGER_VARIABLE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsParameter() const {
  return rq::getIsParameter(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSignatureParameter() const {
  return this->getSymbolKind() == rq::SymbolKind::SIGNATURE_PARAMETER;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsLayoutParameter() const {
  return this->getSymbolKind() == rq::SymbolKind::LAYOUT_PARAMETER;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsParameterList() const {
  return rq::getIsParameterList(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSignatureType() const {
  return this->getSymbolKind() == rq::SymbolKind::SIGNATURE_TYPE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsLayoutType() const {
  return this->getSymbolKind() == rq::SymbolKind::LAYOUT_TYPE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPlacementType() const {
  return this->getSymbolKind() == rq::SymbolKind::PLACEMENT_TYPE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSynonymType() const {
  using S = rq::SymbolKind;
  S kind = this->getSymbolKind();
  return kind == S::SYNONYM_TYPE || kind == S::IDENTIFIED_SYNONYM_TYPE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSymbolTable() const {
  return rq::getIsSymbolTable(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsNamespace() const {
  return this->getSymbolKind() == rq::SymbolKind::NAMESPACE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEagerScopingStatement() const {
  return rq::getIsEagerScope(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsIfStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::IF_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsElseIfStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::ELSE_IF_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsElseStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::ELSE_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSwitchStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::SWITCH_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsCaseStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::CASE_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsForStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::FOR_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsWhileStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::WHILE_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsScopeStatement() const {
  return this->getSymbolKind() == rq::SymbolKind::SCOPE_STATEMENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsImplementation() const {
  return rq::getIsImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsOverload() const {
  return rq::getIsOverload(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSpecialization() const {
  return rq::getIsSpecialization(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsTemplate() const {
  return rq::getIsTemplate(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsClassImplementation() const {
  return rq::getIsClassImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsClassOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::CLASS_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsClassSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::CLASS_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsClassTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::CLASS_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnumImplementation() const {
  return rq::getIsEnumImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnumOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::ENUM_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnumSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::ENUM_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnumTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::ENUM_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsInterfaceImplementation() const {
  return rq::getIsInterfaceImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsInterfaceOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::INTERFACE_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsInterfaceSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::INTERFACE_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsInterfaceTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::INTERFACE_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAdapterImplementation() const {
  return rq::getIsAdapterImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAdapterOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::ADAPTER_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAdapterSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::ADAPTER_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAdapterTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::ADAPTER_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsProcImplementation() const {
  return rq::getIsProcImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsProcOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::PROC_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsProcSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::PROC_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsProcTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::PROC_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsLazyVariableImplementation() const {
  return rq::getIsLazyVariableImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsLazyVariableOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::LAZY_VARIABLE_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsLazyVariableSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::LAZY_VARIABLE_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsLazyVariableTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::LAZY_VARIABLE_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAliasImplementation() const {
  return rq::getIsAliasImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAliasOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::ALIAS_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAliasSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::ALIAS_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAliasTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::ALIAS_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConceptImplementation() const {
  return rq::getIsConceptImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConceptOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::CONCEPT_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConceptSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::CONCEPT_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConceptTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::CONCEPT_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariantImplementation() const {
  return rq::getIsVariantImplementation(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariantOverload() const {
  return this->getSymbolKind() == rq::SymbolKind::VARIANT_OVERLOAD;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariantSpecialization() const {
  return this->getSymbolKind() == rq::SymbolKind::VARIANT_SPECIALIZATION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariantTemplate() const {
  return this->getSymbolKind() == rq::SymbolKind::VARIANT_TEMPLATE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAttribute() const {
  return rq::getIsAttribute(this->getSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsModifier() const {
  return rq::getHasAll(this->getSymbolInfoFlags(),
                       rq::SymbolInfoFlags::MODIFIER);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAnchorModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::ANCHOR;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsForkedInitializationModifier() const {
  return this->getModifierCategory() ==
         rq::ModifierCategory::FORKED_INITIALIZER;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsContainerModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::CONTAINER;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVisibilityModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::VISIBIITY;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAccessModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::ACCESS;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsMutabilityModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::MUTABILITY;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsEvaluationTimeModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::EVALUATION_TIME;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsDialectModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::DIALECT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsTenureModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::TENURE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsInitializationTimeModifier() const {
  return this->getModifierCategory() ==
         rq::ModifierCategory::INITIALIZATION_TIME;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsClosureModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::CLOSURE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsLinkageModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::LINKAGE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSideEffectsModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::SIDE_EFFECTS;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsMangleModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::MANGLE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPackModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::PACK;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsBranchTrendModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::BRANCH_TREND;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsSupportNoticeModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::SUPPORT_NOTICE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsMovableModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::MOVING;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsCopyableModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::COPYING;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVariadicModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::VARIADIC;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsPolyadicModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::POLYADIC;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsOffsetModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::OFFSET;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Symbol::getIsLazyDeclarationModifier() const {
  return this->getModifierCategory() ==
         rq::ModifierCategory::LAZY_DECLARATION_KIND;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsConstraintModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::CONSTRAINT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsDeductionModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::DEDUCTION;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsVirtualityModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::VIRTUALITY;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsRequireModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::REQUIRE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsEnsureModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::ENSURE;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsInherentModifier() const {
  return this->getModifierCategory() == rq::ModifierCategory::INHERENT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsQualifier() const {
  return rq::getHasAll(this->getSymbolInfoFlags(),
                       rq::SymbolInfoFlags::QUALIFIER);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsMutQualifier() const {
  return this->getQualifierCategory() == rq::QualifierCategory::MUT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsBoundQualifier() const {
  return this->getQualifierCategory() == rq::QualifierCategory::BOUND;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAlignQualifier() const {
  return this->getQualifierCategory() == rq::QualifierCategory::ALIGN;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsUninitQualifier() const {
  return this->getQualifierCategory() == rq::QualifierCategory::UNINIT;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsTextualQualifier() const {
  return this->getQualifierCategory() == rq::QualifierCategory::TEXTUAL;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAttachedAttribute() const {
  return rq::getHasAll(this->getSymbolInfoFlags(),
                       rq::SymbolInfoFlags::ATTACHED);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAttachedModifier() const {
  return this->getSymbolKind() == rq::SymbolKind::ATTACHED_MODIFIER;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Symbol::getIsAttachedQualifier() const {
  return this->getSymbolKind() == rq::SymbolKind::ATTACHED_QUALIFIER;
}

template <typename ParentParam, rq::SymbolInfoFlags FLAG_PARAM>
template <typename... ParentConstructorArgsNParam>
RQ_ALWAYS_INLINE SimpleBranch<ParentParam, FLAG_PARAM>::SimpleBranch(
    rq::SymbolKind kind, ParentConstructorArgsNParam &&...n_args)
    : Parent(kind, std::forward<ParentConstructorArgsNParam>(n_args)...) {
  RQ_ASSERT(rq::getHasSome(rq::getInfoFlags(kind), FLAG), "not of parent");
}

template <typename ParentParam, rq::SymbolInfoFlags FLAG_PARAM>
[[nodiscard]] RQ_ALWAYS_INLINE bool
SimpleBranch<ParentParam, FLAG_PARAM>::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  const rq::SymbolInfoFlags flags = entity.getSymbolInfoFlags();
  return rq::getHasSome(flags, FLAG);
}

template <typename ParentParam, rq::SymbolKind KIND_PARAM>
template <typename... ParentConstructorArgsNParam>
RQ_ALWAYS_INLINE SimpleLeaf<ParentParam, KIND_PARAM>::SimpleLeaf(
    ParentConstructorArgsNParam &&...n_args)
    : Parent(KIND, std::forward<ParentConstructorArgsNParam>(n_args)...) {}

template <typename ParentParam, rq::SymbolKind KIND_PARAM>
[[nodiscard]] RQ_ALWAYS_INLINE bool
SimpleLeaf<ParentParam, KIND_PARAM>::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(KIND_PARAM);
}

RQ_ALWAYS_INLINE ScaledPrimitiveType::ScaledPrimitiveType(rq::SymbolKind kind,
                                                          unsigned depth)
    : Symbol(kind), _depth(depth) {
  RQ_ASSERT(rq::getIsScaledPrimitiveType(kind), "not scaled primitive type");
  RQ_ASSERT(depth <= rq::MAX_SCALED_PRIMITIVE_DEPTH && depth > 0,
            "invalid depth");
}

[[nodiscard]] RQ_ALWAYS_INLINE unsigned ScaledPrimitiveType::getDepth() const {
  return this->_depth;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ScaledPrimitiveType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsScaledPrimitiveType(entity.getUnsafeSymbolKind());
}

inline void ScaledPrimitiveType::Profile(llvm::FoldingSetNodeID &inout_id,
                                         rq::SymbolKind kind, unsigned depth) {
  inout_id.AddInteger(rq::getUnderlyingValue(kind));
  inout_id.AddInteger(depth);
}

RQ_ALWAYS_INLINE void
ScaledPrimitiveType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  ScaledPrimitiveType::Profile(inout_id, this->getSymbolKind(),
                               this->getDepth());
}

RQ_ALWAYS_INLINE BuiltinConcept::BuiltinConcept(rq::SymbolKind kind)
    : Symbol(kind), _predecessor_ptr(nullptr) {
  RQ_ASSERT(rq::getHasAll(rq::getInfoFlags(kind),
                          rq::SymbolInfoFlags::BUILTIN_CONCEPT),
            "not builtin concept");
}

RQ_ALWAYS_INLINE BuiltinConcept::BuiltinConcept(rq::SymbolKind kind,
                                                rq::Entity &predecessors)
    : Symbol(kind), _predecessor_ptr(&predecessors) {
  RQ_ASSERT(rq::getHasAll(rq::getInfoFlags(kind),
                          rq::SymbolInfoFlags::BUILTIN_CONCEPT),
            "not builtin concept");
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &
BuiltinConcept::getPredecessor() const {
  return rq::dereferencePtr(this->_predecessor_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &BuiltinConcept::getPredecessor() {
  return rq::dereferencePtr(this->_predecessor_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
BuiltinConcept::classof(const rq::Entity *entity_ptr) {
  if (!Symbol::classof(entity_ptr)) {
    return false;
  }
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  rq::SymbolInfoFlags flags = entity.getSymbolInfoFlags();
  return rq::getHasAll(flags, rq::SymbolInfoFlags::BUILTIN_CONCEPT);
}

RQ_ALWAYS_INLINE AttachedAttribute::AttachedAttribute(rq::SymbolKind kind,
                                                      rq::Attribute &attribute,
                                                      rq::Entity &attachment)
    : Symbol(kind), _attribute(attribute), _attachment(attachment) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Attribute &
AttachedAttribute::getAttribute() const {
  return this->_attribute;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Attribute &
AttachedAttribute::getAttribute() {
  return this->_attribute;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &
AttachedAttribute::getAttachment() const {
  return this->_attachment;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &AttachedAttribute::getAttachment() {
  return this->_attachment;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AttachedAttribute::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getHasAll(entity.getSymbolInfoFlags(),
                       rq::SymbolInfoFlags::ATTACHED);
}

RQ_ALWAYS_INLINE AttachedModifier::AttachedModifier(rq::Modifier &modifier,
                                                    rq::Entity &attachment)
    : AttachedAttribute(rq::SymbolKind::ATTACHED_MODIFIER, modifier,
                        attachment) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Modifier &
AttachedModifier::getModifier() const {
  return llvm::cast<rq::Modifier>(this->getAttribute());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Modifier &AttachedModifier::getModifier() {
  return llvm::cast<rq::Modifier>(this->getAttribute());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AttachedModifier::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ATTACHED_MODIFIER);
}

inline void AttachedModifier::Profile(llvm::FoldingSetNodeID &inout_id,
                                      const rq::Modifier &modifier,
                                      const rq::Entity &attachment) {
  inout_id.AddPointer(&modifier);
  inout_id.AddPointer(&attachment);
}

RQ_ALWAYS_INLINE void
AttachedModifier::Profile(llvm::FoldingSetNodeID &inout_id) const {
  AttachedModifier::Profile(inout_id, this->getModifier(),
                            this->getAttachment());
}

RQ_ALWAYS_INLINE AttachedQualifier::AttachedQualifier(rq::Qualifier &qualifier,
                                                      rq::Entity &attachment)
    : AttachedAttribute(rq::SymbolKind::ATTACHED_QUALIFIER, qualifier,
                        attachment) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Qualifier &
AttachedQualifier::getQualifier() const {
  return llvm::cast<rq::Qualifier>(this->getAttribute());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Qualifier &
AttachedQualifier::getQualifier() {
  return llvm::cast<rq::Qualifier>(this->getAttribute());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AttachedQualifier::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ATTACHED_QUALIFIER);
}

inline void AttachedQualifier::Profile(llvm::FoldingSetNodeID &inout_id,
                                       const rq::Qualifier &qualifier,
                                       const rq::Entity &attachment) {
  inout_id.AddPointer(&qualifier);
  inout_id.AddPointer(&attachment);
}

RQ_ALWAYS_INLINE void
AttachedQualifier::Profile(llvm::FoldingSetNodeID &inout_id) const {
  AttachedQualifier::Profile(inout_id, this->getQualifier(),
                             this->getAttachment());
}

RQ_ALWAYS_INLINE QualifiedType::QualifiedType(rq::Symbol &type,
                                              rq::QualifierFuseFlags qualifiers,
                                              unsigned bound,
                                              unsigned alignment)
    : Symbol(rq::SymbolKind::QUALIFIED_TYPE), _type_ptr(&type),
      _qualifier_fuse_flags(qualifiers), _bound(bound), _alignment(alignment) {
  RQ_ASSERT(type.getIsType() || type.getIsConcept(),
            "expected a type or concept");
  RQ_ASSERT(type.getSymbolKind() != rq::SymbolKind::QUALIFIED_TYPE,
            "double qualified type");
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &
QualifiedType::getType() const {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &QualifiedType::getType() {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierFuseFlags
QualifiedType::getFlags() const {
  return this->_qualifier_fuse_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE unsigned QualifiedType::getBound() const {
  return this->_bound;
}

[[nodiscard]] RQ_ALWAYS_INLINE unsigned QualifiedType::getAlignment() const {
  return this->_alignment;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
QualifiedType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::QUALIFIED_TYPE);
}

inline void QualifiedType::Profile(llvm::FoldingSetNodeID &inout_id,
                                   const rq::Symbol &type,
                                   rq::QualifierFuseFlags qualifiers,
                                   unsigned bound, unsigned alignment) {
  inout_id.AddPointer(&type);
  inout_id.AddInteger(rq::getUnderlyingValue(qualifiers));
  inout_id.AddInteger(bound);
  inout_id.AddInteger(alignment);
}

RQ_ALWAYS_INLINE void
QualifiedType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  QualifiedType::Profile(inout_id, this->getType(), this->getFlags(),
                         this->getBound(), this->getAlignment());
}

RQ_ALWAYS_INLINE Wrap::Wrap(rq::Symbol &wrapper, rq::QualifiedType &wrapped)
    : Symbol(rq::SymbolKind::WRAP), _wrapper(wrapper), _wrapped(wrapped) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &Wrap::getWrapper() {
  return this->_wrapper;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &Wrap::getWrapper() const {
  return this->_wrapper;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &Wrap::getWrapped() {
  return this->_wrapped;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
Wrap::getWrapped() const {
  return this->_wrapped;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Wrap::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::WRAP);
}

inline void Wrap::Profile(llvm::FoldingSetNodeID &inout_id,
                          const rq::Symbol &wrapper,
                          const rq::QualifiedType &wrapped) {
  inout_id.AddPointer(&wrapper);
  inout_id.AddPointer(&wrapped);
}

RQ_ALWAYS_INLINE void Wrap::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Wrap::Profile(inout_id, this->getWrapper(), this->getWrapped());
}

RQ_ALWAYS_INLINE
SpecializedArraySubsymbol::SpecializedArraySubsymbol(std::size_t count)
    : Subsymbol(rq::SymbolKind::SPECIALIZED_ARRAY_SUBSYMBOL), count(count) {}

[[nodiscard]] RQ_ALWAYS_INLINE std::size_t
SpecializedArraySubsymbol::getCount() const {
  return this->count;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SpecializedArraySubsymbol::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() ==
         rq::getId(rq::SymbolKind::SPECIALIZED_ARRAY_SUBSYMBOL);
}

inline void SpecializedArraySubsymbol::Profile(llvm::FoldingSetNodeID &inout_id,
                                               std::size_t count) {
  inout_id.AddInteger(count);
}

RQ_ALWAYS_INLINE void
SpecializedArraySubsymbol::Profile(llvm::FoldingSetNodeID &inout_id) const {
  SpecializedArraySubsymbol::Profile(inout_id, this->getCount());
}

RQ_ALWAYS_INLINE SpecializedAdaptionSubsymbol::SpecializedAdaptionSubsymbol(
    rq::Symbol &adapted_type)
    : Subsymbol(rq::SymbolKind::SPECIALIZED_ADAPTION_SUBSYMBOL),
      _adapted_type(adapted_type) {
  RQ_ASSERT(adapted_type.getIsType(), "expected an adapted type");
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &
SpecializedAdaptionSubsymbol::getAdaptedType() const {
  return this->_adapted_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &
SpecializedAdaptionSubsymbol::getAdaptedType() {
  return this->_adapted_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SpecializedAdaptionSubsymbol::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() ==
         rq::getId(rq::SymbolKind::SPECIALIZED_ADAPTION_SUBSYMBOL);
}

inline void
SpecializedAdaptionSubsymbol::Profile(llvm::FoldingSetNodeID &inout_id,
                                      const rq::Symbol &adapted_type) {
  inout_id.AddPointer(&adapted_type);
}

RQ_ALWAYS_INLINE void
SpecializedAdaptionSubsymbol::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Self::Profile(inout_id, this->getAdaptedType());
}

RQ_ALWAYS_INLINE
Realization::Realization(rq::QualifiedType &reciever, rq::Interface &interface)
    : Symbol(rq::SymbolKind::REALIZATION), _reciever(reciever),
      _interface(interface) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
Realization::getReciever() const {
  return this->_reciever;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &Realization::getReciever() {
  return this->_reciever;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Interface &
Realization::getInterface() const {
  return this->_interface;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Interface &Realization::getInterface() {
  return this->_interface;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Realization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::REALIZATION);
}

inline void Realization::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Realization::Profile(inout_id, this->getReciever(), this->getInterface());
}

RQ_ALWAYS_INLINE void Realization::Profile(llvm::FoldingSetNodeID &inout_id,
                                           const rq::QualifiedType &reciever,
                                           const rq::Interface &interface) {
  inout_id.AddPointer(&reciever);
  inout_id.AddPointer(&interface);
}

RQ_ALWAYS_INLINE Conformity::Conformity(rq::Interface &interface,
                                        rq::Adapter &adapter)
    : Symbol(rq::SymbolKind::CONFORMITY), _interface(interface),
      _adapter(adapter) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Interface &
Conformity::getInterface() const {
  return this->_interface;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Interface &Conformity::getInterface() {
  return this->_interface;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Adapter &
Conformity::getAdapter() const {
  return this->_adapter;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Adapter &Conformity::getAdapter() {
  return this->_adapter;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Conformity::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CONFORMITY);
}

inline void Conformity::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Conformity::Profile(inout_id, this->getInterface(), this->getAdapter());
}

RQ_ALWAYS_INLINE void Conformity::Profile(llvm::FoldingSetNodeID &inout_id,
                                          const rq::Interface &interface,
                                          const rq::Adapter &adapter) {
  inout_id.AddPointer(&interface);
  inout_id.AddPointer(&adapter);
}

RQ_ALWAYS_INLINE
JuxtType::JuxtType(rq::NodeList<rq::QualifiedType> &&list)
    : Symbol(rq::SymbolKind::JUXT_TYPE), _type_list(std::move(list)) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListSubrange<rq::QualifiedType>
JuxtType::getItemSubrange() {
  return rq::NodeListSubrange<rq::QualifiedType>(this->_type_list.begin(),
                                                 this->_type_list.end());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::QualifiedType>
JuxtType::getItemSubrange() const {
  return rq::ConstNodeListSubrange<rq::QualifiedType>(this->_type_list.begin(),
                                                      this->_type_list.end());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::QualifiedType>
JuxtType::getConstItemSubrange() const {
  return this->getItemSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
JuxtType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::JUXT_TYPE);
}

inline void JuxtType::Profile(llvm::FoldingSetNodeID &inout_id,
                              const rq::NodeList<rq::QualifiedType> &list) {
  list.Profile(inout_id);
}

RQ_ALWAYS_INLINE void
JuxtType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  JuxtType::Profile(inout_id, this->_type_list);
}

RQ_ALWAYS_INLINE Trip::Trip(rq::NodeList<rq::Entity> &&list)
    : Symbol(rq::SymbolKind::TRIP), _entity_list(std::move(list)) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListSubrange<rq::Entity>
Trip::getItemSubrange() {
  return rq::NodeListSubrange<rq::Entity>(this->_entity_list.begin(),
                                          this->_entity_list.end());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::Entity>
Trip::getItemSubrange() const {
  return rq::ConstNodeListSubrange<rq::Entity>(this->_entity_list.begin(),
                                               this->_entity_list.end());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::Entity>
Trip::getConstItemSubrange() const {
  return this->getItemSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Trip::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::TRIP);
}

inline void Trip::Profile(llvm::FoldingSetNodeID &inout_id,
                          const rq::NodeList<rq::Entity> &list) {
  list.Profile(inout_id);
}

RQ_ALWAYS_INLINE void Trip::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Trip::Profile(inout_id, this->_entity_list);
}

RQ_ALWAYS_INLINE SynonymType::SynonymType(rq::SymbolKind kind,
                                          rq::Symbol &original,
                                          rq::Module &module, std::uint64_t uid)
    : Symbol(kind), _original_ptr(&original), _module_ptr(&module), _uid(uid) {}

RQ_ALWAYS_INLINE
UnidentifiedSynonymType::UnidentifiedSynonymType(rq::Symbol &original,
                                                 rq::Module &module)
    : SynonymType(rq::SymbolKind::SYNONYM_TYPE, original, module,
                  module.acquireSynonymUid()) {}

RQ_ALWAYS_INLINE
IdentifiedSynonymType::IdentifiedSynonymType(rq::Symbol &original,
                                             rq::Module &module,
                                             std::uint64_t uid)
    : SynonymType(rq::SymbolKind::IDENTIFIED_SYNONYM_TYPE, original, module,
                  uid) {
  module.observeSynonymUid(uid);
}

[[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t SynonymType::getUid() const {
  return this->_uid;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &
SynonymType::getModule() const {
  return rq::dereferencePtr(this->_module_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Module &SynonymType::getModule() {
  return rq::dereferencePtr(this->_module_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
UnidentifiedSynonymType::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::SymbolKind::SYNONYM_TYPE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
IdentifiedSynonymType::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() ==
         rq::getId(rq::SymbolKind::IDENTIFIED_SYNONYM_TYPE);
}

[[nodiscard]] inline const rq::Symbol &SynonymType::getOriginal() const {
  return rq::dereferencePtr(this->_original_ptr);
}

[[nodiscard]] inline rq::Symbol &SynonymType::getOriginal() {
  return rq::dereferencePtr(this->_original_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SynonymType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::SYNONYM_TYPE) ||
         entity.getId() == rq::getId(rq::SymbolKind::IDENTIFIED_SYNONYM_TYPE);
}

RQ_ALWAYS_INLINE
SequenceSubsymbol::SequenceSubsymbol(rq::SymbolKind kind,
                                     rq::WhilstKind condition, rq::DoKind step)
    : Subsymbol(kind), _condition(condition), _step(step) {
  using S = rq::SymbolKind;
  RQ_ASSERT(rq::getIsSequenceSubsymbol(kind), "not  sequence");
  RQ_ASSERT(kind != S::INTERVAL_SUBSYMBOL || step == rq::DoKind::INCREMENT,
            "interval must have no step");
  RQ_ASSERT(kind != S::INFINITE_SEQUENCE_SUBSYMBOL ||
                condition == rq::WhilstKind::FOREVER,
            "infinite must have no condition");
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::WhilstKind
SequenceSubsymbol::getCondition() const {
  return this->_condition;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DoKind SequenceSubsymbol::getStep() const {
  return this->_step;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SequenceSubsymbol::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsSequenceSubsymbol(entity.getUnsafeSymbolKind());
}

inline void SequenceSubsymbol::Profile(llvm::FoldingSetNodeID &inout_id) const {
  SequenceSubsymbol::Profile(inout_id, this->getSymbolKind(),
                             this->getCondition(), this->getStep());
}

RQ_ALWAYS_INLINE void
SequenceSubsymbol::Profile(llvm::FoldingSetNodeID &inout_id,
                           rq::SymbolKind kind, rq::WhilstKind condition,
                           rq::DoKind step) {
  inout_id.AddInteger(rq::getUnderlyingValue(kind));
  inout_id.AddInteger(rq::getUnderlyingValue(condition));
  inout_id.AddInteger(rq::getUnderlyingValue(step));
}

RQ_ALWAYS_INLINE
ParameterDetail::ParameterDetail(rq::Name name, rq::QualifiedType &type,
                                 rq::ModifierFuseFlags modifier_fuse_flags,
                                 rq::ParameterInfoFlags param_info_flags,
                                 rq::Entity *default_ptr,
                                 std::optional<unsigned> location)
    : _name(name), _type_ptr(&type), _modifier_fuse_flags(modifier_fuse_flags),
      _param_info_flags(param_info_flags), _default_ptr(default_ptr),
      _location(location) {}

[[nodiscard]] RQ_ALWAYS_INLINE std::optional<unsigned>
ParameterDetail::getLocation() const {
  return this->_location;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name ParameterDetail::getName() const {
  return this->_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
ParameterDetail::getType() const {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &ParameterDetail::getType() {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
ParameterDetail::getModifierFuseFlags() const {
  return this->_modifier_fuse_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterInfoFlags
ParameterDetail::getParameterInfoFlags() const {
  return this->_param_info_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity *
ParameterDetail::getDefaultPtr() const {
  return this->_default_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Entity *ParameterDetail::getDefaultPtr() {
  return this->_default_ptr;
}

RQ_ALWAYS_INLINE
Parameter::Parameter(rq::SymbolKind kind, rq::Parameter *next_ptr,
                     rq::Name name, rq::QualifiedType &type,
                     rq::ModifierFuseFlags modifier_flags,
                     rq::ParameterInfoFlags param_flags,
                     rq::Entity *default_ptr, unsigned location)
    : Symbol(kind), _next_ptr(next_ptr), _name(name), _type_ptr(&type),
      _modifier_fuse_flags(modifier_flags), _param_info_flags(param_flags),
      _default_ptr(default_ptr), _location(location) {
  RQ_ASSERT(rq::getIsParameter(kind), "not parameter");
  RQ_ASSERT(next_ptr == nullptr || next_ptr->getSymbolKind() == kind,
            "mixed parameter kinds");
}

[[nodiscard]] RQ_ALWAYS_INLINE unsigned Parameter::getLocation() const {
  return this->_location;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Parameter *
Parameter::getNextPtr() const {
  return this->_next_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Parameter *Parameter::getNextPtr() {
  return this->_next_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name Parameter::getName() const {
  return this->_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
Parameter::getType() const {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &Parameter::getType() {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
Parameter::getModifierFuseFlags() const {
  return this->_modifier_fuse_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterInfoFlags
Parameter::getParameterFlags() const {
  return this->_param_info_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity *
Parameter::getDefaultPtr() const {
  return this->_default_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Entity *Parameter::getDefaultPtr() {
  return this->_default_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Parameter::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsParameter(entity.getUnsafeSymbolKind());
}

inline void Parameter::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Parameter::Profile(inout_id, this->getSymbolKind(), this->_next_ptr,
                     this->getName(), this->getType(),
                     this->getModifierFuseFlags(), this->getParameterFlags(),
                     this->getDefaultPtr(), this->getLocation());
}

RQ_ALWAYS_INLINE void
Parameter::Profile(llvm::FoldingSetNodeID &inout_id, rq::SymbolKind kind,
                   const rq::Parameter *next_ptr, rq::Name name,
                   const rq::QualifiedType &type,
                   rq::ModifierFuseFlags modifier_fuse_flags,
                   rq::ParameterInfoFlags param_flags,
                   const rq::Entity *default_ptr, unsigned location) {
  inout_id.AddInteger(rq::getUnderlyingValue(kind));
  inout_id.AddPointer(next_ptr);
  inout_id.Add(name);
  inout_id.AddPointer(&type);
  inout_id.AddInteger(rq::getUnderlyingValue(modifier_fuse_flags));
  inout_id.AddInteger(rq::getUnderlyingValue(param_flags));
  inout_id.AddPointer(default_ptr);
  inout_id.AddInteger(location);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ParameterListDetail::getFoundPositionalParametersEnd() const {
  return rq::getHasAll(this->_found_parameter_marks,
                       rq::ParameterInfoFlags::POSITIONAL);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ParameterListDetail::getFoundNonpositionalParametersBegin() const {
  return rq::getHasAll(this->_found_parameter_marks,
                       rq::ParameterInfoFlags::NONPOSITIONAL);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ParameterListDetail::getFoundLockedParametersBegin() const {
  return rq::getHasAll(this->_found_parameter_marks,
                       rq::ParameterInfoFlags::LOCKED);
}

RQ_ALWAYS_INLINE void ParameterListDetail::appendPositionaParametersEnd() {
  RQ_ASSERT(!this->getFoundPositionalParametersEnd(), "already found");
  RQ_ASSERT(!this->getFoundLockedParametersBegin(), "locked already began");
  this->_found_parameter_marks |= rq::ParameterInfoFlags::POSITIONAL;
  this->_flags &= ~rq::ParameterInfoFlags::POSITIONAL;
}

RQ_ALWAYS_INLINE void
ParameterListDetail::appendNonpositionalParametersBegin() {
  RQ_ASSERT(!this->getFoundNonpositionalParametersBegin(), "already found");
  RQ_ASSERT(!this->getFoundLockedParametersBegin(), "locked already began");
  this->_found_parameter_marks |= rq::ParameterInfoFlags::NONPOSITIONAL;
  this->_flags |= rq::ParameterInfoFlags::NONPOSITIONAL;
}

RQ_ALWAYS_INLINE void ParameterListDetail::appendLockedParametersBegin() {
  RQ_ASSERT(!this->getFoundLockedParametersBegin(), "already found");
  this->_found_parameter_marks |= rq::ParameterInfoFlags::LOCKED;
  this->_flags = rq::ParameterInfoFlags::LOCKED;
}

RQ_ALWAYS_INLINE void
ParameterListDetail::appendParameter(rq::Name name, rq::QualifiedType &type,
                                     rq::ModifierFuseFlags modifier_fuse_flags,
                                     rq::Entity *default_ptr,
                                     std::optional<unsigned> location) {
  this->_parameter_detail_list.emplace_back(
      name, type, modifier_fuse_flags, this->_flags, default_ptr, location);
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::ArrayRef<rq::ParameterDetail>
ParameterListDetail::getParameterDetailSpan() const {
  return this->_parameter_detail_list;
}

RQ_ALWAYS_INLINE
ParameterList::ParameterList(rq::SymbolKind kind,
                             rq::Parameter *first_parameter_ptr)
    : Symbol(kind), _first_ptr(first_parameter_ptr) {
  RQ_ASSERT(rq::getIsParameterList(kind), "not parameter list");
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Parameter>
ParameterList::getParameterSubrange() const {
  return rq::ConstNextSubrange<rq::Parameter>(
      rq::ConstNextIterator<rq::Parameter>(this->_first_ptr),
      rq::ConstNextIterator<rq::Parameter>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Parameter>
ParameterList::getConstParameterSubrange() const {
  return rq::ConstNextSubrange<rq::Parameter>(
      rq::ConstNextIterator<rq::Parameter>(this->_first_ptr),
      rq::ConstNextIterator<rq::Parameter>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Parameter>
ParameterList::getParameterSubrange() {
  return rq::NextSubrange<rq::Parameter>(
      rq::NextIterator<rq::Parameter>(this->_first_ptr),
      rq::NextIterator<rq::Parameter>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ParameterList::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsParameterList(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE
SignatureType::SignatureType(rq::Parameter *first_parameter_ptr,
                             rq::QualifiedType &return_type,
                             rq::Name return_name,
                             rq::SignatureParameter *receiver_ptr)
    : ParameterList(rq::SymbolKind::SIGNATURE_TYPE, first_parameter_ptr),
      _return_type_ptr(&return_type), _return_name(return_name),
      _receiver_ptr(receiver_ptr) {
  RQ_ASSERT(first_parameter_ptr == nullptr ||
                first_parameter_ptr->getIsSignatureParameter(),
            "expected signature parameter");
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name SignatureType::getReturnName() const {
  return this->_return_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
SignatureType::getReturnType() const {
  return rq::dereferencePtr(this->_return_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &
SignatureType::getReturnType() {
  return rq::dereferencePtr(this->_return_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SignatureParameter *
SignatureType::getReceiverPtr() const {
  return this->_receiver_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SignatureType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::SIGNATURE_TYPE);
}

inline void SignatureType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  SignatureType::Profile(inout_id, this->_first_ptr, this->getReturnType(),
                         this->_return_name, this->_receiver_ptr);
}

RQ_ALWAYS_INLINE void SignatureType::Profile(
    llvm::FoldingSetNodeID &inout_id, const rq::Parameter *first_parameter_ptr,
    const rq::QualifiedType &return_type, rq::Name return_name,
    const rq::SignatureParameter *receiver_ptr) {
  inout_id.AddPointer(first_parameter_ptr);
  inout_id.AddPointer(&return_type);
  return_name.Profile(inout_id);
  inout_id.AddPointer(receiver_ptr);
}

RQ_ALWAYS_INLINE LayoutType::LayoutType(rq::Parameter *first_parameter_ptr)
    : ParameterList(rq::SymbolKind::LAYOUT_TYPE, first_parameter_ptr) {
  RQ_ASSERT(first_parameter_ptr == nullptr ||
                first_parameter_ptr->getIsLayoutParameter(),
            "expected layout parameter");
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LayoutType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::LAYOUT_TYPE);
}

inline void LayoutType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  LayoutType::Profile(inout_id, this->_first_ptr);
}

RQ_ALWAYS_INLINE void
LayoutType::Profile(llvm::FoldingSetNodeID &inout_id,
                    const rq::Parameter *first_parameter_ptr) {
  inout_id.AddPointer(first_parameter_ptr);
}

RQ_ALWAYS_INLINE
PlacementType::PlacementType(rq::Proc &function)
    : Symbol(rq::SymbolKind::PLACEMENT_TYPE), _proc_ptr(&function) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Proc &PlacementType::getProc() const {
  return rq::dereferencePtr(this->_proc_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Proc &PlacementType::getProc() {
  return rq::dereferencePtr(this->_proc_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
PlacementType::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PLACEMENT_TYPE);
}

inline void PlacementType::Profile(llvm::FoldingSetNodeID &inout_id) const {
  PlacementType::Profile(inout_id, this->getProc());
}

RQ_ALWAYS_INLINE void PlacementType::Profile(llvm::FoldingSetNodeID &inout_id,
                                             const rq::Proc &function) {
  inout_id.AddPointer(&function);
}

RQ_ALWAYS_INLINE Polymorph::Polymorph(rq::SymbolKind kind) : TableMember(kind) {
  RQ_ASSERT(rq::getIsPolymorph(kind), "not polymorph");
}

RQ_ALWAYS_INLINE void Polymorph::setName(rq::Name name) {
  RQ_ASSERT(this->_name.getIsEmpty(), "name already set");
  this->_name = name;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name Polymorph::getName() const {
  return this->_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Polymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsPolymorph(entity.getUnsafeSymbolKind());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Implementation>
Polymorph::getOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation>(
      rq::NextIterator<rq::Implementation>(this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Implementation>
Polymorph::getOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation>(
      rq::ConstNextIterator<rq::Implementation>(this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Implementation>
Polymorph::getConstOverloadSubrange() const {
  return this->getOverloadSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template>
Polymorph::getTemplateSubrange() {
  return rq::NextSubrange<rq::Template>(
      rq::NextIterator<rq::Template>(this->_first_template_ptr),
      rq::NextIterator<rq::Template>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Template>
Polymorph::getTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template>(
      rq::ConstNextIterator<rq::Template>(this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Template>
Polymorph::getConstTemplateSubrange() const {
  return this->getTemplateSubrange();
}

RQ_ALWAYS_INLINE void
ClassPolymorph::addClassTemplate(rq::ClassTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
EnumPolymorph::addEnumTemplate(rq::EnumTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
InterfacePolymorph::addInterfaceTemplate(rq::InterfaceTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
AdapterPolymorph::addAdapterTemplate(rq::AdapterTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
ProcPolymorph::addProcTemplate(rq::ProcTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void LazyVariablePolymorph::addLazyVariableTemplate(
    rq::LazyVariableTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
AliasPolymorph::addAliasOverload(rq::AliasOverload &overload) {
  rq::assignSingleValue(overload._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &overload;
}

RQ_ALWAYS_INLINE void
AliasPolymorph::addAliasTemplate(rq::AliasTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
ConceptPolymorph::addConceptOverload(rq::ConceptOverload &overload) {
  rq::assignSingleValue(overload._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &overload;
}

RQ_ALWAYS_INLINE void
ConceptPolymorph::addConceptTemplate(rq::ConceptTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE void
VariantPolymorph::addConceptOverload(rq::VariantOverload &overload) {
  rq::assignSingleValue(overload._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &overload;
}

RQ_ALWAYS_INLINE void
VariantPolymorph::addVariantTemplate(rq::VariantTemplate &template_) {
  rq::assignSingleValue(template_._next_ptr, this->_first_template_ptr);
  this->_first_template_ptr = &template_;
}

RQ_ALWAYS_INLINE AliasPolymorph::AliasPolymorph()
    : Polymorph(rq::SymbolKind::ALIAS_POLYMORPH) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AliasPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ALIAS_POLYMORPH);
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::AliasOverload>
    AliasPolymorph::getAliasOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::AliasOverload>(
      rq::NextIterator<rq::Implementation, rq::AliasOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::AliasOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::AliasOverload>
    AliasPolymorph::getAliasOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AliasOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::AliasOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AliasOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::AliasOverload>
    AliasPolymorph::getConstAliasOverloadSubrange() const {
  return this->getAliasOverloadSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template, rq::AliasTemplate>
AliasPolymorph::getAliasTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::AliasTemplate>(
      rq::NextIterator<rq::Template, rq::AliasTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::AliasTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::AliasTemplate>
    AliasPolymorph::getAliasTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::AliasTemplate>(
      rq::ConstNextIterator<rq::Template, rq::AliasTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::AliasTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::AliasTemplate>
    AliasPolymorph::getConstAliasTemplateSubrange() const {
  return this->getAliasTemplateSubrange();
}

RQ_ALWAYS_INLINE VariantPolymorph::VariantPolymorph()
    : Polymorph(rq::SymbolKind::VARIANT_POLYMORPH) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
VariantPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::VARIANT_POLYMORPH);
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::VariantOverload>
    VariantPolymorph::getVariantOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::VariantOverload>(
      rq::NextIterator<rq::Implementation, rq::VariantOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::VariantOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::VariantOverload>
    VariantPolymorph::getVariantOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::VariantOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::VariantOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::VariantOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::VariantOverload>
    VariantPolymorph::getConstVariantOverloadSubrange() const {
  return this->getVariantOverloadSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Template, rq::VariantTemplate>
    VariantPolymorph::getVariantTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::VariantTemplate>(
      rq::NextIterator<rq::Template, rq::VariantTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::VariantTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::VariantTemplate>
    VariantPolymorph::getVariantTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::VariantTemplate>(
      rq::ConstNextIterator<rq::Template, rq::VariantTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::VariantTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::VariantTemplate>
    VariantPolymorph::getConstVariantTemplateSubrange() const {
  return this->getVariantTemplateSubrange();
}

RQ_ALWAYS_INLINE ConceptPolymorph::ConceptPolymorph()
    : Polymorph(rq::SymbolKind::CONCEPT_POLYMORPH) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConceptPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CONCEPT_POLYMORPH);
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::ConceptOverload>
    ConceptPolymorph::getConceptOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ConceptOverload>(
      rq::NextIterator<rq::Implementation, rq::ConceptOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::ConceptOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ConceptOverload>
    ConceptPolymorph::getConceptOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ConceptOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::ConceptOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ConceptOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ConceptOverload>
    ConceptPolymorph::getConstConceptOverloadSubrange() const {
  return this->getConceptOverloadSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Template, rq::ConceptTemplate>
    ConceptPolymorph::getConceptTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::ConceptTemplate>(
      rq::NextIterator<rq::Template, rq::ConceptTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::ConceptTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ConceptTemplate>
    ConceptPolymorph::getConceptTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::ConceptTemplate>(
      rq::ConstNextIterator<rq::Template, rq::ConceptTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::ConceptTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ConceptTemplate>
    ConceptPolymorph::getConceptConceptTemplateSubrange() const {
  return this->getConceptTemplateSubrange();
}

RQ_ALWAYS_INLINE ClassPolymorph::ClassPolymorph()
    : Polymorph(rq::SymbolKind::CLASS_POLYMORPH) {}

RQ_ALWAYS_INLINE void
ClassPolymorph::addClassOverload(rq::ClassOverload &class_) {
  rq::assignSingleValue(class_._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &class_;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::ClassOverload>
    ClassPolymorph::getClassOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ClassOverload>(
      rq::NextIterator<rq::Implementation, rq::ClassOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::ClassOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>
    ClassPolymorph::getClassOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::ClassOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ClassOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>
    ClassPolymorph::getConstClassOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::ClassOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ClassOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template, rq::ClassTemplate>
ClassPolymorph::getClassTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::ClassTemplate>(
      rq::NextIterator<rq::Template, rq::ClassTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::ClassTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>
    ClassPolymorph::getClassTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>(
      rq::ConstNextIterator<rq::Template, rq::ClassTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::ClassTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>
    ClassPolymorph::getConstClassTemplateSubrang() const {
  return rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>(
      rq::ConstNextIterator<rq::Template, rq::ClassTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::ClassTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ClassPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CLASS_POLYMORPH);
}

RQ_ALWAYS_INLINE EnumPolymorph::EnumPolymorph()
    : Polymorph(rq::SymbolKind::ENUM_POLYMORPH) {}

RQ_ALWAYS_INLINE void EnumPolymorph::addEnumOverload(rq::EnumOverload &enum_) {
  rq::assignSingleValue(enum_._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &enum_;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::EnumOverload>
    EnumPolymorph::getEnumOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::EnumOverload>(
      rq::NextIterator<rq::Implementation, rq::EnumOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::EnumOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>
    EnumPolymorph::getEnumOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::EnumOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::EnumOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>
    EnumPolymorph::getConstEnumOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::EnumOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::EnumOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template, rq::EnumTemplate>
EnumPolymorph::getEnumTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::EnumTemplate>(
      rq::NextIterator<rq::Template, rq::EnumTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::EnumTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>
    EnumPolymorph::getEnumTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>(
      rq::ConstNextIterator<rq::Template, rq::EnumTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::EnumTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>
    EnumPolymorph::getConstEnumTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>(
      rq::ConstNextIterator<rq::Template, rq::EnumTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::EnumTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EnumPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ENUM_POLYMORPH);
}

RQ_ALWAYS_INLINE InterfacePolymorph::InterfacePolymorph()
    : Polymorph(rq::SymbolKind::INTERFACE_POLYMORPH) {}

RQ_ALWAYS_INLINE void
InterfacePolymorph::addInterfaceOverload(rq::InterfaceOverload &interface) {
  rq::assignSingleValue(interface._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &interface;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::InterfaceOverload>
    InterfacePolymorph::getInterfaceOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::InterfaceOverload>(
      rq::NextIterator<rq::Implementation, rq::InterfaceOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::InterfaceOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>
    InterfacePolymorph::getInterfaceOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>
    InterfacePolymorph::getConstInterfaceOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Template, rq::InterfaceTemplate>
    InterfacePolymorph::getInterfaceTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::InterfaceTemplate>(
      rq::NextIterator<rq::Template, rq::InterfaceTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::InterfaceTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>
    InterfacePolymorph::getInterfaceTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>(
      rq::ConstNextIterator<rq::Template, rq::InterfaceTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::InterfaceTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>
    InterfacePolymorph::getConstInterfaceTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>(
      rq::ConstNextIterator<rq::Template, rq::InterfaceTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::InterfaceTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
InterfacePolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::INTERFACE_POLYMORPH);
}

RQ_ALWAYS_INLINE LazyVariablePolymorph::LazyVariablePolymorph()
    : Polymorph(rq::SymbolKind::LAZY_VARIABLE_POLYMORPH) {}

RQ_ALWAYS_INLINE void LazyVariablePolymorph::addLazyVariableOverload(
    rq::LazyVariableOverload &lazyvariable) {
  rq::assignSingleValue(lazyvariable._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &lazyvariable;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::LazyVariableOverload>
    LazyVariablePolymorph::getLazyVariableOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::LazyVariableOverload>(
      rq::NextIterator<rq::Implementation, rq::LazyVariableOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::LazyVariableOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>
    LazyVariablePolymorph::getLazyVariableOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>
    LazyVariablePolymorph::getConstLazyVariableOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Template, rq::LazyVariableTemplate>
    LazyVariablePolymorph::getLazyVariableTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::LazyVariableTemplate>(
      rq::NextIterator<rq::Template, rq::LazyVariableTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::LazyVariableTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>
    LazyVariablePolymorph::getLazyVariableTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>(
      rq::ConstNextIterator<rq::Template, rq::LazyVariableTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::LazyVariableTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>
    LazyVariablePolymorph::getConstLazyVariableTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>(
      rq::ConstNextIterator<rq::Template, rq::LazyVariableTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::LazyVariableTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyVariablePolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::LAZY_VARIABLE_POLYMORPH);
}

RQ_ALWAYS_INLINE AdapterPolymorph::AdapterPolymorph()
    : Polymorph(rq::SymbolKind::ADAPTER_POLYMORPH) {}

RQ_ALWAYS_INLINE void
AdapterPolymorph::addAdapterOverload(rq::AdapterOverload &adapter) {
  rq::assignSingleValue(adapter._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &adapter;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::AdapterOverload>
    AdapterPolymorph::getAdapterOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::AdapterOverload>(
      rq::NextIterator<rq::Implementation, rq::AdapterOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::AdapterOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>
    AdapterPolymorph::getAdapterOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::AdapterOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AdapterOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>
    AdapterPolymorph::getConstAdapterOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::AdapterOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AdapterOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Template, rq::AdapterTemplate>
    AdapterPolymorph::getAdapterTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::AdapterTemplate>(
      rq::NextIterator<rq::Template, rq::AdapterTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::AdapterTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>
    AdapterPolymorph::getAdapterTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>(
      rq::ConstNextIterator<rq::Template, rq::AdapterTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::AdapterTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>
    AdapterPolymorph::getConstAdapterTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>(
      rq::ConstNextIterator<rq::Template, rq::AdapterTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::AdapterTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AdapterPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ADAPTER_POLYMORPH);
}

RQ_ALWAYS_INLINE ProcPolymorph::ProcPolymorph()
    : Polymorph(rq::SymbolKind::PROC_POLYMORPH) {}

RQ_ALWAYS_INLINE void ProcPolymorph::addProcOverload(rq::ProcOverload &proc) {
  rq::assignSingleValue(proc._next_ptr, this->_first_overload_ptr);
  this->_first_overload_ptr = &proc;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::NextSubrange<rq::Implementation, rq::ProcOverload>
    ProcPolymorph::getProcOverloadSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ProcOverload>(
      rq::NextIterator<rq::Implementation, rq::ProcOverload>(
          this->_first_overload_ptr),
      rq::NextIterator<rq::Implementation, rq::ProcOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>
    ProcPolymorph::getProcOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::ProcOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ProcOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>
    ProcPolymorph::getConstProcOverloadSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>(
      rq::ConstNextIterator<rq::Implementation, rq::ProcOverload>(
          this->_first_overload_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ProcOverload>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template, rq::ProcTemplate>
ProcPolymorph::getProcTemplateSubrange() {
  return rq::NextSubrange<rq::Template, rq::ProcTemplate>(
      rq::NextIterator<rq::Template, rq::ProcTemplate>(
          this->_first_template_ptr),
      rq::NextIterator<rq::Template, rq::ProcTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>
    ProcPolymorph::getProcTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>(
      rq::ConstNextIterator<rq::Template, rq::ProcTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::ProcTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>
    ProcPolymorph::getConstProcTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>(
      rq::ConstNextIterator<rq::Template, rq::ProcTemplate>(
          this->_first_template_ptr),
      rq::ConstNextIterator<rq::Template, rq::ProcTemplate>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ProcPolymorph::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PROC_POLYMORPH);
}

RQ_ALWAYS_INLINE TableMember::TableMember(rq::SymbolKind kind) : Symbol(kind) {
  RQ_ASSERT(rq::getIsTableMember(kind), "not table member");
}

RQ_ALWAYS_INLINE void TableMember::setContainer(rq::SymbolTable &container) {
  rq::assignSingleValue(this->_container_ptr, &container);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *TableMember::getContainerPtr() {
  return this->_container_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *
TableMember::getContainerPtr() const {
  return this->_container_ptr;
}

RQ_ALWAYS_INLINE void TableMember::setModule(rq::Module &module) {
  rq::assignSingleValue(this->_module_ptr, &module);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Module *
TableMember::getModulePtr() const {
  return this->_module_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Module *TableMember::getModulePtr() {
  return this->_module_ptr;
}

RQ_ALWAYS_INLINE void
TableMember::setModifierFuseFlags(rq::ModifierFuseFlags modifier_fuse_flags) {
  RQ_ASSERT(this->_modifier_fuse_flags == rq::ModifierFuseFlags::NONE,
            "flags already set");
  this->_modifier_fuse_flags = modifier_fuse_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
TableMember::getModifierFuseFlags() const {
  return this->_modifier_fuse_flags;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
TableMember::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsTableMember(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Import::Import(rq::Module &imported, rq::Module &module)
    : Symbol(rq::SymbolKind::IMPORT), _imported(imported), _module(module) {}

RQ_ALWAYS_INLINE void Import::addExpression(rq::BumpPtrAllocator &allocator,
                                            rq::Expression &expression) {
  this->_expression_list.insertFront(allocator, expression);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression> &
Import::getExpressionList() {
  return this->_expression_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression>
Import::getExpressionList() const {
  return this->_expression_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &Import::getImported() const {
  return this->_imported;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Module &Import::getImported() {
  return this->_imported;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &Import::getModule() const {
  return this->_module;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Module &Import::getModule() {
  return this->_module;
}

RQ_ALWAYS_INLINE void Import::addPortal(rq::Portal &portal) {
  rq::assignSingleValue(portal._next_ptr, this->_first_portal_ptr);
  this->_first_portal_ptr = &portal;
}

[[nodiscard]] inline rq::NextSubrange<rq::Portal> Import::getPortalSubrange() {
  return rq::NextSubrange<rq::Portal>(
      rq::NextIterator<rq::Portal>(this->_first_portal_ptr),
      rq::NextIterator<rq::Portal>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Portal>
Import::getPortalSubrange() const {
  return rq::ConstNextSubrange<rq::Portal>(
      rq::ConstNextIterator<rq::Portal>(this->_first_portal_ptr),
      rq::ConstNextIterator<rq::Portal>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Portal>
Import::getConstPortalSubrange() const {
  return rq::ConstNextSubrange<rq::Portal>(
      rq::ConstNextIterator<rq::Portal>(this->_first_portal_ptr),
      rq::ConstNextIterator<rq::Portal>());
}

inline void Import::Profile(llvm::FoldingSetNodeID &inout_id,
                            const rq::Module &imported,
                            const rq::Module &module) {
  inout_id.AddPointer(&imported);
  inout_id.AddPointer(&module);
}

inline void Import::Profile(llvm::FoldingSetNodeID &inout_id) const {
  Import::Profile(inout_id, this->_imported, this->_module);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Import::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::IMPORT);
}

RQ_ALWAYS_INLINE EagerDeclaration::EagerDeclaration(rq::SymbolKind kind)
    : TableMember(kind) {}

RQ_ALWAYS_INLINE void EagerDeclaration::setName(rq::Name name) {
  RQ_ASSERT(this->_name.getIsEmpty(), "already set");
  this->_name = name;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name EagerDeclaration::getName() const {
  return this->_name;
}

RQ_ALWAYS_INLINE void EagerDeclaration::setHost(rq::SymbolTable &host) {
  rq::assignSingleValue(this->_host_ptr, &host);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *EagerDeclaration::getHostPtr() {
  return this->_host_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *
EagerDeclaration::getHostPtr() const {
  return this->_host_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EagerDeclaration::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsEagerDeclaration(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Anchor::Anchor() : EagerDeclaration(rq::SymbolKind::ANCHOR) {}

RQ_ALWAYS_INLINE void Anchor::setVessel(rq::EagerScope &scope) {
  rq::assignSingleValue(this->_vessel_ptr, &scope);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EagerScope *Anchor::getVesselPtr() {
  return this->_vessel_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::EagerScope *
Anchor::getVesselPtr() const {
  return this->_vessel_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Anchor::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ANCHOR);
}

RQ_ALWAYS_INLINE Enumerator::Enumerator()
    : EagerDeclaration(rq::SymbolKind::ENUMERATOR) {}

RQ_ALWAYS_INLINE void Enumerator::setWord(rq::ConstantInt &word) {
  rq::assignSingleValue(this->_word_ptr, &word);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantInt *Enumerator::getWordPtr() {
  return this->_word_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantInt *
Enumerator::getWordPtr() const {
  return this->_word_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Enumerator::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ENUMERATOR);
}

RQ_ALWAYS_INLINE EagerVariable::EagerVariable(rq::SymbolKind kind)
    : EagerDeclaration(kind) {
  RQ_ASSERT(rq::getIsEagerVariable(kind), "not eager variable");
}

RQ_ALWAYS_INLINE void EagerVariable::setQualifiedType(rq::QualifiedType &type) {
  rq::assignSingleValue(this->_type_ptr, &type);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *
EagerVariable::getQualifiedTypePtr() {
  return this->_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
EagerVariable::getQualifiedTypePtr() const {
  return this->_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EagerVariable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsEagerVariable(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE PostEagerVariable::PostEagerVariable()
    : EagerVariable(rq::SymbolKind::POST_EAGER_VARIABLE) {}

RQ_ALWAYS_INLINE void PostEagerVariable::setLlvmValue(llvm::Value &llvm_value) {
  rq::assignSingleValue(this->_llvm_value_ptr, &llvm_value);
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::Value *
PostEagerVariable::getLlvmValuePtr() {
  return this->_llvm_value_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const llvm::Value *
PostEagerVariable::getLlvmValuePtr() const {
  return this->_llvm_value_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
PostEagerVariable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::POST_EAGER_VARIABLE);
}

RQ_ALWAYS_INLINE void
EagerVariable::addReflection(rq::PreReflectionValue &reflection) {
  reflection.link(*this, this->_first_reflection_ptr);
  this->_first_reflection_ptr = &reflection;
}

RQ_ALWAYS_INLINE void EagerVariable::invalidateReflections() {
  // NOTE: don't use subrange because destroys links as it goes.
  while (this->_first_reflection_ptr != nullptr) {
    rq::PreReflectionValue &reflection =
        rq::dereferencePtr(this->_first_reflection_ptr);
    this->_first_reflection_ptr = reflection.getNextPtr();
    reflection.invalidate();
  }
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::PreReflectionValue>
EagerVariable::getReflectionSubrange() {
  return {rq::NextIterator<rq::PreReflectionValue>(this->_first_reflection_ptr),
          rq::NextIterator<rq::PreReflectionValue>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
EagerVariable::getReflectionSubrange() const {
  return {rq::ConstNextIterator<rq::PreReflectionValue>(
              this->_first_reflection_ptr),
          rq::ConstNextIterator<rq::PreReflectionValue>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
EagerVariable::getReflectionSubrangeConst() const {
  return this->getReflectionSubrange();
}

RQ_ALWAYS_INLINE PreEagerVariable::PreEagerVariable()
    : EagerVariable(rq::SymbolKind::PRE_EAGER_VARIABLE) {}

RQ_ALWAYS_INLINE void
PreEagerVariable::setValueHandle(rq::ValueMultiHandle handle) {
  RQ_ASSERT(this->_value_handle.getIsEmpty(), "value handle already set");
  this->_value_handle = handle;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ValueMultiHandle
PreEagerVariable::getValueHandle() const {
  return this->_value_handle;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ValueMultiHandle
PreEagerVariable::takeValueHandle() {
  rq::ValueMultiHandle handle = this->_value_handle;
  this->_value_handle = rq::ValueMultiHandle{};
  return handle;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
PreEagerVariable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PRE_EAGER_VARIABLE);
}

RQ_ALWAYS_INLINE SymbolTable::SymbolTable(rq::SymbolKind kind)
    : TableMember(kind) {
  RQ_ASSERT(rq::getIsSymbolTable(kind), "not symbol table");
}

RQ_ALWAYS_INLINE void SymbolTable::setContainer(rq::SymbolTable &container) {
  TableMember::setContainer(container);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *SymbolTable::getContainerPtr() {
  return TableMember::getContainerPtr();
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *
SymbolTable::getContainerPtr() const {
  return TableMember::getContainerPtr();
}

inline void SymbolTable::addMember(rq::BumpPtrAllocator &allocator,
                                   rq::Name name, rq::TableMember &member) {
  auto [it, _] = this->_member_map.try_emplace(name);
  auto &list = it->getSecond();
  list.insertFront(allocator, member);
}

[[nodiscard]] RQ_ALWAYS_INLINE SymbolTable::MemberMap &
SymbolTable::getMemberMap() {
  return this->_member_map;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListRef<rq::TableMember>
SymbolTable::lookupList(rq::Name name) {
  auto found = this->_member_map.find(name);
  if (found == this->_member_map.end()) {
    return {};
  }
  return found->getSecond();
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstNodeListRef<rq::TableMember>
SymbolTable::lookupList(rq::Name name) const {
  auto found = this->_member_map.find(name);
  if (found == this->_member_map.end()) {
    return {};
  }
  return found->getSecond();
}

RQ_ALWAYS_INLINE void
ContainingTableIteratorPolicy::next(State *&inout_state_ptr) const {
  State &state = rq::dereferencePtr(inout_state_ptr);
  inout_state_ptr = state.getContainerPtr();
}

[[nodiscard]] RQ_ALWAYS_INLINE ContainingTableIteratorPolicy::State &
ContainingTableIteratorPolicy::value(State *const &inout_state_ptr) const {
  return rq::dereferencePtr(inout_state_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ContainingTableIteratorPolicy::getIsDone(State *const &inout_state_ptr) const {
  return inout_state_ptr == nullptr;
}

RQ_ALWAYS_INLINE void
ConstContainingTableIteratorPolicy::next(const State *&inout_state_ptr) const {
  const State &state = rq::dereferencePtr(inout_state_ptr);
  inout_state_ptr = state.getContainerPtr();
}

[[nodiscard]] RQ_ALWAYS_INLINE const ConstContainingTableIteratorPolicy::State &
ConstContainingTableIteratorPolicy::value(
    const State *const &inout_state_ptr) const {
  return rq::dereferencePtr(inout_state_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstContainingTableIteratorPolicy::getIsDone(
    const State *const &inout_state_ptr) const {
  return inout_state_ptr == nullptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::Subrange<rq::SymbolTable::InclusiveAscendingIterator>
    SymbolTable::getInclusiveAscendingSubrange() {
  return rq::Subrange<rq::SymbolTable::InclusiveAscendingIterator>(
      rq::SymbolTable::InclusiveAscendingIterator(this),
      rq::SymbolTable::InclusiveAscendingIterator());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::Subrange<rq::SymbolTable::ConstInclusiveAscendingIterator>
    SymbolTable::getInclusiveAscendingSubrange() const {
  return rq::Subrange<rq::SymbolTable::ConstInclusiveAscendingIterator>(
      rq::SymbolTable::ConstInclusiveAscendingIterator(this),
      rq::SymbolTable::ConstInclusiveAscendingIterator());
}

[[nodiscard]] RQ_ALWAYS_INLINE
    rq::Subrange<rq::SymbolTable::ConstInclusiveAscendingIterator>
    SymbolTable::getConstInclusiveAscendingSubrange() const {
  return rq::Subrange<rq::SymbolTable::ConstInclusiveAscendingIterator>(
      rq::SymbolTable::ConstInclusiveAscendingIterator(this),
      rq::SymbolTable::ConstInclusiveAscendingIterator());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SymbolTable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsSymbolTable(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE SymbolicPath::SymbolicPath(rq::SymbolicPath *next_ptr,
                                            rq::Expression &expression,
                                            rq::Name name)
    : _next_ptr(next_ptr), _expression_ptr(&expression), _name(name) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &
SymbolicPath::getExpression() const {
  return rq::dereferencePtr(this->_expression_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &SymbolicPath::getExpression() {
  return rq::dereferencePtr(this->_expression_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name SymbolicPath::getName() const {
  return this->_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolicPath *
SymbolicPath::getNextPtr() const {
  return this->_next_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolicPath *SymbolicPath::getNextPtr() {
  return this->_next_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getName(rq::ModuleKind kind) {
  using MK = rq::ModuleKind;
  switch (kind) {
  case MK::NONE:
    return "none";
  case MK::SOURCE:
    return "source";
  case MK::IMPORT:
    return "import";
  }
  RQ_UNREACHABLE();
}

RQ_ALWAYS_INLINE ModuleDetail::ModuleDetail(rq::ModuleKind kind,
                                            rq::RequiteFileKind file_kind,
                                            llvm::StringRef extensionless_path,
                                            llvm::StringRef buffer)
    : _module_kind(kind), _file_kind(file_kind),
      _extensionless_path(extensionless_path), _buffer(buffer) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModuleKind
ModuleDetail::getModuleKind() const {
  return this->_module_kind;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RequiteFileKind
ModuleDetail::getFileKind() const {
  return this->_file_kind;
}

RQ_ALWAYS_INLINE void
ModuleDetail::setOrChangeExpression(rq::Expression *expression_ptr) {
  this->_expression_ptr = expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
ModuleDetail::getExpressionPtr() const {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
ModuleDetail::getExpressionPtr() {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
ModuleDetail::getExtensionlessPath() const {
  return this->_extensionless_path;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef ModuleDetail::getBuffer() const {
  return this->_buffer;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
ModuleDetail::getOriginalPath() const {
  return this->_original_path;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
ModuleDetail::getOriginalBuffer() const {
  return this->_original_buffer;
}

RQ_ALWAYS_INLINE void ModuleDetail::setOriginalSource(llvm::StringRef path,
                                                      llvm::StringRef buffer) {
  this->_original_path = path;
  this->_original_buffer = buffer;
}

[[nodiscard]] RQ_ALWAYS_INLINE std::vector<rq::Token> &
ModuleDetail::getTokens() {
  return this->_tokens;
}

[[nodiscard]] RQ_ALWAYS_INLINE const std::vector<rq::Token> &
ModuleDetail::getTokens() const {
  return this->_tokens;
}

RQ_ALWAYS_INLINE Module::Module(rq::ModuleDetail &&detail)
    : SymbolTable(rq::SymbolKind::MODULE), _module_kind(detail.getModuleKind()),
      _file_kind(detail.getFileKind()),
      _expression_ptr(detail.getExpressionPtr()),
      _extensionless_path(detail.getExtensionlessPath()),
      _buffer(detail.getBuffer()), _original_path(detail.getOriginalPath()),
      _original_buffer(detail.getOriginalBuffer()) {
  this->setModule(*this);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModuleKind Module::getModuleKind() const {
  return this->_module_kind;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RequiteFileKind Module::getFileKind() const {
  return this->_file_kind;
}

[[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t Module::acquireSynonymUid() {
  if (this->_synonym_uid_generation ==
      std::numeric_limits<std::uint64_t>::max()) {
    RQ_UNREACHABLE();
  }
  return this->_synonym_uid_generation++;
}

RQ_ALWAYS_INLINE void Module::observeSynonymUid(std::uint64_t uid) {
  if (uid >= this->_synonym_uid_generation) {
    if (uid == std::numeric_limits<std::uint64_t>::max()) {
      RQ_UNREACHABLE();
    }
    this->_synonym_uid_generation = uid + 1;
  }
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
Module::getExtensionlessPath() const {
  return this->_extensionless_path;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef Module::getBuffer() const {
  return this->_buffer;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef Module::getOriginalPath() const {
  return this->_original_path;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
Module::getOriginalBuffer() const {
  return this->_original_buffer;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Module::getUsesOriginalSource() const {
  return this->_original_buffer.data() != nullptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
Module::getExpressionPtr() const {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *Module::getExpressionPtr() {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &
Module::getExpression() const {
  return rq::dereferencePtr(this->_expression_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &Module::getExpression() {
  return rq::dereferencePtr(this->_expression_ptr);
}

RQ_ALWAYS_INLINE void Module::addImport(rq::Import &import) {
  for (rq::Import *import_ptr = this->_first_import_ptr; import_ptr != nullptr;
       import_ptr = import_ptr->_next_ptr) {
    if (import_ptr == &import) {
      return;
    }
  }
  rq::assignSingleValue(import._next_ptr, this->_first_import_ptr);
  this->_first_import_ptr = &import;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Import>
Module::getImportSubrange() {
  return rq::NextSubrange<rq::Import>(
      rq::NextIterator<rq::Import>(this->_first_import_ptr),
      rq::NextIterator<rq::Import>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Import>
Module::getImportSubrange() const {
  return rq::ConstNextSubrange<rq::Import>(
      rq::ConstNextIterator<rq::Import>(this->_first_import_ptr),
      rq::ConstNextIterator<rq::Import>());
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Import>
Module::getConstImportSubrange() const {
  return rq::ConstNextSubrange<rq::Import>(
      rq::ConstNextIterator<rq::Import>(this->_first_import_ptr),
      rq::ConstNextIterator<rq::Import>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Module::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::MODULE);
}

RQ_ALWAYS_INLINE CTable::CTable() : SymbolTable(rq::SymbolKind::C_TABLE) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
CTable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::C_TABLE);
}

RQ_ALWAYS_INLINE EagerScope::EagerScope(rq::SymbolKind kind, rq::Module &module)
    : SymbolTable(kind) {
  RQ_ASSERT(rq::getIsEagerScope(kind), "not eager scope");
  this->setModule(module);
}

RQ_ALWAYS_INLINE void EagerScope::setExpression(rq::Expression &expression) {
  rq::assignSingleValue(this->_expression_ptr, &expression);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *EagerScope::getExpressionPtr() {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
EagerScope::getExpressionPtr() const {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EagerScope::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsEagerScope(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE ScopeStatement::ScopeStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::SCOPE_STATEMENT, module) {}

RQ_ALWAYS_INLINE FoldStatement::FoldStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::FOLD_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
FoldStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::FOLD_STATEMENT);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ScopeStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::SCOPE_STATEMENT);
}

RQ_ALWAYS_INLINE WhileStatement::WhileStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::WHILE_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
WhileStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::WHILE_STATEMENT);
}

RQ_ALWAYS_INLINE ForStatement::ForStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::FOR_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ForStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::FOR_STATEMENT);
}

RQ_ALWAYS_INLINE CaseStatement::CaseStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::CASE_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
CaseStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CASE_STATEMENT);
}

RQ_ALWAYS_INLINE SwitchStatement::SwitchStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::SWITCH_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
SwitchStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::SWITCH_STATEMENT);
}

RQ_ALWAYS_INLINE IfStatement::IfStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::IF_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
IfStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::IF_STATEMENT);
}

RQ_ALWAYS_INLINE ElseIfStatement::ElseIfStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::ELSE_IF_STATEMENT, module) {}

[[nodiscard]] bool ElseIfStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ELSE_IF_STATEMENT);
}

RQ_ALWAYS_INLINE ElseStatement::ElseStatement(rq::Module &module)
    : EagerScope(rq::SymbolKind::ELSE_STATEMENT, module) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ElseStatement::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ELSE_STATEMENT);
}

RQ_ALWAYS_INLINE NamedTable::NamedTable(rq::SymbolKind kind)
    : SymbolTable(kind) {
  RQ_ASSERT(rq::getIsNamedTable(kind), "not named table");
}

RQ_ALWAYS_INLINE void NamedTable::setName(rq::Name name) {
  RQ_ASSERT(this->_name.getIsEmpty(), "name already set");
  this->_name = name;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Name NamedTable::getName() const {
  return this->_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
NamedTable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsNamedTable(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Namespace::Namespace()
    : NamedTable(rq::SymbolKind::NAMESPACE) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Namespace::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::NAMESPACE);
}

RQ_ALWAYS_INLINE LazyDeclaration::LazyDeclaration(rq::SymbolKind kind)
    : NamedTable(kind) {
  RQ_ASSERT(rq::getIsLazyDeclaration(kind), "not lazy declaration");
}

RQ_ALWAYS_INLINE void LazyDeclaration::setState(rq::LazyState state) {
  RQ_ASSERT(this->_state < state, "state not progressing");
  this->_state = state;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyState LazyDeclaration::getState() const {
  return this->_state;
}

RQ_ALWAYS_INLINE void
LazyDeclaration::setExpression(rq::Expression &expression) {
  rq::assignSingleValue(this->_expression_ptr, &expression);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *
LazyDeclaration::getExpressionPtr() {
  return this->_expression_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
LazyDeclaration::getExpressionPtr() const {
  return this->_expression_ptr;
}

RQ_ALWAYS_INLINE void LazyDeclaration::setHostTable(rq::SymbolTable &host) {
  rq::assignSingleValue(this->_host_ptr, &host);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *
LazyDeclaration::getHostTablePtr() {
  return this->_host_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *
LazyDeclaration::getHostTablePtr() const {
  return this->_host_ptr;
}

inline void LazyDeclaration::setMangledName(llvm::StringRef mangled_name) {
  RQ_ASSERT(this->_mangled_name.empty(), "mangled name already set");
  RQ_ASSERT(!mangled_name.empty(), "empty mangled name");
  this->_mangled_name = mangled_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef
LazyDeclaration::getMangledName() const {
  return this->_mangled_name;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyDeclaration::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsLazyDeclaration(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Implementation::Implementation(rq::SymbolKind kind)
    : LazyDeclaration(kind) {
  RQ_ASSERT(Implementation::classof(this), "not implementation");
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol *Implementation::getParentPtr() {
  return this->_parent_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol *
Implementation::getParentPtr() const {
  return this->_parent_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Implementation::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Enum::Enum(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsEnumImplementation(kind), "not enum implementation");
}

RQ_ALWAYS_INLINE void
Enum::setUnderlyingType(rq::QualifiedType &underlying_type) {
  rq::assignSingleValue(this->_underlying_type_ptr, &underlying_type);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *Enum::getUnderlyingTypePtr() {
  return this->_underlying_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
Enum::getUnderlyingTypePtr() const {
  return this->_underlying_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Enum::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsEnumImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE EnumOverload::EnumOverload()
    : Enum(rq::SymbolKind::ENUM_OVERLOAD) {}

RQ_ALWAYS_INLINE void
EnumOverload::setParentEnumPolymorph(rq::EnumPolymorph &parent) {
  rq::assignSingleValue(this->_parent_ptr, &parent);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumPolymorph *
EnumOverload::getParentEnumPolymorphPtr() {
  return llvm::cast<rq::EnumPolymorph>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::EnumPolymorph *
EnumOverload::getParentEnumPolymorphPtr() const {
  return llvm::cast<rq::EnumPolymorph>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListRef<rq::Expression *>
EnumOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
EnumOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EnumOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ENUM_OVERLOAD);
}

RQ_ALWAYS_INLINE EnumSpecialization::EnumSpecialization()
    : Enum(rq::SymbolKind::ENUM_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void
EnumSpecialization::setParentEnumTemplate(rq::EnumTemplate &template_) {
  rq::assignSingleValue(this->_parent_ptr, &template_);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumTemplate *
EnumSpecialization::getParentEnumTemplatePtr() {
  return llvm::cast<rq::EnumTemplate>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::EnumTemplate *
EnumSpecialization::getParentEnumTemplatePtr() const {
  return llvm::cast<rq::EnumTemplate>(this->_parent_ptr);
}

RQ_ALWAYS_INLINE void
EnumSpecialization::setTemplateTuple(rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
EnumSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
EnumSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EnumSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ENUM_SPECIALIZATION);
}

RQ_ALWAYS_INLINE
LazyVariable::LazyVariable(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsLazyVariableImplementation(kind),
            "not lazy variable implementation");
}

RQ_ALWAYS_INLINE void LazyVariable::setQualifiedType(rq::QualifiedType &type) {
  rq::assignSingleValue(this->_type_ptr, &type);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *
LazyVariable::getQualifiedTypePtr() {
  return this->_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
LazyVariable::getQualifiedTypePtr() const {
  return this->_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyVariable::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsLazyVariableImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE LazyVariableOverload::LazyVariableOverload()
    : LazyVariable(rq::SymbolKind::LAZY_VARIABLE_OVERLOAD) {}

RQ_ALWAYS_INLINE void LazyVariableOverload::setParentLazyVariablePolymorph(
    rq::LazyVariablePolymorph &parent) {
  rq::assignSingleValue(this->_parent_ptr, &parent);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariablePolymorph *
LazyVariableOverload::getParentPtr() {
  return llvm::cast<rq::LazyVariablePolymorph>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::LazyVariablePolymorph *
LazyVariableOverload::getParentPtr() const {
  return llvm::cast<rq::LazyVariablePolymorph>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
LazyVariableOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
LazyVariableOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyVariableOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::LAZY_VARIABLE_OVERLOAD);
}

RQ_ALWAYS_INLINE LazyVariableSpecialization::LazyVariableSpecialization()
    : LazyVariable(rq::SymbolKind::LAZY_VARIABLE_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void LazyVariableSpecialization::setParentLazyVariableTemplate(
    rq::LazyVariableTemplate &parent) {
  rq::assignSingleValue(this->_parent_ptr, &parent);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableTemplate *
LazyVariableSpecialization::getParentLazyVariableTemplatePtr() {
  return llvm::cast<rq::LazyVariableTemplate>(this->_parent_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::LazyVariableTemplate *
LazyVariableSpecialization::getParentLazyVariableTemplatePtr() const {
  return llvm::cast<rq::LazyVariableTemplate>(this->_parent_ptr);
}

RQ_ALWAYS_INLINE void LazyVariableSpecialization::setTemplateTuple(
    rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
LazyVariableSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
LazyVariableSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyVariableSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() ==
         rq::getId(rq::SymbolKind::LAZY_VARIABLE_SPECIALIZATION);
}

RQ_ALWAYS_INLINE
Adapter::Adapter(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsAdapterImplementation(kind), "not adapter implementation");
}

RQ_ALWAYS_INLINE void Adapter::setRealization(rq::Realization &realization) {
  rq::assignSingleValue(this->_realization_ptr, &realization);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Realization *Adapter::getRealizationPtr() {
  return this->_realization_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Realization *
Adapter::getRealizationPtr() const {
  return this->_realization_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Adapter::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsAdapterImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE AdapterOverload::AdapterOverload()
    : Adapter(rq::SymbolKind::ADAPTER_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
AdapterOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
AdapterOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AdapterOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ADAPTER_OVERLOAD);
}

RQ_ALWAYS_INLINE AdapterSpecialization::AdapterSpecialization()
    : Adapter(rq::SymbolKind::ADAPTER_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void AdapterSpecialization::setTemplateTuple(
    rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
AdapterSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
AdapterSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AdapterSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ADAPTER_SPECIALIZATION);
}

RQ_ALWAYS_INLINE
Interface::Interface(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsInterfaceImplementation(kind),
            "not interface implementation");
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Interface::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsInterfaceImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE InterfaceOverload::InterfaceOverload()
    : Interface(rq::SymbolKind::INTERFACE_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
InterfaceOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
InterfaceOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
InterfaceOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::INTERFACE_OVERLOAD);
}

RQ_ALWAYS_INLINE InterfaceSpecialization::InterfaceSpecialization()
    : Interface(rq::SymbolKind::INTERFACE_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void InterfaceSpecialization::setTemplateTuple(
    rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
InterfaceSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
InterfaceSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
InterfaceSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::INTERFACE_SPECIALIZATION);
}

RQ_ALWAYS_INLINE Class::Class(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsClassImplementation(kind), "not class implementation");
}

RQ_ALWAYS_INLINE void Class::setBestLayout(rq::QualifiedType &best) {
  RQ_ASSERT(best.getType().getSymbolKind() == rq::SymbolKind::UNKNOWN_TYPE ||
                best.getType().getSymbolKind() == rq::SymbolKind::LAYOUT_TYPE,
            "invalid symbol for layout");
  rq::assignSingleValue(this->_best_layout_ptr, &best);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *Class::getBestLayoutPtr() {
  return this->_best_layout_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
Class::getBestLayoutPtr() const {
  return this->_best_layout_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Class::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsClassImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE ClassOverload::ClassOverload()
    : Class(rq::SymbolKind::CLASS_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
ClassOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
ClassOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

RQ_ALWAYS_INLINE void ClassOverload::changeBestLayout(rq::QualifiedType &best) {
  RQ_ASSERT(best.getType().getSymbolKind() == rq::SymbolKind::UNKNOWN_TYPE ||
                best.getType().getSymbolKind() == rq::SymbolKind::LAYOUT_TYPE,
            "invalid symbol for layout");
  rq::QualifiedType &prev_best = rq::dereferencePtr(this->_best_layout_ptr);
  RQ_ASSERT(prev_best.getType().getSymbolKind() != rq::SymbolKind::LAYOUT_TYPE,
            "prev best is already a layout type");
  RQ_ASSERT(best.getType().getSymbolKind() == rq::SymbolKind::LAYOUT_TYPE ||
                (best.getBound() <= prev_best.getBound()),
            "updating best layout with larger bound");
  rq::replaceValue(this->_best_layout_ptr, &best);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ClassOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CLASS_OVERLOAD);
}

RQ_ALWAYS_INLINE ClassSpecialization::ClassSpecialization()
    : Class(rq::SymbolKind::CLASS_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void
ClassSpecialization::setTemplateTuple(rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
ClassSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
ClassSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ClassSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CLASS_SPECIALIZATION);
}

RQ_ALWAYS_INLINE
Proc::Proc(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsProcImplementation(kind), "not proc implementation");
}

RQ_ALWAYS_INLINE void Proc::setSignatureType(rq::SignatureType &signature) {
  rq::assignSingleValue(this->_signature_type_ptr, &signature);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SignatureType *Proc::getSignatureTypePtr() {
  return this->_signature_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SignatureType *
Proc::getSignatureTypePtr() const {
  return this->_signature_type_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Proc::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsProcImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE ProcOverload::ProcOverload()
    : Proc(rq::SymbolKind::PROC_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
ProcOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
ProcOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ProcOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PROC_OVERLOAD);
}

RQ_ALWAYS_INLINE ProcSpecialization::ProcSpecialization()
    : Proc(rq::SymbolKind::PROC_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void
ProcSpecialization::setTemplateTuple(rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
ProcSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
ProcSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ProcSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PROC_SPECIALIZATION);
}

RQ_ALWAYS_INLINE Route::Route(rq::SymbolKind kind) : Implementation(kind) {}

RQ_ALWAYS_INLINE void Route::setSymbolicPath(rq::SymbolicPath &symbolic_path) {
  rq::assignSingleValue(this->_path_ptr, &symbolic_path);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolicPath *Route::getSymbolicPathPtr() {
  return this->_path_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolicPath *
Route::getSymbolicPathPtr() const {
  return this->_path_ptr;
}

[[nodiscard]] rq::NextSubrange<rq::SymbolicPath>
Route::getSymbolicPathSubrange() {
  return rq::NextSubrange<rq::SymbolicPath>(
      rq::NextIterator<rq::SymbolicPath>(this->_path_ptr),
      rq::NextIterator<rq::SymbolicPath>(nullptr));
}

[[nodiscard]] rq::ConstNextSubrange<rq::SymbolicPath>
Route::getSymbolicPathSubrange() const {
  return rq::ConstNextSubrange<rq::SymbolicPath>(
      rq::ConstNextIterator<rq::SymbolicPath>(this->_path_ptr),
      rq::ConstNextIterator<rq::SymbolicPath>(nullptr));
}

[[nodiscard]] rq::ConstNextSubrange<rq::SymbolicPath>
Route::getConstSymbolicPathSubrange() const {
  return rq::ConstNextSubrange<rq::SymbolicPath>(
      rq::ConstNextIterator<rq::SymbolicPath>(this->_path_ptr),
      rq::ConstNextIterator<rq::SymbolicPath>(nullptr));
}

[[nodiscard]] inline rq::SymbolTable *Route::getDerivedRouteStartPtr() {
  if (llvm::isa<rq::Alias>(this)) {
    return this->getContainerPtr();
  } else if (llvm::isa<rq::Portal>(this)) {
    rq::Portal &portal = llvm::cast<rq::Portal>(*this);
    if (portal.getImportPtr() == nullptr) {
      return nullptr;
    }
    rq::Import &import = rq::dereferencePtr(portal.getImportPtr());
    return &import.getImported();
  }
  return nullptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Route::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsRouteImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE Alias::Alias(rq::SymbolKind kind) : Route(kind) {
  RQ_ASSERT(rq::getIsAliasImplementation(kind), "not alias implementation");
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Alias::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsAliasImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE AliasOverload::AliasOverload()
    : Alias(rq::SymbolKind::ALIAS_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
AliasOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
AliasOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AliasOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ALIAS_OVERLOAD);
}

RQ_ALWAYS_INLINE AliasSpecialization::AliasSpecialization()
    : Alias(rq::SymbolKind::ALIAS_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void
AliasSpecialization::setTemplateTuple(rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
AliasSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
AliasSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AliasSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ALIAS_SPECIALIZATION);
}

RQ_ALWAYS_INLINE Portal::Portal() : Route(rq::SymbolKind::PORTAL) {}

RQ_ALWAYS_INLINE void Portal::setImport(rq::Import &import) {
  rq::assignSingleValue(this->_import_ptr, &import);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Import *Portal::getImportPtr() const {
  return this->_import_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Import *Portal::getImportPtr() {
  return this->_import_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Portal::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PORTAL);
}

RQ_ALWAYS_INLINE
Concept::Concept(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsConceptImplementation(kind), "not concept implementation");
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Concept::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsConceptImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE ConceptOverload::ConceptOverload()
    : Concept(rq::SymbolKind::CONCEPT_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
ConceptOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
ConceptOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConceptOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CONCEPT_OVERLOAD);
}

RQ_ALWAYS_INLINE ConceptSpecialization::ConceptSpecialization()
    : Concept(rq::SymbolKind::CONCEPT_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void ConceptSpecialization::setTemplateTuple(
    rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
ConceptSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
ConceptSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConceptSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CONCEPT_SPECIALIZATION);
}

RQ_ALWAYS_INLINE
Variant::Variant(rq::SymbolKind kind) : Implementation(kind) {
  RQ_ASSERT(rq::getIsVariantImplementation(kind), "not variant implementation");
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Variant::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsVariantImplementation(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE VariantOverload::VariantOverload()
    : Variant(rq::SymbolKind::VARIANT_OVERLOAD) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
VariantOverload::getPrototypeExpressionPtrList() {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
VariantOverload::getPrototypeExpressionPtrList() const {
  return this->_prototype_expression_ptr_list;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
VariantOverload::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::VARIANT_OVERLOAD);
}

RQ_ALWAYS_INLINE VariantSpecialization::VariantSpecialization()
    : Variant(rq::SymbolKind::VARIANT_SPECIALIZATION) {}

RQ_ALWAYS_INLINE void VariantSpecialization::setTemplateTuple(
    rq::ConstantArrayValue &template_tuple) {
  rq::assignSingleValue(this->_template_tuple_ptr, &template_tuple);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *
VariantSpecialization::getTemplateTuplePtr() {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
VariantSpecialization::getTemplateTuplePtr() const {
  return this->_template_tuple_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
VariantSpecialization::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::VARIANT_SPECIALIZATION);
}

RQ_ALWAYS_INLINE Template::Template(rq::SymbolKind kind)
    : LazyDeclaration(kind) {
  RQ_ASSERT(rq::getIsTemplate(kind), "not template");
}

RQ_ALWAYS_INLINE void Template::setLayout(rq::LayoutType &layout) {
  rq::assignSingleValue(this->_layout_ptr, &layout);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LayoutType *Template::getLayoutPtr() {
  return this->_layout_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::LayoutType *
Template::getLayoutPtr() const {
  return this->_layout_ptr;
}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation>
Template::getSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation>(
      rq::NextIterator<rq::Implementation>(this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation>
Template::getSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation>(
      rq::ConstNextIterator<rq::Implementation>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation>
Template::getConstSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation>(
      rq::ConstNextIterator<rq::Implementation>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Template::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return rq::getIsTemplate(entity.getUnsafeSymbolKind());
}

RQ_ALWAYS_INLINE EnumTemplate::EnumTemplate()
    : Template(rq::SymbolKind::ENUM_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::EnumSpecialization>
EnumTemplate::getEnumSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::EnumSpecialization>(
      rq::NextIterator<rq::Implementation, rq::EnumSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::EnumSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::EnumSpecialization>
EnumTemplate::getEnumSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::EnumSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::EnumSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::EnumSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::EnumSpecialization>
EnumTemplate::getConstEnumSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::EnumSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::EnumSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::EnumSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
EnumTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ENUM_TEMPLATE);
}

RQ_ALWAYS_INLINE ClassTemplate::ClassTemplate()
    : Template(rq::SymbolKind::CLASS_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::ClassSpecialization>
ClassTemplate::getClassSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ClassSpecialization>(
      rq::NextIterator<rq::Implementation, rq::ClassSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::ClassSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ClassSpecialization>
ClassTemplate::getClassSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ClassSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::ClassSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ClassSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ClassSpecialization>
ClassTemplate::getConstClassSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ClassSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::ClassSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ClassSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ClassTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CLASS_TEMPLATE);
}

RQ_ALWAYS_INLINE InterfaceTemplate::InterfaceTemplate()
    : Template(rq::SymbolKind::INTERFACE_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::InterfaceSpecialization>
InterfaceTemplate::getInterfaceSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::InterfaceSpecialization>(
      rq::NextIterator<rq::Implementation, rq::InterfaceSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::InterfaceSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::InterfaceSpecialization>
InterfaceTemplate::getInterfaceSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::InterfaceSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::InterfaceSpecialization>
InterfaceTemplate::getConstInterfaceSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::InterfaceSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::InterfaceSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
InterfaceTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::INTERFACE_TEMPLATE);
}

RQ_ALWAYS_INLINE LazyVariableTemplate::LazyVariableTemplate()
    : Template(rq::SymbolKind::LAZY_VARIABLE_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::LazyVariableSpecialization>
LazyVariableTemplate::getLazyVariableTemplateSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::LazyVariableSpecialization>(
      rq::NextIterator<rq::Implementation, rq::LazyVariableSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::LazyVariableSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::LazyVariableSpecialization>
LazyVariableTemplate::getLazyVariableTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation,
                               rq::LazyVariableSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation,
                            rq::LazyVariableSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::LazyVariableSpecialization>
LazyVariableTemplate::getConstLazyVariableTemplateSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation,
                               rq::LazyVariableSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::LazyVariableSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation,
                            rq::LazyVariableSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
LazyVariableTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::LAZY_VARIABLE_TEMPLATE);
}

RQ_ALWAYS_INLINE AdapterTemplate::AdapterTemplate()
    : Template(rq::SymbolKind::ADAPTER_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::AdapterSpecialization>
AdapterTemplate::getAdapterSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::AdapterSpecialization>(
      rq::NextIterator<rq::Implementation, rq::AdapterSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::AdapterSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::AdapterSpecialization>
AdapterTemplate::getAdapterSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AdapterSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::AdapterSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AdapterSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::AdapterSpecialization>
AdapterTemplate::getConstAdapterSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AdapterSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::AdapterSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AdapterSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AdapterTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ADAPTER_TEMPLATE);
}

RQ_ALWAYS_INLINE ProcTemplate::ProcTemplate()
    : Template(rq::SymbolKind::PROC_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::ProcSpecialization>
ProcTemplate::getProcSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ProcSpecialization>(
      rq::NextIterator<rq::Implementation, rq::ProcSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::ProcSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ProcSpecialization>
ProcTemplate::getProcSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ProcSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::ProcSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ProcSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ProcSpecialization>
ProcTemplate::getConstProcSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ProcSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::ProcSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ProcSpecialization>());
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ProcTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::PROC_TEMPLATE);
}

RQ_ALWAYS_INLINE AliasTemplate::AliasTemplate()
    : Template(rq::SymbolKind::ALIAS_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::AliasSpecialization>
AliasTemplate::getAliasSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::AliasSpecialization>(
      rq::NextIterator<rq::Implementation, rq::AliasSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::AliasSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::AliasSpecialization>
AliasTemplate::getAliasSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::AliasSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::AliasSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::AliasSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::AliasSpecialization>
AliasTemplate::getConstAliasSpecializationSubrange() const {
  return this->getAliasSpecializationSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
AliasTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::ALIAS_TEMPLATE);
}

RQ_ALWAYS_INLINE ConceptTemplate::ConceptTemplate()
    : Template(rq::SymbolKind::CONCEPT_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::ConceptSpecialization>
ConceptTemplate::getConceptSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::ConceptSpecialization>(
      rq::NextIterator<rq::Implementation, rq::ConceptSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::ConceptSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ConceptSpecialization>
ConceptTemplate::getConceptSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::ConceptSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::ConceptSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::ConceptSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::ConceptSpecialization>
ConceptTemplate::getConstConceptSpecializationSubrange() const {
  return this->getConceptSpecializationSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConceptTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::CONCEPT_TEMPLATE);
}

RQ_ALWAYS_INLINE VariantTemplate::VariantTemplate()
    : Template(rq::SymbolKind::VARIANT_TEMPLATE) {}

[[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                      rq::VariantSpecialization>
VariantTemplate::getVariantSpecializationSubrange() {
  return rq::NextSubrange<rq::Implementation, rq::VariantSpecialization>(
      rq::NextIterator<rq::Implementation, rq::VariantSpecialization>(
          this->_first_specialization_ptr),
      rq::NextIterator<rq::Implementation, rq::VariantSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::VariantSpecialization>
VariantTemplate::getVariantSpecializationSubrange() const {
  return rq::ConstNextSubrange<rq::Implementation, rq::VariantSpecialization>(
      rq::ConstNextIterator<rq::Implementation, rq::VariantSpecialization>(
          this->_first_specialization_ptr),
      rq::ConstNextIterator<rq::Implementation, rq::VariantSpecialization>());
}

[[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                           rq::VariantSpecialization>
VariantTemplate::getConstVariantSpecializationSubrange() const {
  return this->getVariantSpecializationSubrange();
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
VariantTemplate::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::SymbolKind::VARIANT_TEMPLATE);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Local::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getIsLocal();
}

} // namespace rq
