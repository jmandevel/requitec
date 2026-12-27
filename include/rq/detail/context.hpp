#pragma once

#include "rq/constants.hpp"
#include "rq/expressions.hpp"
#include <rq/context.hpp>
#include <rq/symbols.hpp>

#include <llvm/ADT/STLExtras.h>

#include <algorithm>

namespace rq {

[[nodiscard]] RQ_ALWAYS_INLINE rq::WhilstType &Context::acquireWhilstType() {
  return this->_whilst_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DoType &Context::acquireDoType() {
  return this->_do_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IntegerLiteralType &
Context::acquireIntegerLiteralType() {
  return this->_integer_literal_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FloatLiteralType &
Context::acquireFloatLiteralType() {
  return this->_float_literal_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::StringLiteralType &
Context::acquireStringLiteralType() {
  return this->_string_literal_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::GlyphLiteralType &
Context::acquireGlyphLiteralType() {
  return this->_glyph_literal_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RandomSymbolType &
Context::acquireRandomSymbolType() {
  return this->_random_symbol_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UninitType &Context::acquireUninitType() {
  return this->_uninit_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IndeterminateType &
Context::acquireIndeterminateType() {
  return this->_indeterminate_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UnknownType &Context::acquireUnknownType() {
  return this->_unknown_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InferenceType &
Context::acquireInferenceType() {
  return this->_inference_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VoidType &Context::acquireVoidType() {
  return this->_void_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoReturnType &
Context::acquireNoReturnType() {
  return this->_no_return_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ExpressionType &
Context::acquireExpressionType() {
  return this->_expression_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ExpressionRangeType &
Context::acquireExpressionRangeType() {
  return this->_expression_range_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolRangeType &
Context::acquireSymbolRangeType() {
  return this->_symbol_range_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FittingFSIntType &
Context::acquireFittingFSIntType() {
  return this->_fitting_fsint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FittingFUIntType &
Context::acquireFittingFUIntType() {
  return this->_fitting_uint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FittingLSIntType &
Context::acquireFittingLSIntType() {
  return this->_fitting_lsint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FittingLUIntType &
Context::acquireFittingLUIntType() {
  return this->_fitting_luint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BooleanType &Context::acquireBooleanType() {
  return this->_boolean_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::HalfType &Context::acquireHalfType() {
  return this->_half_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SingleType &Context::acquireSingleType() {
  return this->_single_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DoubleType &Context::acquireDoubleType() {
  return this->_double_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QuadrupleType &
Context::acquireQuadrupleType() {
  return this->_quadruple_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SIntType &Context::acquireSIntType() {
  return this->_sint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UIntType &Context::acquireUIntType() {
  return this->_uint_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SSizeType &Context::acquireSSizeType() {
  return this->_ssize_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::USizeType &Context::acquireUSizeType() {
  return this->_usize_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SIndexType &Context::acquireSIndexType() {
  return this->_sindex_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UIndexType &Context::acquireUIndexType() {
  return this->_uindex_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CharType &Context::acquireCharType() {
  return this->_char_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Binary16Type &
Context::acquireBinary16Type() {
  return this->_binary16_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Binary32Type &
Context::acquireBinary32Type() {
  return this->_binary32_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Binary64Type &
Context::acquireBinary64Type() {
  return this->_binary64_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Binary128Type &
Context::acquireBinary128Type() {
  return this->_binary128_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BFloat16Type &
Context::acquireBFloat16Type() {
  return this->_bfloat16_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AsciiType &Context::acquireAsciiType() {
  return this->_ascii_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Utf8Type &Context::acquireUtf8Type() {
  return this->_utf8_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Utf32Type &Context::acquireUtf32Type() {
  return this->_utf32_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariadicArgumentsType &
Context::acquireVariadicArgumentsType() {
  return this->_variadic_arguments_type;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoModifier &Context::acquireNoModifier() {
  return this->_no_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnchorModifier &
Context::acquireAnchorModifier() {
  return this->_anchor_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InitsModifier &
Context::acquireInitsModifier() {
  return this->_inits_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ResidentModifier &
Context::acquireResidentModifier() {
  return this->_resident_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FlankModifier &
Context::acquireFlankModifier() {
  return this->_flank_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TransparentModifier &
Context::acquireTransparentModifier() {
  return this->_transparent_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::OpaqueModifier &
Context::acquireOpaqueModifier() {
  return this->_opaque_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PrivateModifier &
Context::acquirePrivateModifier() {
  return this->_private_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PublicModifier &
Context::acquirePublicModifier() {
  return this->_public_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InternalModifier &
Context::acquireInternalModifier() {
  return this->_internal_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ExportModifier &
Context::acquireExportModifier() {
  return this->_export_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MutableModifier &
Context::acquireMutableModifier() {
  return this->_mutable_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PartiallyMutableModifier &
Context::acquirePartiallyMutableModifier() {
  return this->_partially_mutable_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantModifier &
Context::acquireConstantModifier() {
  return this->_constant_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EagerModifier &
Context::acquireEagerModifier() {
  return this->_eager_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyModifier &
Context::acquireLazyModifier() {
  return this->_lazy_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PostModifier &
Context::acquirePostModifier() {
  return this->_post_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PreModifier &Context::acquirePreModifier() {
  return this->_pre_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AliasModifier &
Context::acquireAliasModifier() {
  return this->_alias_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumeratorModifier &
Context::acquireEnumeratorModifier() {
  return this->_enumerator_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptModifier &
Context::acquireConceptModifier() {
  return this->_concept_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RuntimeModifier &
Context::acquireRuntimeModifier() {
  return this->_runtime_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ComtimeModifier &
Context::acquireComtimeModifier() {
  return this->_comtime_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnytimeModifier &
Context::acquireAnytimeModifier() {
  return this->_anytime_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PresetModifier &
Context::acquirePresetModifier() {
  return this->_preset_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SingletonModifier &
Context::acquireSingletonModifier() {
  return this->_singleton_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CaptureModifier &
Context::acquireCaptureModifier() {
  return this->_capture_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LinkedModifier &
Context::acquireLinkedModifier() {
  return this->_linked_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InlineModifier &
Context::acquireInlineModifier() {
  return this->_inline_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PureModifier &
Context::acquirePureModifier() {
  return this->_pure_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ImpureModifier &
Context::acquireImpureModifier() {
  return this->_impure_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::StandardMangleModifier &
Context::acquireStandardMangleModifier() {
  return this->_standard_mangle_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MangleModifier &
Context::acquireMangleModifier() {
  return this->_mangle_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PadModifier &Context::acquirePadModifier() {
  return this->_pad_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PackModifier &
Context::acquirePackModifier() {
  return this->_pack_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EquivocalModifier &
Context::acquireEquivocalModifier() {
  return this->_equivocal_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LikelyModifier &
Context::acquireLikelyModifier() {
  return this->_likely_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UnlikelyModifier &
Context::acquireUnlikelyModifier() {
  return this->_unlikely_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SupportedModifier &
Context::acquireSupportedModifier() {
  return this->_supported_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DepreciatedModifier &
Context::acquireDepreciatedModifier() {
  return this->_depreciated_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ExperimentalModifier &
Context::acquireExperimentalModifier() {
  return this->_experimental_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MovableModifier &
Context::acquireMovableModifier() {
  return this->_movable_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CopyableModifier &
Context::acquireCopyableModifier() {
  return this->_copyable_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InvariadicModifier &
Context::acquireInvariadicModifier() {
  return this->_invariadic_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariadicModifier &
Context::acquireVariadicModifier() {
  return this->_variadic_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PolyadicModifier &
Context::acquirePolyadicModifier() {
  return this->_polyadic_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BestLocationModifier &
Context::acquireBestLocationModifier() {
  return this->_best_location_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LocationModifier &
Context::acquireLocationModifier() {
  return this->_location_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TemplateModifier &
Context::acquireTemplateModifier() {
  return this->_template_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::OverloadModifier &
Context::acquireOverloadModifier() {
  return this->_overload_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstraintModifier &
Context::acquireConstraintModifier() {
  return this->_constraint_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ManualModifier &
Context::acquireManualModifier() {
  return this->_manual_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AutoModifier &
Context::acquireAutoModifier() {
  return this->_auto_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DirectModifier &
Context::acquireDirectModifier() {
  return this->_direct_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VirtualModifier &
Context::acquireVirtualModifier() {
  return this->_virtual_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RequireModifier &
Context::acquireRequireModifier() {
  return this->_require_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnsureModifier &
Context::acquireEnsureModifier() {
  return this->_ensure_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentElementCountModifier &
Context::acquireInherentElementCountModifier() {
  return this->_inherent_element_count_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentAtModifier &
Context::acquireInherentAtModifier() {
  return this->_inherent_at_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentDestroyModifier &
Context::acquireInherentDestroyModifier() {
  return this->_inherent_destroy_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentPeekModifier &
Context::acquireInherentPeekModifier() {
  return this->_inherent_peek_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentConsumeModifier &
Context::acquireInherentConsumeModifier() {
  return this->_inherent_consume_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentProbeModifier &
Context::acquireInherentProbeModifier() {
  return this->_inherent_probe_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentIterateModifier &
Context::acquireInherentIterateModifier() {
  return this->_inherent_iterate_modifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoMutQualifier &
Context::acquireNoMutQualifier() {
  return this->_no_mut_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PartialMutQualifier &
Context::acquirePartialMutQualifier() {
  return this->_partial_mut_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MutQualifier &
Context::acquireMutQualifier() {
  return this->_mut_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoBoundQualifier &
Context::acquireNoBoundQualifier() {
  return this->_no_bound_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BoundQualifier &
Context::acquireBoundQualifier() {
  return this->_bound_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoAlignQualifier &
Context::acquireNoAlignQualifier() {
  return this->_no_align_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AlignQualifier &
Context::acquireAlignQualifier() {
  return this->_align_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoUninitQualifier &
Context::acquireNoUninitQualifier() {
  return this->_no_uninit_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UninitQualifier &
Context::acquireUninitQualifier() {
  return this->_uninit_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NoTextualQualifier &
Context::acquireNoTextualQualifier() {
  return this->_no_textual_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TextualQualifier &
Context::acquireTextualQualifier() {
  return this->_textual_qualifier;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnyConcept &Context::acquireAnyConcept() {
  return this->_any_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TypeConcept &Context::acquireTypeConcept() {
  return this->_type_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ComtimeConcept &
Context::acquireComtimeConcept() {
  return this->_comtime_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RuntimeConcept &
Context::acquireRuntimeConcept() {
  return this->_runtime_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnytimeConcept &
Context::acquireAnytimeConcept() {
  return this->_anytime_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IteratorConcept &
Context::acquireIteratorConcept() {
  return this->_iterator_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RouteConcept &
Context::acquireRouteConcept() {
  return this->_route_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FigurativeConcept &
Context::acquireFigurativeConcept() {
  return this->_figurative_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ReflectionConcept &
Context::acquireReflectionConcept() {
  return this->_reflection_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PrimitiveConcept &
Context::acquirePrimitiveConcept() {
  return this->_primitive_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FittingPrimitiveConcept &
Context::acquireFittingPrimitiveConcept() {
  return this->_fitting_primative_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PlatformPrimitiveConcept &
Context::acquirePlatformPrimitiveConcept() {
  return this->_platform_primitive_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::StandardPrimitiveConcept &
Context::acquireStandardPrimitiveConcept() {
  return this->_standard_primitive_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ScaledPrimitiveConcept &
Context::acquireScaledPrimitiveConcept() {
  return this->_scaled_primitive_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SignedConcept &
Context::acquireSignedConcept() {
  return this->_scaled_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UnsignedConcept &
Context::acquireUnsignedConcept() {
  return this->_unsigned_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IntConcept &Context::acquireIntConcept() {
  return this->_int_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ExactIntConcept &
Context::acquireExactIntConcept() {
  return this->_exact_int_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FastIntConcept &
Context::acquireFastIntConcept() {
  return this->_fast_int_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LeastIntConcept &
Context::acquireLeastIntConcept() {
  return this->_least_int_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FloatConcept &
Context::acquireFloatConcept() {
  return this->_float_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BinaryConcept &
Context::acquireBinaryConcept() {
  return this->_binary_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BFloatConcept &
Context::acquireBFloatConcept() {
  return this->_bfloat_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::GlyphConcept &
Context::acquireGlyphConcept() {
  return this->_glyph_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptConcept &
Context::acquireConceptConcept() {
  return this->_concept_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SubsymbolConcept &
Context::acquireSubsymbolConcept() {
  return this->_subsymbol_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ArrayConcept &
Context::acquireArrayConcept() {
  return this->_array_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::StackArrayConcept &
Context::acquireStackArrayConcept() {
  return this->_stack_array_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RefConcept &Context::acquireRefConcept() {
  return this->_ref_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PtrConcept &Context::acquirePtrConcept() {
  return this->_ptr_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SliceConcept &
Context::acquireSliceConcept() {
  return this->_slice_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SplitConcept &
Context::acquireSplitConcept() {
  return this->_split_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CompositionConcept &
Context::acquireCompositionConcept() {
  return this->_composition_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AdaptionConcept &
Context::acquireAdaptionConcept() {
  return this->_adaption_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModuleConcept &
Context::acquireModuleConcept() {
  return this->_module_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ImportConcept &
Context::acquireImportConcept() {
  return this->_import_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PortalConcept &
Context::acquirePortalConcept() {
  return this->_portal_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RealizationConcept &
Context::acquireRealizationConcept() {
  return this->_realization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConformityConcept &
Context::acquireConformityConcept() {
  return this->_conformity_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TripConcept &Context::acquireTripConcept() {
  return this->_trip_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::JuxtConcept &Context::acquireJuxtConcept() {
  return this->_juxt_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SequenceConcept &
Context::acquireSequenceConcept() {
  return this->_sequence_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IntervalConcept &
Context::acquireIntervalConcept() {
  return this->_interval_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InfiniteSequenceConcept &
Context::acquireInfiniteSequenceConcept() {
  return this->_infinite_sequence_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::FiniteSequenceConcept &
Context::acquireFiniteSequenceConcept() {
  return this->_finite_sequence_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EagerDeclarationConcept &
Context::acquireEagerDeclarationConcept() {
  return this->_eager_declaration_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnchorConcept &
Context::acquireAnchorConcept() {
  return this->_anchor_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumeratorConcept &
Context::acquireEnumeratorConcept() {
  return this->_enumerator_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariableConcept &
Context::acquireVariableConcept() {
  return this->_variable_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EagerVariableConcept &
Context::acquireEagerVariableConcept() {
  return this->_eager_variable_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PostEagerVariableConcept &
Context::acquirePostEagerVariableConcept() {
  return this->_post_eager_variable_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PreEagerVariableConcept &
Context::acquirePreEagerVariableConcept() {
  return this->_pre_eager_variable_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterConcept &
Context::acquireParameterConcept() {
  return this->_parameter_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SignatureParameterConcept &
Context::acquireSignatureParameterConcept() {
  return this->_signature_parameter_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LayoutParameterConcept &
Context::acquireLayoutParameterConcept() {
  return this->_layout_parameter_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterListConcept &
Context::acquireParameterListConcept() {
  return this->_parameter_list_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SignatureConcept &
Context::acquireSignatureConcept() {
  return this->_signature_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LayoutConcept &
Context::acquireLayoutConcept() {
  return this->_layout_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PlacementConcept &
Context::acquirePlacementConcept() {
  return this->_placement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SynonymConcept &
Context::acquireSynonymConcept() {
  return this->_synonym_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTableConcept &
Context::acquireSymbolTableConcept() {
  return this->_symbol_table_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NamespaceConcept &
Context::acquireNamespaceConcept() {
  return this->_namespace_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EagerScopingStatementConcept &
Context::acquireEagerScopingStatementConcept() {
  return this->_eager_scoping_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::IfStatementConcept &
Context::acquireIfStatementConcept() {
  return this->_if_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ElseIfStatementConcept &
Context::acquireElseIfStatementConcept() {
  return this->_else_if_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ElseStatementConcept &
Context::acquireElseStatementConcept() {
  return this->_else_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SwitchStatementConcept &
Context::acquireSwitchStatementConcept() {
  return this->_switch_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CaseStatementConcept &
Context::acquireCaseStatementConcept() {
  return this->_case_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ForStatementConcept &
Context::acquireForStatementConcept() {
  return this->_for_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::WhileStatementConcept &
Context::acquireWhileStatementConcept() {
  return this->_while_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ScopeStatementConcept &
Context::acquireScopeStatementConcept() {
  return this->_scope_statement_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ImplementationConcept &
Context::acquireImplementationConcept() {
  return this->_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::OverloadConcept &
Context::acquireOverloadConcept() {
  return this->_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SpecializationConcept &
Context::acquireSpecializationConcept() {
  return this->_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TemplateConcept &
Context::acquireTemplateConcept() {
  return this->_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ClassImplementationConcept &
Context::acquireClassImplementationConcept() {
  return this->_class_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ClassOverloadConcept &
Context::acquireClassOverloadConcept() {
  return this->_class_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ClassSpecializationConcept &
Context::acquireClassSpecializationConcept() {
  return this->_class_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ClassTemplateConcept &
Context::acquireClassTemplateConcept() {
  return this->_class_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumImplementationConcept &
Context::acquireEnumImplementationConcept() {
  return this->_enum_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumOverloadConcept &
Context::acquireEnumOverloadConcept() {
  return this->_enum_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumSpecializationConcept &
Context::acquireEnumSpecializationConcept() {
  return this->_enum_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnumTemplateConcept &
Context::acquireEnumTemplateConcept() {
  return this->_enum_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InterfaceImplementationConcept &
Context::acquireInterfaceImplementationConcept() {
  return this->_interface_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InterfaceOverloadConcept &
Context::acquireInterfaceOverloadConcept() {
  return this->_interface_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InterfaceSpecializationConcept &
Context::acquireInterfaceSpecializationConcept() {
  return this->_interface_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InterfaceTemplateConcept &
Context::acquireInterfaceTemplateConcept() {
  return this->_interface_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AdapterImplementationConcept &
Context::acquireAdapterImplementationConcept() {
  return this->_adapter_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AdapterOverloadConcept &
Context::acquireAdapterOverloadConcept() {
  return this->_adapter_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AdapterSpecializationConcept &
Context::acquireAdapterSpecializationConcept() {
  return this->_adapter_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AdapterTemplateConcept &
Context::acquireAdapterTemplateConcept() {
  return this->_adapter_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ProcImplementationConcept &
Context::acquireProcImplementationConcept() {
  return this->_proc_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ProcOverloadConcept &
Context::acquireProcOverloadConcept() {
  return this->_proc_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ProcSpecializationConcept &
Context::acquireProcSpecializationConcept() {
  return this->_proc_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ProcTemplateConcept &
Context::acquireProcTemplateConcept() {
  return this->_proc_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableImplementationConcept &
Context::acquireLazyVariableImplementationConcept() {
  return this->_lazy_variable_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableOverloadConcept &
Context::acquireLazyVariableOverloadConcept() {
  return this->_lazy_variable_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableSpecializationConcept &
Context::acquireLazyVariableSpecializationConcept() {
  return this->_lazy_variable_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableTemplateConcept &
Context::acquireLazyVariableTemplateConcept() {
  return this->_lazy_variable_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AliasImplementationConcept &
Context::acquireAliasImplementationConcept() {
  return this->_alias_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AliasOverloadConcept &
Context::acquireAliasOverloadConcept() {
  return this->_alias_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AliasSpecializationConcept &
Context::acquireAliasSpecializationConcept() {
  return this->_alias_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AliasTemplateConcept &
Context::acquireAliasTemplateConcept() {
  return this->_alias_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptImplementationConcept &
Context::acquireConceptImplementationConcept() {
  return this->_concept_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptOverloadConcept &
Context::acquireConceptOverloadConcept() {
  return this->_concept_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptSpecializationConcept &
Context::acquireConceptSpecializationConcept() {
  return this->_concept_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConceptTemplateConcept &
Context::acquireConceptTemplateConcept() {
  return this->_concept_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariantImplementationConcept &
Context::acquireVariantImplementationConcept() {
  return this->_variant_implementation_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariantOverloadConcept &
Context::acquireVariantOverloadConcept() {
  return this->_variant_overload_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariantSpecializationConcept &
Context::acquireVariantSpecializationConcept() {
  return this->_variant_specialization_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariantTemplateConcept &
Context::acquireVariantTemplateConcept() {
  return this->_variant_template_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AttributeConcept &
Context::acquireAttributeConcept() {
  return this->_attribute_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierConcept &
Context::acquireModifierConcept() {
  return this->_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AnchorModifierConcept &
Context::acquireAnchorModifierConcept() {
  return this->_anchor_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ForkedInitializationModifierConcept &
Context::acquireForkedInitializationModifierConcept() {
  return this->_forked_intialization_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ContainerModifierConcept &
Context::acquireContainerModifierConcept() {
  return this->_container_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VisibilityModifierConcept &
Context::acquireVisibilityModifierConcept() {
  return this->_visibility_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AccessModifierConcept &
Context::acquireAccessModifierConcept() {
  return this->_access_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MutabilityModifierConcept &
Context::acquireMutabilityModifierConcept() {
  return this->_mutability_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EvaluationTimeModifierConcept &
Context::acquireEvaluationTimeModifierConcept() {
  return this->_evaluation_time_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DialectModifierConcept &
Context::acquireDialectModifierConcept() {
  return this->_dialect_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TenureModifierConcept &
Context::acquireTenureModifierConcept() {
  return this->_tenure_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InitializationTimeModifierConcept &
Context::acquireInitializationTimeModifierConcept() {
  return this->_intialization_time_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ClosureModifierConcept &
Context::acquireClosureModifierConcept() {
  return this->_closure_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LinkageModifierConcept &
Context::acquireLinkageModifierConcept() {
  return this->_linkage_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SideEffectsModifierConcept &
Context::acquireSideEffectsModifierConcept() {
  return this->_side_effects_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MangleModifierConcept &
Context::acquireMangleModifierConcept() {
  return this->_mangle_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PackModifierConcept &
Context::acquirePackModifierConcept() {
  return this->_pack_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BranchTrendModifierConcept &
Context::acquireBranchTrendModifierConcept() {
  return this->_branch_trend_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::SupportNoticeModifierConcept &
Context::acquireSupportNoticeModifierConcept() {
  return this->_support_notice_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MovableModifierConcept &
Context::acquireMovableModifierConcept() {
  return this->_movable_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::CopyableModifierConcept &
Context::acquireCopyableModifierConcept() {
  return this->_copyable_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VariadicModifierConcept &
Context::acquireVariadicModifierConcept() {
  return this->_variadic_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::PolyadicModifierConcept &
Context::acquirePolyadicModifierConcept() {
  return this->_polyadic_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::OffsetModifierConcept &
Context::acquireOffsetModifierConcept() {
  return this->_offset_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::LazyDeclarationModifierConcept &
Context::acquireLazyDeclarationModifierConcept() {
  return this->_lazy_declaration_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstraintModifierConcept &
Context::acquireConstraintModifierConcept() {
  return this->_constraint_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::DeductionModifierConcept &
Context::acquireDeductionModifierConcept() {
  return this->_deduction_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::VirtualityModifierConcept &
Context::acquireVirtualityModifierConcept() {
  return this->_virtuality_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::RequireModifierConcept &
Context::acquireRequireModifierConcept() {
  return this->_require_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::EnsureModifierConcept &
Context::acquireEnsureModifierConcept() {
  return this->_ensure_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::InherentModifierConcept &
Context::acquireInherentModifierConcept() {
  return this->_inherent_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierConcept &
Context::acquireQualifierConcept() {
  return this->_qualifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::MutQualifierConcept &
Context::acquireMutQualifierConcept() {
  return this->_mut_qualifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::BoundQualifierConcept &
Context::acquireBoundQualifierConcept() {
  return this->_bound_qualifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AlignQualifierConcept &
Context::acquireAlignQualifierConcept() {
  return this->_align_qualifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::UninitQualifierConcept &
Context::acquireUninitQualifierConcept() {
  return this->_uninit_qualifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::TextualQualifierConcept &
Context::acquireTextualQualifierConcept() {
  return this->_textual_qualifier_concept;
}

[[nodiscard]] inline rq::ScaledSIntType &
Context::acquireScaledSIntType(unsigned depth) {
  return rq::acquire<rq::ScaledSIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledUIntType &
Context::acquireScaledUIntType(unsigned depth) {
  return rq::acquire<rq::ScaledUIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledFSIntType &
Context::acquireScaledFSIntType(unsigned depth) {
  return rq::acquire<rq::ScaledFSIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledFUIntType &
Context::acquireScaledFUIntType(unsigned depth) {
  return rq::acquire<rq::ScaledFUIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledLSIntType &
Context::acquireScaledLSIntType(unsigned depth) {
  return rq::acquire<rq::ScaledLSIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledLUIntType &
Context::acquireScaledLUIntType(unsigned depth) {
  return rq::acquire<rq::ScaledLUIntType>(
      *this, this->_scaled_primitive_type_set, depth);
}

[[nodiscard]] inline rq::ScaledPrimitiveType &
Context::acquireScaledPrimitiveType(rq::SymbolKind kind, unsigned depth) {
  switch (kind) {
  case rq::SymbolKind::SCALED_SINT_TYPE:
    return this->acquireScaledSIntType(depth);
  case rq::SymbolKind::SCALED_UINT_TYPE:
    return this->acquireScaledUIntType(depth);
  case rq::SymbolKind::SCALED_FSINT_TYPE:
    return this->acquireScaledFSIntType(depth);
  case rq::SymbolKind::SCALED_FUINT_TYPE:
    return this->acquireScaledFUIntType(depth);
  case rq::SymbolKind::SCALED_LSINT_TYPE:
    return this->acquireScaledLSIntType(depth);
  case rq::SymbolKind::SCALED_LUINT_TYPE:
    return this->acquireScaledLUIntType(depth);
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] inline rq::Wrap &
Context::acquireWrap(rq::Symbol &wrapper, rq::QualifiedType &wrapped) {
  return rq::acquire(*this, this->_wrap_set, wrapper, wrapped);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Array &Context::acquireArray() {
  return this->_array_subsymbol;
}

[[nodiscard]] inline rq::SpecializedArraySubsymbol &
Context::acquireSpecializedArraySubsymbol(std::size_t count) {
  return rq::acquire(*this, this->_specialized_array_subsymbol_set, count);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::StackArray &Context::acquireStackArray() {
  return this->_stack_array_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Ref &Context::acquireRef() {
  return this->_ref_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Ptr &Context::acquirePtr() {
  return this->_ptr_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Slice &Context::acquireSlice() {
  return this->_slice_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Split &Context::acquireSplit() {
  return this->_split_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Generic &Context::acquireGeneric() {
  return this->_generic_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Composition &Context::acquireComposition() {
  return this->_composition_subsymbol;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Adaption &Context::acquireAdaption() {
  return this->_adaption_subsymbol;
}

[[nodiscard]] inline rq::SpecializedAdaptionSubsymbol &
Context::acquireSpecializedAdaptionSubsymbol(rq::Symbol &adapted_type) {
  return rq::acquire(*this, this->_specialized_adaption_subsymbol_set,
                     adapted_type);
}

[[nodiscard]] inline rq::Subsymbol &
Context::acquireSubsymbol(rq::SymbolKind kind) {
  switch (kind) {
  case rq::SymbolKind::ARRAY_SUBSYMBOL:
    return this->acquireArray();
  case rq::SymbolKind::STACK_ARRAY_SUBSYMBOL:
    return this->acquireStackArray();
  case rq::SymbolKind::REF_SUBSYMBOL:
    return this->acquireRef();
  case rq::SymbolKind::PTR_SUBSYMBOL:
    return this->acquirePtr();
  case rq::SymbolKind::SLICE_SUBSYMBOL:
    return this->acquireSlice();
  case rq::SymbolKind::SPLIT_SUBSYMBOL:
    return this->acquireSplit();
  case rq::SymbolKind::GENERIC_SUBSYMBOL:
    return this->acquireGeneric();
  case rq::SymbolKind::COMPOSITION_SUBSYMBOL:
    return this->acquireComposition();
  case rq::SymbolKind::ADAPTION_SUBSYMBOL:
    return this->acquireAdaption();
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] inline rq::IntervalSubsymbol &
Context::acquireIntervalSubsymbol(rq::WhilstKind condition, rq::DoKind step) {
  return rq::acquire<rq::IntervalSubsymbol>(
      *this, this->_sequence_subsymbol_set, condition, step);
}

[[nodiscard]] inline rq::InfiniteSequenceSubsymbol &
Context::acquireInfiniteSequenceSubsymbol(rq::WhilstKind condition,
                                          rq::DoKind step) {
  return rq::acquire<rq::InfiniteSequenceSubsymbol>(
      *this, this->_sequence_subsymbol_set, condition, step);
}

[[nodiscard]] inline rq::FiniteSequenceSubsymbol &
Context::acquireFiniteSequenceSubsymbol(rq::WhilstKind condition,
                                        rq::DoKind step) {
  return rq::acquire<rq::FiniteSequenceSubsymbol>(
      *this, this->_sequence_subsymbol_set, condition, step);
}

[[nodiscard]] inline rq::SequenceSubsymbol &
Context::acquireSequenceSubsymbol(rq::SymbolKind kind, rq::WhilstKind condition,
                                  rq::DoKind step) {
  switch (kind) {
  case rq::SymbolKind::INTERVAL_SUBSYMBOL:
    return this->acquireIntervalSubsymbol(condition, step);
  case rq::SymbolKind::INFINITE_SEQUENCE_SUBSYMBOL:
    return this->acquireInfiniteSequenceSubsymbol(condition, step);
  case rq::SymbolKind::FINITE_SEQUENCE_SUBSYMBOL:
    return this->acquireFiniteSequenceSubsymbol(condition, step);
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AttachedAttributeConcept &
Context::acquireAttachedAttributeConcept() {
  return this->_attached_attribute_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AttachedModifierConcept &
Context::acquireAttachedModifierConcept() {
  return this->_attached_modifier_concept;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::AttachedQualifierConcept &
Context::acquireAttachedQualifierConcept() {
  return this->_attached_qualifier_concept;
}

[[nodiscard]] inline rq::AttachedModifier &
Context::acquireAttachedModifier(rq::Modifier &modifier,
                                 rq::Entity &attachment) {
  return rq::acquire(*this, this->_attached_modifier_set, modifier, attachment);
}

[[nodiscard]] inline rq::AttachedQualifier &
Context::acquireAttachedQualifier(rq::Qualifier &qualifier,
                                  rq::Entity &attachment) {
  return rq::acquire(*this, this->_attached_qualifier_set, qualifier,
                     attachment);
}

[[nodiscard]] inline rq::QualifiedType &Context::acquireQualifiedType(
    rq::Symbol &type,
    rq::QualifierFuseFlags qualifiers = rq::QualifierFuseFlags::DEFAULT,
    unsigned bound = 0, unsigned alignment = 0) {
  return rq::acquire(*this, this->_qualified_type_set, type, qualifiers, bound,
                     alignment);
}

[[nodiscard]] inline rq::Symbol &
Context::qualifySymbolIfNotQualifiedType(rq::Symbol &symbol) {
  if (llvm::isa<rq::QualifiedType>(symbol)) {
    rq::QualifiedType &qtype = llvm::cast<rq::QualifiedType>(symbol);
    return qtype;
  }
  if (!symbol.getIsType()) {
    return symbol;
  }
  rq::QualifiedType &qtype = this->acquireQualifiedType(symbol);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::qualifyTypeIfNotQualifiedType(rq::Symbol &symbol) {
  RQ_ASSERT(symbol.getIsType(), "not type");
  if (llvm::isa<rq::QualifiedType>(symbol)) {
    rq::QualifiedType &qtype = llvm::cast<rq::QualifiedType>(symbol);
    return qtype;
  }
  rq::QualifiedType &qtype = this->acquireQualifiedType(symbol);
  return qtype;
}

[[nodiscard]] inline rq::Realization &
Context::acquireRealization(rq::QualifiedType &reciever,
                            rq::Interface &interface) {
  return rq::acquire(*this, this->_realization_set, reciever, interface);
}

[[nodiscard]] inline rq::Conformity &
Context::acquireConformity(rq::Interface &interface, rq::Adapter &adapter) {
  return rq::acquire(*this, this->_conformity_set, interface, adapter);
}

[[nodiscard]] inline rq::JuxtType &
Context::acquireJuxtType(rq::NodeList<rq::QualifiedType> &&type_list) {
  return rq::acquire(*this, this->_juxt_type_set, std::move(type_list));
}

[[nodiscard]] inline rq::Trip &
Context::acquireTrip(llvm::SmallVector<rq::Entity *, 8> &entities) {
#ifndef NDEBUG
  for (rq::Entity *entity_ptr : entities) {
    RQ_ASSERT(entity_ptr != nullptr, "null trip member");
    std::ignore = entity_ptr;
  }
#endif
  std::sort(entities.begin(), entities.end(), std::less<rq::Entity *>{});
  rq::NodeList<rq::Entity> entity_list;
  for (rq::Entity *entity_ptr : entities) {
    rq::Entity &entity = rq::dereferencePtr(entity_ptr);
    entity_list.insertFront(*this, entity);
  }
  return rq::acquire(*this, this->_trip_set, std::move(entity_list));
}

[[nodiscard]] inline rq::SignatureParameter &Context::acquireSignatureParameter(
    rq::Parameter *next_ptr, rq::Name name, rq::QualifiedType &type,
    rq::ModifierFuseFlags modifier_flags, rq::ParameterInfoFlags param_flags,
    rq::Entity *default_ptr, unsigned location) {
  return rq::acquire<rq::SignatureParameter>(
      *this, this->_parameter_set, next_ptr, name, type, modifier_flags,
      param_flags, default_ptr, location);
}

[[nodiscard]] inline rq::LayoutParameter &Context::acquireLayoutParameter(
    rq::Parameter *next_ptr, rq::Name name, rq::QualifiedType &type,
    rq::ModifierFuseFlags modifier_flags, rq::ParameterInfoFlags param_flags,
    rq::Entity *default_ptr, unsigned location) {
  return rq::acquire<rq::LayoutParameter>(*this, this->_parameter_set, next_ptr,
                                          name, type, modifier_flags,
                                          param_flags, default_ptr, location);
}

[[nodiscard]] inline rq::Parameter &
Context::acquireParameter(rq::SymbolKind kind, rq::Parameter *next_ptr,
                          rq::Name name, rq::QualifiedType &type,
                          rq::ModifierFuseFlags modifier_flags,
                          rq::ParameterInfoFlags param_flags,
                          rq::Entity *default_ptr, unsigned location) {
  switch (kind) {
  case rq::SymbolKind::SIGNATURE_PARAMETER:
    return this->acquireSignatureParameter(next_ptr, name, type, modifier_flags,
                                           param_flags, default_ptr, location);
  case rq::SymbolKind::LAYOUT_PARAMETER:
    return this->acquireLayoutParameter(next_ptr, name, type, modifier_flags,
                                        param_flags, default_ptr, location);
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] inline rq::SignatureType &
Context::acquireSignatureType(rq::Parameter *first_parameter_ptr,
                              rq::QualifiedType &return_type,
                              rq::Name return_name) {
  return rq::acquire(*this, this->_signature_type_set, first_parameter_ptr,
                     return_type, return_name);
}

[[nodiscard]] inline rq::LayoutType &
Context::acquireLayoutType(rq::Parameter *first_parameter_ptr) {
  return rq::acquire(*this, this->_layout_type_set, first_parameter_ptr);
}

[[nodiscard]] inline rq::LayoutType &Context::acquireLayoutType(
    llvm::MutableArrayRef<rq::ParameterDetail> parameters) {
  rq::Parameter *first_ptr = nullptr;
  unsigned location = parameters.size();
  for (rq::ParameterDetail &param : llvm::reverse(parameters)) {
    --location;
    first_ptr = &this->acquireLayoutParameter(
        first_ptr, param.getName(), param.getType(),
        param.getModifierFuseFlags(), param.getParameterInfoFlags(),
        param.getDefaultPtr(), param.getLocation().value_or(location));
  }
  return this->acquireLayoutType(first_ptr);
}

[[nodiscard]] inline rq::PlacementType &
Context::acquirePlacementType(rq::Proc &function) {
  return rq::acquire(*this, this->_placement_type_set, function);
}

[[nodiscard]] inline rq::Import &Context::acquireImport(rq::Module &imported,
                                                        rq::Module &module) {
  return rq::acquire(*this, this->_import_set, imported, module);
}

[[nodiscard]] inline rq::Anchor &Context::acquireAnchor() {
  return this->allocateValue<rq::Anchor>();
}

[[nodiscard]] inline rq::Enumerator &Context::acquireEnumerator() {
  return this->allocateValue<rq::Enumerator>();
}

[[nodiscard]] inline rq::Portal &Context::acquirePortal() {
  return this->allocateValue<rq::Portal>();
}

[[nodiscard]] inline rq::CTable &Context::acquireCTable() {
  return this->allocateValue<rq::CTable>();
}

[[nodiscard]] inline rq::ScopeStatement &
Context::acquireScopeStatement(rq::Module &module) {
  return this->allocateValue<rq::ScopeStatement>(module);
}

[[nodiscard]] inline rq::FoldStatement &
Context::acquireFoldStatement(rq::Module &module) {
  return this->allocateValue<rq::FoldStatement>(module);
}

[[nodiscard]] inline rq::WhileStatement &
Context::acquireWhileStatement(rq::Module &module) {
  return this->allocateValue<rq::WhileStatement>(module);
}

[[nodiscard]] inline rq::ForStatement &
Context::acquireForStatement(rq::Module &module) {
  return this->allocateValue<rq::ForStatement>(module);
}

[[nodiscard]] inline rq::CaseStatement &
Context::acquireCaseStatement(rq::Module &module) {
  return this->allocateValue<rq::CaseStatement>(module);
}

[[nodiscard]] inline rq::SwitchStatement &
Context::acquireSwitchStatement(rq::Module &module) {
  return this->allocateValue<rq::SwitchStatement>(module);
}

[[nodiscard]] inline rq::IfStatement &
Context::acquireIfStatement(rq::Module &module) {
  return this->allocateValue<rq::IfStatement>(module);
}

[[nodiscard]] inline rq::ElseIfStatement &
Context::acquireElseIfStatement(rq::Module &module) {
  return this->allocateValue<rq::ElseIfStatement>(module);
}

[[nodiscard]] inline rq::ElseStatement &
Context::acquireElseStatement(rq::Module &module) {
  return this->allocateValue<rq::ElseStatement>(module);
}

[[nodiscard]] inline rq::Namespace &Context::acquireNamespace() {
  return this->allocateValue<rq::Namespace>();
}

[[nodiscard]] inline rq::EnumOverload &Context::acquireEnumOverload() {
  return this->allocateValue<rq::EnumOverload>();
}

[[nodiscard]] inline rq::EnumSpecialization &
Context::acquireEnumSpecialization() {
  return this->allocateValue<rq::EnumSpecialization>();
}

[[nodiscard]] inline rq::AdapterOverload &Context::acquireAdapterOverload() {
  return this->allocateValue<rq::AdapterOverload>();
}

[[nodiscard]] inline rq::AdapterSpecialization &
Context::acquireAdapterSpecialization() {
  return this->allocateValue<rq::AdapterSpecialization>();
}

[[nodiscard]] inline rq::InterfaceOverload &
Context::acquireInterfaceOverload() {
  return this->allocateValue<rq::InterfaceOverload>();
}

[[nodiscard]] inline rq::InterfaceSpecialization &
Context::acquireInterfaceSpecialization() {
  return this->allocateValue<rq::InterfaceSpecialization>();
}

[[nodiscard]] inline rq::ClassOverload &Context::acquireClassOverload() {
  return this->allocateValue<rq::ClassOverload>();
}

[[nodiscard]] inline rq::ClassSpecialization &
Context::acquireClassSpecialization() {
  return this->allocateValue<rq::ClassSpecialization>();
}

[[nodiscard]] inline rq::ProcOverload &Context::acquireProcOverload() {
  return this->allocateValue<rq::ProcOverload>();
}

[[nodiscard]] inline rq::ProcSpecialization &
Context::acquireProcSpecialization() {
  return this->allocateValue<rq::ProcSpecialization>();
}

[[nodiscard]] inline rq::AliasOverload &Context::acquireAliasOverload() {
  return this->allocateValue<rq::AliasOverload>();
}

[[nodiscard]] inline rq::AliasSpecialization &
Context::acquireAliasSpecialization() {
  return this->allocateValue<rq::AliasSpecialization>();
}

[[nodiscard]] inline rq::ConceptOverload &Context::acquireConceptOverload() {
  return this->allocateValue<rq::ConceptOverload>();
}

[[nodiscard]] inline rq::ConceptSpecialization &
Context::acquireConceptSpecialization() {
  return this->allocateValue<rq::ConceptSpecialization>();
}

[[nodiscard]] inline rq::VariantOverload &Context::acquireVariantOverload() {
  return this->allocateValue<rq::VariantOverload>();
}

[[nodiscard]] inline rq::VariantSpecialization &
Context::acquireVariantSpecialization() {
  return this->allocateValue<rq::VariantSpecialization>();
}

[[nodiscard]] inline rq::EnumTemplate &Context::acquireEnumTemplate() {
  return this->allocateValue<rq::EnumTemplate>();
}

[[nodiscard]] inline rq::ClassTemplate &Context::acquireClassTemplate() {
  return this->allocateValue<rq::ClassTemplate>();
}

[[nodiscard]] inline rq::InterfaceTemplate &
Context::acquireInterfaceTemplate() {
  return this->allocateValue<rq::InterfaceTemplate>();
}

[[nodiscard]] inline rq::LazyVariableTemplate &
Context::acquireLazyVariableTemplate() {
  return this->allocateValue<rq::LazyVariableTemplate>();
}

[[nodiscard]] inline rq::AdapterTemplate &Context::acquireAdapterTemplate() {
  return this->allocateValue<rq::AdapterTemplate>();
}

[[nodiscard]] inline rq::ProcTemplate &Context::acquireProcTemplate() {
  return this->allocateValue<rq::ProcTemplate>();
}

[[nodiscard]] inline rq::AliasTemplate &Context::acquireAliasTemplate() {
  return this->allocateValue<rq::AliasTemplate>();
}

[[nodiscard]] inline rq::ConceptTemplate &Context::acquireConceptTemplate() {
  return this->allocateValue<rq::ConceptTemplate>();
}

[[nodiscard]] inline rq::VariantTemplate &Context::acquireVariantTemplate() {
  return this->allocateValue<rq::VariantTemplate>();
}

[[nodiscard]] inline rq::ClassPolymorph &Context::acquireClassPolymorph() {
  return this->allocateValue<rq::ClassPolymorph>();
}

[[nodiscard]] inline rq::EnumPolymorph &Context::acquireEnumPolymorph() {
  return this->allocateValue<rq::EnumPolymorph>();
}

[[nodiscard]] inline rq::InterfacePolymorph &
Context::acquireInterfacePolymorph() {
  return this->allocateValue<rq::InterfacePolymorph>();
}

[[nodiscard]] inline rq::AdapterPolymorph &Context::acquireAdapterPolymorph() {
  return this->allocateValue<rq::AdapterPolymorph>();
}

[[nodiscard]] inline rq::ProcPolymorph &Context::acquireProcPolymorph() {
  return this->allocateValue<rq::ProcPolymorph>();
}

[[nodiscard]] inline rq::LazyVariablePolymorph &
Context::acquireLazyVariablePolymorph() {
  return this->allocateValue<rq::LazyVariablePolymorph>();
}

[[nodiscard]] inline rq::AliasPolymorph &Context::acquireAliasPolymorph() {
  return this->allocateValue<rq::AliasPolymorph>();
}

[[nodiscard]] inline rq::VariantPolymorph &Context::acquireVariantPolymorph() {
  return this->allocateValue<rq::VariantPolymorph>();
}

[[nodiscard]] inline rq::ConceptPolymorph &Context::acquireConceptPolymorph() {
  return this->allocateValue<rq::ConceptPolymorph>();
}

[[nodiscard]] inline rq::UnidentifiedSynonymType &
Context::acquireUnidentifiedSynonymType(rq::Symbol &original,
                                        rq::Module &module) {
  return this->allocateValue<rq::UnidentifiedSynonymType>(original, module);
}

[[nodiscard]] inline rq::IdentifiedSynonymType &
Context::acquireIdentifiedSynonymType(rq::Symbol &original,
                                      rq::Module &module) {
  return this->allocateValue<rq::IdentifiedSynonymType>(
      original, module, module.acquireSynonymUid());
}

[[nodiscard]] inline rq::IdentifiedSynonymType &
Context::acquireSynonymType(rq::Symbol &original, rq::Module &module,
                            std::uint64_t uid) {
  return this->allocateValue<rq::IdentifiedSynonymType>(original, module, uid);
}

[[nodiscard]] inline rq::Module &
Context::acquireModule(rq::ModuleDetail &&detail) {
  return this->allocateValue<rq::Module>(std::move(detail));
}

[[nodiscard]] inline rq::ConstantInt &
Context::acquireConstantInt(rq::QualifiedType &type, const llvm::APInt &value) {
  return rq::acquire(*this, this->_constant_int_set, type, value);
}

[[nodiscard]] inline rq::ConstantFloat &
Context::acquireConstantFloat(rq::QualifiedType &type,
                              const llvm::APFloat &value) {
  return rq::acquire(*this, this->_constant_float_set, type, value);
}

[[nodiscard]] inline rq::ConstantArrayElement &
Context::acquireConstantArrayElement(rq::Entity &entity,
                                     rq::ConstantArrayElement *next_ptr) {
  return rq::acquire(*this, this->_constant_array_element_set, entity,
                     next_ptr);
}

[[nodiscard]] inline rq::ConstantArrayValue &
Context::acquireConstantArrayValue(rq::QualifiedType &type,
                                   rq::ConstantArrayElement *first_ptr) {
  return rq::acquire(*this, this->_constant_array_set, type, first_ptr);
}

[[nodiscard]] inline rq::ConstantArrayValue &
Context::acquireConstantArrayValue(rq::QualifiedType &type,
                                   llvm::ArrayRef<rq::Entity *> elements) {
  rq::ConstantArrayElement *first_ptr = nullptr;
  for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
    first_ptr =
        &this->acquireConstantArrayElement(rq::dereferencePtr(*it), first_ptr);
  }
  return this->acquireConstantArrayValue(type, first_ptr);
}

[[nodiscard]] inline rq::PostEagerVariable &
Context::acquirePostEagerVariable() {
  return this->allocateValue<rq::PostEagerVariable>();
}

[[nodiscard]] inline rq::LazyVariableOverload &
Context::acquireLazyVariableOverload() {
  return this->allocateValue<rq::LazyVariableOverload>();
}

[[nodiscard]] inline rq::LazyVariableSpecialization &
Context::acquireLazyVariableSpecialization() {
  return this->allocateValue<rq::LazyVariableSpecialization>();
}

[[nodiscard]] inline rq::EagerScope &
Context::acquireEagerScope(rq::SymbolKind kind, rq::Module &module) {
  switch (kind) {
  case rq::SymbolKind::SCOPE_STATEMENT:
    return this->acquireScopeStatement(module);
  case rq::SymbolKind::FOLD_STATEMENT:
    return this->acquireFoldStatement(module);
  case rq::SymbolKind::WHILE_STATEMENT:
    return this->acquireWhileStatement(module);
  case rq::SymbolKind::FOR_STATEMENT:
    return this->acquireForStatement(module);
  case rq::SymbolKind::CASE_STATEMENT:
    return this->acquireCaseStatement(module);
  case rq::SymbolKind::SWITCH_STATEMENT:
    return this->acquireSwitchStatement(module);
  case rq::SymbolKind::IF_STATEMENT:
    return this->acquireIfStatement(module);
  case rq::SymbolKind::ELSE_IF_STATEMENT:
    return this->acquireElseIfStatement(module);
  case rq::SymbolKind::ELSE_STATEMENT:
    return this->acquireElseStatement(module);
  default:
    RQ_UNREACHABLE();
  }
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireIntegerLiteralQtype(rq::QualifierFuseFlags flags,
                                    unsigned bound, unsigned alignment) {
  rq::IntegerLiteralType &literal = this->acquireIntegerLiteralType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(literal, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireFloatLiteralQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                  unsigned alignment) {
  rq::FloatLiteralType &literal = this->acquireFloatLiteralType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(literal, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireStringLiteralQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                   unsigned alignment) {
  rq::StringLiteralType &literal = this->acquireStringLiteralType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(literal, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireGlyphLiteralQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                  unsigned alignment) {
  rq::GlyphLiteralType &literal = this->acquireGlyphLiteralType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(literal, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireRandomSymbolQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                  unsigned alignment) {
  rq::RandomSymbolType &random = this->acquireRandomSymbolType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(random, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireUninitQtype(rq::QualifierFuseFlags flags, unsigned bound,
                            unsigned alignment) {
  rq::UninitType &uninit = this->acquireUninitType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(uninit, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireIndeterminateQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                   unsigned alignment) {
  rq::IndeterminateType &indeterminate = this->acquireIndeterminateType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(indeterminate, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireAnyQtype(rq::QualifierFuseFlags flags, unsigned bound,
                         unsigned alignment) {
  rq::AnyConcept &any = this->acquireAnyConcept();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(any, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireBooleanQtype(rq::QualifierFuseFlags flags, unsigned bound,
                             unsigned alignment) {
  rq::BooleanType &boolean = this->acquireBooleanType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(boolean, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireUSizeQtype(rq::QualifierFuseFlags flags, unsigned bound,
                           unsigned alignment) {
  rq::USizeType &usize = this->acquireUSizeType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(usize, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireExpressionQtype(rq::QualifierFuseFlags flags, unsigned bound,
                                unsigned alignment) {
  rq::ExpressionType &expression = this->acquireExpressionType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(expression, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireUtf8SliceQtype(rq::QualifierFuseFlags flags, unsigned bound,
                               unsigned alignment) {
  rq::Utf8Type &utf8 = this->acquireUtf8Type();
  rq::QualifiedType &qtype = this->acquireQualifiedType(utf8);
  rq::Slice &slice = this->acquireSlice();
  rq::Wrap &wrap = this->acquireWrap(slice, qtype);
  rq::QualifiedType &qtype1 =
      this->acquireQualifiedType(wrap, flags, bound, alignment);
  return qtype1;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireUtf32Qtype(rq::QualifierFuseFlags flags, unsigned bound,
                           unsigned alignment) {
  rq::Utf32Type &utf32 = this->acquireUtf32Type();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(utf32, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireSIntQtype(rq::QualifierFuseFlags flags, unsigned bound,
                          unsigned alignment) {
  rq::SIntType &sint = this->acquireSIntType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(sint, flags, bound, alignment);
  return qtype;
}

[[nodiscard]] inline rq::QualifiedType &
Context::acquireSingleQtype(rq::QualifierFuseFlags flags, unsigned bound,
                            unsigned alignment) {
  rq::SingleType &single = this->acquireSingleType();
  rq::QualifiedType &qtype =
      this->acquireQualifiedType(single, flags, bound, alignment);
  return qtype;
}

} // namespace rq
