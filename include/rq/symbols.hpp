#pragma once

#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/iterators.hpp>
#include <rq/name.hpp>
#include <rq/node-list.hpp>
#include <rq/pre-value.hpp>
#include <rq/tokens.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/DenseMap.h>
#include <llvm/ADT/FoldingSet.h>
#include <llvm/ADT/Hashing.h>
#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/MemoryBufferRef.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace llvm {
class Value;
}

namespace rq {

struct Instruction;
struct BumpPtrAllocator;
struct ConstantInt;
struct ConstantArrayValue;
struct Constant;
struct PreReflectionValue;

enum class LazyState : std::uint_fast8_t {
  NONE,
  SURVEYED,
  DECLARING,
  DECLARED,
  IMPLEMENTING,
  IMPLEMENTED,
  ERROR
};

[[nodiscard]] RQ_ALWAYS_INLINE auto operator<=>(rq::LazyState rhs,
                                                rq::LazyState lhs) {
  return rq::getUnderlyingValue(rhs) <=> rq::getUnderlyingValue(lhs);
}

[[nodiscard]] inline llvm::StringRef getName(rq::LazyState state);

template <typename ParentParam, rq::SymbolInfoFlags FLAG_PARAM>
struct SimpleBranch;
template <typename ParentParam, rq::SymbolKind KIND_PARAM> struct SimpleLeaf;

// clang-format off
struct Symbol;
  using PartialType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::PARTIAL>;
    using IntegerLiteralType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::INTEGER_LITERAL_TYPE>;
    using FloatLiteralType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::FLOAT_LITERAL_TYPE>;
    using StringLiteralType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::STRING_LITERAL_TYPE>;
    using GlyphLiteralType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::GLYPH_LITERAL_TYPE>;
    using RandomSymbolType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::RANDOM_SYMBOL_TYPE>;
    using UninitType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::UNINIT_TYPE>;
    using IndeterminateType = rq::SimpleLeaf<rq::PartialType, rq::SymbolKind::INDETERMINATE_TYPE>;
  using WhilstType = rq::SimpleLeaf<rq::Symbol, rq::SymbolKind::WHILST_TYPE>;
  using DoType = rq::SimpleLeaf<rq::Symbol, rq::SymbolKind::DO_TYPE>;
  using FigurativeType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::FIGURATIVE>;
    using UnknownType = rq::SimpleLeaf<rq::FigurativeType, rq::SymbolKind::UNKNOWN_TYPE>;
    using InferenceType = rq::SimpleLeaf<rq::FigurativeType, rq::SymbolKind::INFERENCE_TYPE>;
    using VoidType = rq::SimpleLeaf<rq::FigurativeType, rq::SymbolKind::VOID_TYPE>;
    using NoReturnType = rq::SimpleLeaf<rq::FigurativeType, rq::SymbolKind::NO_RETURN_TYPE>;
  using ReflectionType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::REFLECTION_TYPE>;
    using ExpressionType = rq::SimpleLeaf<rq::ReflectionType, rq::SymbolKind::EXPRESSION_TYPE>;
    using ExpressionRangeType = rq::SimpleLeaf<rq::ReflectionType, rq::SymbolKind::EXPRESSION_RANGE_TYPE>;
    using SymbolRangeType = rq::SimpleLeaf<rq::ReflectionType, rq::SymbolKind::SYMBOL_RANGE_TYPE>;
  using FittingPrimitiveType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::FITTING_PRIMITIVE_TYPE>;
    using FittingFSIntType = rq::SimpleLeaf<rq::FittingPrimitiveType, rq::SymbolKind::FITTING_FSINT_TYPE>;
    using FittingFUIntType = rq::SimpleLeaf<rq::FittingPrimitiveType, rq::SymbolKind::FITTING_FUINT_TYPE>;
    using FittingLSIntType = rq::SimpleLeaf<rq::FittingPrimitiveType, rq::SymbolKind::FITTING_LSINT_TYPE>;
    using FittingLUIntType = rq::SimpleLeaf<rq::FittingPrimitiveType, rq::SymbolKind::FITTING_LUINT_TYPE>;
  using PlatformPrimitiveType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::PLATFORM_PRIMITIVE_TYPE>;
    using BooleanType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::BOOLEAN_TYPE>;
    using HalfType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::HALF_TYPE>;
    using SingleType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::SINGLE_TYPE>;
    using DoubleType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::DOUBLE_TYPE>;
    using QuadrupleType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::QUADRUPLE_TYPE>;
    using SIntType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::SINT_TYPE>;
    using UIntType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::UINT_TYPE>;
    using SSizeType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::SSIZE_TYPE>;
    using USizeType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::USIZE_TYPE>;
    using SIndexType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::SINDEX_TYPE>;
    using UIndexType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::UINDEX_TYPE>;
    using CharType = rq::SimpleLeaf<rq::PlatformPrimitiveType, rq::SymbolKind::CHAR_TYPE>;
  using StandardPrimitiveType = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::STANDARD_PRIMITIVE_TYPE>;
    using Binary16Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::BINARY16_TYPE>;
    using Binary32Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::BINARY32_TYPE>;
    using Binary64Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::BINARY64_TYPE>;
    using Binary128Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::BINARY128_TYPE>;
    using BFloat16Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::BFLOAT16_TYPE>;
    using AsciiType = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::ASCII_TYPE>;
    using Utf8Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::UTF8_TYPE>;
    using Utf32Type = rq::SimpleLeaf<rq::StandardPrimitiveType, rq::SymbolKind::UTF32_TYPE>;
  struct ScaledPrimitiveType;
    using ScaledSIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_SINT_TYPE>;
    using ScaledUIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_UINT_TYPE>;
    using ScaledFSIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_FSINT_TYPE>;
    using ScaledFUIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_FUINT_TYPE>;
    using ScaledLSIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_LSINT_TYPE>;
    using ScaledLUIntType = rq::SimpleLeaf<rq::ScaledPrimitiveType, rq::SymbolKind::SCALED_LUINT_TYPE>;
  using Attribute = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::MODIFIER | rq::SymbolInfoFlags::QUALIFIER>;
      using Modifier = rq::SimpleBranch<rq::Attribute, rq::SymbolInfoFlags::MODIFIER>;
        using NoModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::NO_MODIFIER>;
        using AnchorModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::ANCHOR_MODIFIER>;
        using InitsModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INITS_MODIFIER>;
        using ResidentModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::RESIDENT_MODIFIER>;
        using FlankModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::FLANK_MODIFIER>;
        using TransparentModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::TRANSPARENT_MODIFIER>;
        using OpaqueModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::OPAQUE_MODIFIER>;
        using PrivateModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PRIVATE_MODIFIER>;
        using PublicModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PUBLIC_MODIFIER>;
        using InternalModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INTERNAL_MODIFIER>;
        using ExportModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::EXPORT_MODIFIER>;
        using MutableModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::MUTABLE_MODIFIER>;
        using PartiallyMutableModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PARTIALLY_MUTABLE_MODIFIER>;
        using ConstantModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::CONSTANT_MODIFIER>;
        using EagerModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::EAGER_MODIFIER>;
        using LazyModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::LAZY_MODIFIER>;
        using PostModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::POST_MODIFIER>;
        using PreModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PRE_MODIFIER>;
        using AliasModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::ALIAS_MODIFIER>;
        using EnumeratorModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::ENUMERATOR_MODIFIER>;
        using ConceptModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::CONCEPT_MODIFIER>;
        using RuntimeModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::RUNTIME_MODIFIER>;
        using ComtimeModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::COMTIME_MODIFIER>;
        using AnytimeModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::ANYTIME_MODIFIER>;
        using PresetModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PRESET_MODIFIER>;
        using SingletonModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::SINGLETON_MODIFIER>;
        using CaptureModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::CAPTURE_MODIFIER>;
        using LinkedModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::LINKED_MODIFIER>;
        using InlineModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INLINE_MODIFIER>;
        using PureModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PURE_MODIFIER>;
        using ImpureModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::IMPURE_MODIFIER>;
        using StandardMangleModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::STANDARD_MANGLE_MODIFIER>;
        using MangleModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::MANGLE_MODIFIER>;
        using PadModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PAD_MODIFIER>;
        using PackModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::PACK_MODIFIER>;
        using EquivocalModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::EQUIVOCAL_MODIFIER>;
        using LikelyModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::LIKELY_MODIFIER>;
        using UnlikelyModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::UNLIKELY_MODIFIER>;
        using SupportedModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::SUPPORTED_MODIFIER>;
        using DepreciatedModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::DEPRECIATED_MODIFIER>;
        using ExperimentalModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::EXPERIMENTAL_MODIFIER>;
        using MovableModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::MOVABLE_MODIFIER>;
        using CopyableModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::COPYABLE_MODIFIER>;
        using InvariadicModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INVARIADIC_MODIFIER>;
        using VariadicModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::VARIADIC_MODIFIER>;
        using PolyadicModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::POLYADIC_MODIFIER>;
        using BestLocationModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::BEST_LOCATION_MODIFIER>;
        using LocationModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::LOCATION_MODIFIER>;
        using TemplateModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::TEMPLATE_MODIFIER>;
        using OverloadModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::OVERLOAD_MODIFIER>;
        using ConstraintModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::CONSTRAINT_MODIFIER>;
        using ManualModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::MANUAL_MODIFIER>;
        using AutoModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::AUTO_MODIFIER>;
        using DirectModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::DIRECT_MODIFIER>;
        using VirtualModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::VIRTUAL_MODIFIER>;
        using VirualModifier = rq::VirtualModifier;
        using RequireModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::REQUIRE_MODIFIER>;
        using EnsureModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::ENSURE_MODIFIER>;
        using InherentElementCountModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_ELEMENT_COUNT_MODIFIER>;
        using InherentAtModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_AT_MODIFIER>;
        using InherentDestroyModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_DESTROY_MODIFIER>;
        using InherentPeekModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_PEEK_MODIFIER>;
        using InherentConsumeModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_CONSUME_MODIFIER>;
        using InherentProbeModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_PROBE_MODIFIER>;
        using InherentIterateModifier = rq::SimpleLeaf<rq::Modifier, rq::SymbolKind::INHERENT_ITERATE_MODIFIER>;
      using Qualifier = rq::SimpleBranch<rq::Attribute, rq::SymbolInfoFlags::QUALIFIER>;
        using NoMutQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::NO_MUT_QUALIFIER>;
        using PartialMutQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::PARTIAL_MUT_QUALIFIER>;
        using MutQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::MUT_QUALIFIER>;
        using NoBoundQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::NO_BOUND_QUALIFIER>;
        using BoundQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::BOUND_QUALIFIER>;
        using NoAlignQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::NO_ALIGN_QUALIFIER>;
        using AlignQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::ALIGN_QUALIFIER>;
        using NoUninitQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::NO_UNINIT_QUALIFIER>;
        using UninitQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::UNINIT_QUALIFIER>;
        using NoTextualQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::NO_TEXTUAL_QUALIFIER>;
        using TextualQualifier = rq::SimpleLeaf<rq::Qualifier, rq::SymbolKind::TEXTUAL_QUALIFIER>;
  struct AttachedAttribute;
    struct AttachedModifier;
    struct AttachedQualifier;
  struct BuiltinConcept;
    using AnyConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ANY_CONCEPT>;
    using TypeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::TYPE_CONCEPT>;
    using ComtimeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::COMTIME_CONCEPT>;
    using RuntimeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::RUNTIME_CONCEPT>;
    using AnytimeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ANYTIME_CONCEPT>;
    using IteratorConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ITERATOR_CONCEPT>;
    using RouteConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ROUTE_CONCEPT>;
    using FigurativeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FIGURATIVE_CONCEPT>;
    using ReflectionConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::REFLECTION_CONCEPT>;
    using PrimitiveConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PRIMITIVE_CONCEPT>;
    using FittingPrimitiveConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FITTING_PRIMITIVE_CONCEPT>;
    using PlatformPrimitiveConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PLATFORM_PRIMITIVE_CONCEPT>;
    using StandardPrimitiveConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::STANDARD_PRIMITIVE_CONCEPT>;
    using ScaledPrimitiveConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SCALED_PRIMITIVE_CONCEPT>;
    using SignedConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SIGNED_CONCEPT>;
    using UnsignedConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::UNSIGNED_CONCEPT>;
    using IntConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INT_CONCEPT>;
    using ExactIntConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::EXACT_INT_CONCEPT>;
    using FastIntConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FAST_INT_CONCEPT>;
    using LeastIntConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LEAST_INT_CONCEPT>;
    using FloatConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FLOAT_CONCEPT>;
    using BinaryConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::BINARY_CONCEPT>;
    using BFloatConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::BFLOAT_CONCEPT>;
    using GlyphConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::GLYPH_CONCEPT>;
    using ConceptConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONCEPT_CONCEPT>;
    using SubsymbolConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SUBSYMBOL_CONCEPT>;
    using ArrayConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ARRAY_CONCEPT>;
    using StackArrayConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::STACK_ARRAY_CONCEPT>;
    using RefConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::REF_CONCEPT>;
    using PtrConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PTR_CONCEPT>;
    using SliceConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SLICE_CONCEPT>;
    using SplitConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SPLIT_CONCEPT>;
    using CompositionConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::COMPOSITION_CONCEPT>;
    using AdaptionConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ADAPTION_CONCEPT>;
    using ModuleConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MODULE_CONCEPT>;
    using ImportConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::IMPORT_CONCEPT>;
    using PortalConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PORTAL_CONCEPT>;
    using RealizationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::REALIZATION_CONCEPT>;
    using ConformityConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONFORMITY_CONCEPT>;
    using TripConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::TRIP_CONCEPT>;
    using JuxtConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::JUXT_CONCEPT>;
    using SequenceConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SEQUENCE_CONCEPT>;
    using IntervalConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INTERVAL_CONCEPT>;
    using InfiniteSequenceConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INFINITE_SEQUENCE_CONCEPT>;
    using FiniteSequenceConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FINITE_SEQUENCE_CONCEPT>;
    using EagerDeclarationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::EAGER_DECLARATION_CONCEPT>;
    using AnchorConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ANCHOR_CONCEPT>;
    using EnumeratorConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENUMERATOR_CONCEPT>;
    using VariableConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIABLE_CONCEPT>;
    using EagerVariableConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::EAGER_VARIABLE_CONCEPT>;
    using PostEagerVariableConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::POST_EAGER_VARIABLE_CONCEPT>;
    using PreEagerVariableConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PRE_EAGER_VARIABLE_CONCEPT>;
    using ParameterConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PARAMETER_CONCEPT>;
    using SignatureParameterConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SIGNATURE_PARAMETER_CONCEPT>;
    using LayoutParameterConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAYOUT_PARAMETER_CONCEPT>;
    using ParameterListConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PARAMETER_LIST_CONCEPT>;
    using SignatureConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SIGNATURE_CONCEPT>;
    using LayoutConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAYOUT_CONCEPT>;
    using PlacementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PLACEMENT_CONCEPT>;
    using SynonymConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SYNONYM_CONCEPT>;
    using SymbolTableConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SYMBOL_TABLE_CONCEPT>;
    using NamespaceConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::NAMESPACE_CONCEPT>;
    using EagerScopingStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::EAGER_SCOPING_STATEMENT_CONCEPT>;
    using IfStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::IF_STATEMENT_CONCEPT>;
    using ElseIfStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ELSE_IF_STATEMENT_CONCEPT>;
    using ElseStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ELSE_STATEMENT_CONCEPT>;
    using SwitchStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SWITCH_STATEMENT_CONCEPT>;
    using CaseStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CASE_STATEMENT_CONCEPT>;
    using ForStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FOR_STATEMENT_CONCEPT>;
    using WhileStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::WHILE_STATEMENT_CONCEPT>;
    using ScopeStatementConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SCOPE_STATEMENT_CONCEPT>;
    using ImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::IMPLEMENTATION_CONCEPT>;
    using OverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::OVERLOAD_CONCEPT>;
    using SpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SPECIALIZATION_CONCEPT>;
    using TemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::TEMPLATE_CONCEPT>;
    using ClassImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CLASS_IMPLEMENTATION_CONCEPT>;
    using ClassOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CLASS_OVERLOAD_CONCEPT>;
    using ClassSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CLASS_SPECIALIZATION_CONCEPT>;
    using ClassTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CLASS_TEMPLATE_CONCEPT>;
    using EnumImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENUM_IMPLEMENTATION_CONCEPT>;
    using EnumOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENUM_OVERLOAD_CONCEPT>;
    using EnumSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENUM_SPECIALIZATION_CONCEPT>;
    using EnumTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENUM_TEMPLATE_CONCEPT>;
    using InterfaceImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INTERFACE_IMPLEMENTATION_CONCEPT>;
    using InterfaceOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INTERFACE_OVERLOAD_CONCEPT>;
    using InterfaceSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INTERFACE_SPECIALIZATION_CONCEPT>;
    using InterfaceTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INTERFACE_TEMPLATE_CONCEPT>;
    using AdapterImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ADAPTER_IMPLEMENTATION_CONCEPT>;
    using AdapterOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ADAPTER_OVERLOAD_CONCEPT>;
    using AdapterSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ADAPTER_SPECIALIZATION_CONCEPT>;
    using AdapterTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ADAPTER_TEMPLATE_CONCEPT>;
    using ProcImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PROC_IMPLEMENTATION_CONCEPT>;
    using ProcOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PROC_OVERLOAD_CONCEPT>;
    using ProcSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PROC_SPECIALIZATION_CONCEPT>;
    using ProcTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PROC_TEMPLATE_CONCEPT>;
    using LazyVariableImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT>;
    using LazyVariableOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAZY_VARIABLE_OVERLOAD_CONCEPT>;
    using LazyVariableSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAZY_VARIABLE_SPECIALIZATION_CONCEPT>;
    using LazyVariableTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAZY_VARIABLE_TEMPLATE_CONCEPT>;
    using AliasImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ALIAS_IMPLEMENTATION_CONCEPT>;
    using AliasOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ALIAS_OVERLOAD_CONCEPT>;
    using AliasSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ALIAS_SPECIALIZATION_CONCEPT>;
    using AliasTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ALIAS_TEMPLATE_CONCEPT>;
    using ConceptImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONCEPT_IMPLEMENTATION_CONCEPT>;
    using ConceptOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONCEPT_OVERLOAD_CONCEPT>;
    using ConceptSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONCEPT_SPECIALIZATION_CONCEPT>;
    using ConceptTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONCEPT_TEMPLATE_CONCEPT>;
    using VariantImplementationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIANT_IMPLEMENTATION_CONCEPT>;
    using VariantOverloadConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIANT_OVERLOAD_CONCEPT>;
    using VariantSpecializationConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIANT_SPECIALIZATION_CONCEPT>;
    using VariantTemplateConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIANT_TEMPLATE_CONCEPT>;
    using AttributeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ATTRIBUTE_CONCEPT>;
    using ModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MODIFIER_CONCEPT>;
    using AnchorModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ANCHOR_MODIFIER_CONCEPT>;
    using ForkedInitializationModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::FORKED_INITIALIZATION_MODIFIER_CONCEPT>;
    using ContainerModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONTAINER_MODIFIER_CONCEPT>;
    using VisibilityModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VISIBILITY_MODIFIER_CONCEPT>;
    using AccessModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ACCESS_MODIFIER_CONCEPT>;
    using MutabilityModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MUTABILITY_MODIFIER_CONCEPT>;
    using EvaluationTimeModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::EVALUATION_TIME_MODIFIER_CONCEPT>;
    using DialectModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::DIALECT_MODIFIER_CONCEPT>;
    using TenureModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::TENURE_MODIFIER_CONCEPT>;
    using InitializationTimeModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INITIALIZATION_TIME_MODIFIER_CONCEPT>;
    using ClosureModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CLOSURE_MODIFIER_CONCEPT>;
    using LinkageModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LINKAGE_MODIFIER_CONCEPT>;
    using SideEffectsModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SIDE_EFFECTS_MODIFIER_CONCEPT>;
    using MangleModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MANGLE_MODIFIER_CONCEPT>;
    using PackModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::PACK_MODIFIER_CONCEPT>;
    using BranchTrendModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::BRANCH_TREND_MODIFIER_CONCEPT>;
    using SupportNoticeModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::SUPPORT_NOTICE_MODIFIER_CONCEPT>;
    using MovableModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MOVABLE_MODIFIER_CONCEPT>;
    using CopyableModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::COPYABLE_MODIFIER_CONCEPT>;
    using VariadicModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VARIADIC_MODIFIER_CONCEPT>;
    using PolyadicModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::POLYADIC_MODIFIER_CONCEPT>;
    using OffsetModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::OFFSET_MODIFIER_CONCEPT>;
    using LazyDeclarationModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::LAZY_DECLARATION_MODIFIER_CONCEPT>;
    using ConstraintModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::CONSTRAINT_MODIFIER_CONCEPT>;
    using DeductionModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::DEDUCTION_MODIFIER_CONCEPT>;
    using VirtualityModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::VIRTUALITY_MODIFIER_CONCEPT>;
    using RequireModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::REQUIRE_MODIFIER_CONCEPT>;
    using EnsureModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ENSURE_MODIFIER_CONCEPT>;
    using InherentModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::INHERENT_MODIFIER_CONCEPT>;
    using QualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::QUALIFIER_CONCEPT>;
    using MutQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::MUT_QUALIFIER_CONCEPT>;
    using BoundQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::BOUND_QUALIFIER_CONCEPT>;
    using AlignQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ALIGN_QUALIFIER_CONCEPT>;
    using UninitQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::UNINIT_QUALIFIER_CONCEPT>;
    using TextualQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::TEXTUAL_QUALIFIER_CONCEPT>;
    using AttachedAttributeConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ATTACHED_ATTRIBUTE_CONCEPT>;
    using AttachedModifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ATTACHED_MODIFIER_CONCEPT>;
    using AttachedQualifierConcept = rq::SimpleLeaf<rq::BuiltinConcept, rq::SymbolKind::ATTACHED_QUALIFIER_CONCEPT>;
  using VariadicArgumentsType = rq::SimpleLeaf<rq::Symbol, rq::SymbolKind::VARIADIC_ARGUMENTS_TYPE>;
  struct QualifiedType;
  struct Wrap;
  using Subsymbol = rq::SimpleBranch<rq::Symbol, rq::SymbolInfoFlags::SUBSYMBOL>;
    using Array = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::ARRAY_SUBSYMBOL>;
    struct SpecializedArraySubsymbol;
    using StackArray = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::STACK_ARRAY_SUBSYMBOL>;
    using Ref = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::REF_SUBSYMBOL>;
    using Ptr = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::PTR_SUBSYMBOL>;
    using Slice = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::SLICE_SUBSYMBOL>;
    using Split = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::SPLIT_SUBSYMBOL>;
    using Generic = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::GENERIC_SUBSYMBOL>;
    using Composition = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::COMPOSITION_SUBSYMBOL>;
    using Adaption = rq::SimpleLeaf<rq::Subsymbol, rq::SymbolKind::ADAPTION_SUBSYMBOL>;
    struct SpecializedAdaptionSubsymbol;
    struct SequenceSubsymbol;
      using IntervalSubsymbol = rq::SimpleLeaf<rq::SequenceSubsymbol, rq::SymbolKind::INTERVAL_SUBSYMBOL>;
      using InfiniteSequenceSubsymbol = rq::SimpleLeaf<rq::SequenceSubsymbol, rq::SymbolKind::INFINITE_SEQUENCE_SUBSYMBOL>;
      using FiniteSequenceSubsymbol = rq::SimpleLeaf<rq::SequenceSubsymbol, rq::SymbolKind::FINITE_SEQUENCE_SUBSYMBOL>;
  struct Realization;
  struct Conformity;
  struct JuxtType;
  struct Trip;
  struct SynonymType;
    struct UnidentifiedSynonymType;
    struct IdentifiedSynonymType;
  struct Import;
  struct Parameter;
    using SignatureParameter = rq::SimpleLeaf<rq::Parameter, rq::SymbolKind::SIGNATURE_PARAMETER>;
    using LayoutParameter = rq::SimpleLeaf<rq::Parameter, rq::SymbolKind::LAYOUT_PARAMETER>;
  struct ParameterList;
    struct SignatureType;
    struct LayoutType;
  struct PlacementType;
  struct TableMember;
    struct Polymorph;
      struct ClassPolymorph;
      struct EnumPolymorph;
      struct InterfacePolymorph;
      struct AdapterPolymorph;
      struct ProcPolymorph;
      struct LazyVariablePolymorph;
      struct AliasPolymorph;
      struct VariantPolymorph;
      struct ConceptPolymorph;
    struct EagerDeclaration;
      struct Enumerator;
      struct Anchor;
      struct EagerVariable;
        struct PostEagerVariable;
        struct PreEagerVariable;
    struct SymbolTable;
      struct CTable;
      struct Module;
      struct EagerScope;
        struct ScopeStatement;
        struct WhileStatement;
        struct ForStatement;
        struct CaseStatement;
        struct SwitchStatement;
        struct IfStatement;
        struct ElseIfStatement;
        struct ElseStatement;
        struct FoldStatement;
      struct NamedTable;
        struct Namespace;
        struct LazyDeclaration;
          struct Implementation;
            struct Enum;
              struct EnumOverload;
              struct EnumSpecialization;
            struct LazyVariable;
              struct LazyVariableOverload;
              struct LazyVariableSpecialization;
            struct Adapter;
              struct AdapterOverload;
              struct AdapterSpecialization;
            struct Interface;
              struct InterfaceOverload;
              struct InterfaceSpecialization;
            struct Class;
              struct ClassOverload;
              struct ClassSpecialization;
            struct Proc;
              struct ProcOverload;
              struct ProcSpecialization;
            struct Route;
              struct Alias;
                struct AliasOverload;
                struct AliasSpecialization;
                struct Portal;
            struct UserConcept;
              struct UserConceptOverload;
              struct UserConceptSpecialization;
            struct Variant;
              struct VariantOverload;
              struct VariantSpecialization;
          struct Template;
            struct EnumTemplate;
            struct ClassTemplate;
            struct InterfaceTemplate;
            struct AdapterTemplate;
            struct ProcTemplate;
            struct LazyVariableTemplate;
            struct AliasTemplate;
            struct ConceptTemplate;
            struct VariantTemplate;

// the following have Symbol as direct base but dont cleany fit into the tree
struct Local; // EagerScope, EagerVariable
// clang-format on

struct Symbol : public rq::Entity {
  using Self = rq::Symbol;

  explicit RQ_ALWAYS_INLINE Symbol(rq::SymbolKind kind);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPartialType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsWrap() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAny() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsIterator() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsRoute() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsFigurative() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsReflectionType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPrimitiveType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsFittingPrimitiveType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPlatformPrimitiveType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsStandardPrimitiveType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsScaledPrimitiveType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConcept() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSubsymbol() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsArray() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsStackArray() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsRef() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSlice() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSplit() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsComposition() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAdaption() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsModule() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsImport() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPortal() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsRealization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConformity() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTrip() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsJuxtType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSequence() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInterval() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInfiniteSequence() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsFiniteSequence() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEagerDeclaration() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAnchor() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnumerator() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariable() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEagerVariable() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPostEagerVariable() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPreEagerVariable() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsParameter() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSignatureParameter() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLayoutParameter() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsParameterList() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSignatureType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLayoutType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPlacementType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSynonymType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSymbolTable() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsNamespace() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEagerScopingStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsIfStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsElseIfStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsElseStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSwitchStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsCaseStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsForStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsWhileStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsScopeStatement() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsClassImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsClassOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsClassSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsClassTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnumImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnumOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnumSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnumTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInterfaceImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInterfaceOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInterfaceSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInterfaceTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAdapterImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAdapterOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAdapterSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAdapterTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsProcImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsProcOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsProcSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsProcTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLazyVariableImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLazyVariableOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLazyVariableSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLazyVariableTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAliasImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAliasOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAliasSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAliasTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConceptImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConceptOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConceptSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConceptTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariantImplementation() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariantOverload() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariantSpecialization() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariantTemplate() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAttribute() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAnchorModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsForkedInitializationModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsContainerModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVisibilityModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAccessModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsMutabilityModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEvaluationTimeModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsDialectModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTenureModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInitializationTimeModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsClosureModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLinkageModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSideEffectsModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsMangleModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPackModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsBranchTrendModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsSupportNoticeModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsMovableModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsCopyableModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVariadicModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsPolyadicModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOffsetModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsLazyDeclarationModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConstraintModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsDeductionModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsVirtualityModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsRequireModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEnsureModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInherentModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsMutQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsBoundQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAlignQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsUninitQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTextualQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAttachedAttribute() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAttachedModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsAttachedQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolKind getOuterSymbolKind() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierCategory
  getModifierCategory() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierCategory
  getQualifierCategory() const;
};

template <typename ParentParam, rq::SymbolInfoFlags FLAG_PARAM>
struct SimpleBranch : public ParentParam {
  using Parent = ParentParam;
  static constexpr rq::SymbolInfoFlags FLAG = FLAG_PARAM;
  using Self = rq::SimpleBranch<Parent, FLAG>;

  template <typename... ParentConstructorArgsNParam>
  explicit RQ_ALWAYS_INLINE
  SimpleBranch(rq::SymbolKind kind, ParentConstructorArgsNParam &&...n_args);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

template <typename ParentParam, rq::SymbolKind KIND_PARAM>
struct SimpleLeaf final : public ParentParam {
  using Parent = ParentParam;
  static constexpr rq::SymbolKind KIND = KIND_PARAM;
  using Self = rq::SimpleLeaf<Parent, KIND>;

  template <typename... ParentConstructorArgsNParam>
  explicit RQ_ALWAYS_INLINE SimpleLeaf(ParentConstructorArgsNParam &&...n_args);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  template <typename... ArgNParam>
  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const ArgNParam &...arg_n) {
    Parent::Profile(inout_id, KIND, arg_n...);
  }
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const {
    Parent::Profile(inout_id);
  }
};

constexpr unsigned MAX_SCALED_PRIMITIVE_DEPTH = 1024;

struct ScaledPrimitiveType : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::ScaledPrimitiveType;

  unsigned _depth;

  explicit RQ_ALWAYS_INLINE ScaledPrimitiveType(rq::SymbolKind kind,
                                                unsigned depth);

  [[nodiscard]] RQ_ALWAYS_INLINE unsigned getDepth() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             rq::SymbolKind kind, unsigned depth);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct BuiltinConcept : public rq::Symbol {
  using Self = rq::BuiltinConcept;

  rq::Entity *_predecessor_ptr;

  explicit RQ_ALWAYS_INLINE BuiltinConcept(rq::SymbolKind kind);
  explicit RQ_ALWAYS_INLINE BuiltinConcept(rq::SymbolKind kind,
                                           rq::Entity &predecessors);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &getPredecessor() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getPredecessor();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AttachedAttribute : public rq::Symbol {
  using Self = rq::AttachedAttribute;

  rq::Attribute &_attribute;
  rq::Entity &_attachment;

  explicit RQ_ALWAYS_INLINE AttachedAttribute(rq::SymbolKind kind,
                                              rq::Attribute &attribute,
                                              rq::Entity &attachment);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Attribute &getAttribute() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Attribute &getAttribute();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &getAttachment() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getAttachment();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AttachedModifier final : public rq::AttachedAttribute,
                                public llvm::FoldingSetNode {
  using Self = rq::AttachedModifier;

  explicit RQ_ALWAYS_INLINE AttachedModifier(rq::Modifier &modifier,
                                             rq::Entity &attachment);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Modifier &getModifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Modifier &getModifier();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Modifier &modifier,
                             const rq::Entity &attachment);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct AttachedQualifier final : public rq::AttachedAttribute,
                                 public llvm::FoldingSetNode {
  using Self = rq::AttachedQualifier;

  explicit RQ_ALWAYS_INLINE AttachedQualifier(rq::Qualifier &qualifier,
                                              rq::Entity &attachment);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Qualifier &getQualifier() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Qualifier &getQualifier();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Qualifier &qualifier,
                             const rq::Entity &attachment);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct QualifiedType final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::QualifiedType;

  rq::Symbol *_type_ptr;
  rq::QualifierFuseFlags _qualifier_fuse_flags;
  unsigned _bound;
  unsigned _alignment;

  explicit RQ_ALWAYS_INLINE QualifiedType(rq::Symbol &type,
                                          rq::QualifierFuseFlags qualifiers,
                                          unsigned bound, unsigned alignment);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &getType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &getType();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifierFuseFlags getFlags() const;
  [[nodiscard]] RQ_ALWAYS_INLINE unsigned getBound() const;
  [[nodiscard]] RQ_ALWAYS_INLINE unsigned getAlignment() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Symbol &type,
                             rq::QualifierFuseFlags qualifiers, unsigned bound,
                             unsigned alignment);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct Wrap final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Wrap;

  rq::Symbol &_wrapper;
  rq::QualifiedType &_wrapped;

  explicit RQ_ALWAYS_INLINE Wrap(rq::Symbol &wrapper,
                                 rq::QualifiedType &wrapped);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &getWrapper();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &getWrapper() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getWrapped();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getWrapped() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Symbol &wrapper,
                             const rq::QualifiedType &wrapped);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct SpecializedArraySubsymbol final : public rq::Subsymbol,
                                         public llvm::FoldingSetNode {
  using Self = rq::SpecializedArraySubsymbol;

  std::size_t count;

  explicit RQ_ALWAYS_INLINE SpecializedArraySubsymbol(std::size_t count);

  [[nodiscard]] RQ_ALWAYS_INLINE std::size_t getCount() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             std::size_t count);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct SpecializedAdaptionSubsymbol final : public rq::Subsymbol,
                                            public llvm::FoldingSetNode {
  using Self = rq::SpecializedAdaptionSubsymbol;

  rq::Symbol &_adapted_type;

  explicit RQ_ALWAYS_INLINE
  SpecializedAdaptionSubsymbol(rq::Symbol &adapted_type);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol &getAdaptedType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol &getAdaptedType();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Symbol &adapted_type);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct Realization final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Realization; // Reciever==>Interface

  rq::QualifiedType &_reciever;
  rq::Interface &_interface;

  explicit RQ_ALWAYS_INLINE Realization(rq::QualifiedType &reciever,
                                        rq::Interface &interface);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getReciever() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getReciever();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Interface &getInterface() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Interface &getInterface();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::QualifiedType &reciever,
                             const rq::Interface &interface);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct Conformity final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Conformity; // A-->Interface

  rq::Interface &_interface;
  rq::Adapter &_adapter;

  explicit RQ_ALWAYS_INLINE Conformity(rq::Interface &interface,
                                       rq::Adapter &adapter);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Interface &getInterface() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Interface &getInterface();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Adapter &getAdapter() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Adapter &getAdapter();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Interface &interface,
                             const rq::Adapter &adapter);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct JuxtType final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::JuxtType;

  rq::NodeList<rq::QualifiedType> _type_list;

  explicit RQ_ALWAYS_INLINE
  JuxtType(rq::NodeList<rq::QualifiedType> &&type_list);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListSubrange<rq::QualifiedType>
  getItemSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::QualifiedType>
  getItemSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::QualifiedType>
  getConstItemSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::NodeList<rq::QualifiedType> &type_list);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct Trip final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Trip;

  rq::NodeList<rq::Entity> _entity_list;

  explicit RQ_ALWAYS_INLINE Trip(rq::NodeList<rq::Entity> &&entity_list);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListSubrange<rq::Entity>
  getItemSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::Entity>
  getItemSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListSubrange<rq::Entity>
  getConstItemSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::NodeList<rq::Entity> &entity_list);
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct SynonymType : public rq::Symbol {
  using Self = rq::SynonymType;

  rq::Symbol *_original_ptr;
  rq::Module *_module_ptr;
  std::uint64_t _uid;
  explicit RQ_ALWAYS_INLINE SynonymType(rq::SymbolKind kind,
                                        rq::Symbol &original,
                                        rq::Module &module, std::uint64_t uid);

  [[nodiscard]] const rq::Symbol &getOriginal() const;
  [[nodiscard]] rq::Symbol &getOriginal();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &getModule() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Module &getModule();
  [[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t getUid() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct UnidentifiedSynonymType final : public rq::SynonymType {
  using Self = rq::UnidentifiedSynonymType;

  explicit RQ_ALWAYS_INLINE UnidentifiedSynonymType(rq::Symbol &original,
                                                    rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct IdentifiedSynonymType final : public rq::SynonymType {
  using Self = rq::IdentifiedSynonymType;
  explicit RQ_ALWAYS_INLINE IdentifiedSynonymType(rq::Symbol &original,
                                                  rq::Module &module,
                                                  std::uint64_t uid);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct SequenceSubsymbol : public rq::Subsymbol, public llvm::FoldingSetNode {
  using Self = rq::SequenceSubsymbol;

  rq::WhilstKind _condition;
  rq::DoKind _step;

  explicit RQ_ALWAYS_INLINE SequenceSubsymbol(rq::SymbolKind kind,
                                              rq::WhilstKind condition,
                                              rq::DoKind step);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::WhilstKind getCondition() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::DoKind getStep() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             rq::SymbolKind kind, rq::WhilstKind condition,
                             rq::DoKind step);
  inline void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct Import final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Import;

  rq::Import *_next_ptr{nullptr};
  rq::NodeList<rq::Expression> _expression_list{};
  rq::Module &_imported;
  rq::Module &_module;
  rq::Portal *_first_portal_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Import(rq::Module &imported, rq::Module &module);

  RQ_ALWAYS_INLINE void addExpression(rq::BumpPtrAllocator &allocator,
                                      rq::Expression &expression);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression> &
  getExpressionList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression>
  getExpressionList() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &getImported() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Module &getImported();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Module &getModule() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Module &getModule();
  RQ_ALWAYS_INLINE void addPortal(rq::Portal &portal);
  [[nodiscard]] rq::NextSubrange<rq::Portal> getPortalSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Portal> getPortalSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Portal>
  getConstPortalSubrange() const;

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Module &imported,
                             const rq::Module &module);
  inline void Profile(llvm::FoldingSetNodeID &inout_id) const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

enum class ParameterInfoFlags : std::uint_fast8_t {
  NONE = 0,

  POSITIONAL = rq::getBit(0),
  NONPOSITIONAL = rq::getBit(1),
  LOCKED = rq::getBit(2)
};

RQ_DEFINE_FLAGS(rq::ParameterInfoFlags);

struct ParameterDetail final {
  using Self = rq::ParameterDetail;

  rq::Name _name;
  rq::QualifiedType *_type_ptr;
  rq::ModifierFuseFlags _modifier_fuse_flags;
  rq::ParameterInfoFlags _param_info_flags;
  rq::Entity *_default_ptr;
  std::optional<unsigned> _location;

  explicit RQ_ALWAYS_INLINE
  ParameterDetail(rq::Name name, rq::QualifiedType &type,
                  rq::ModifierFuseFlags modifier_fuse_flags,
                  rq::ParameterInfoFlags param_info_flags,
                  rq::Entity *default_ptr,
                  std::optional<unsigned> location = std::nullopt);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getType();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
  getModifierFuseFlags() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterInfoFlags
  getParameterInfoFlags() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity *getDefaultPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity *getDefaultPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE std::optional<unsigned> getLocation() const;
};

struct Parameter : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::Parameter;

  rq::Parameter *_next_ptr;
  rq::Name _name;
  rq::QualifiedType *_type_ptr;
  rq::ModifierFuseFlags _modifier_fuse_flags;
  rq::ParameterInfoFlags _param_info_flags;
  rq::Entity *_default_ptr;
  unsigned _location;

  explicit RQ_ALWAYS_INLINE
  Parameter(rq::SymbolKind kind, rq::Parameter *next_ptr, rq::Name name,
            rq::QualifiedType &type, rq::ModifierFuseFlags modifier_flags,
            rq::ParameterInfoFlags param_flags, rq::Entity *default_ptr,
            unsigned location);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Parameter *getNextPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Parameter *getNextPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getType();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
  getModifierFuseFlags() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ParameterInfoFlags
  getParameterFlags() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity *getDefaultPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity *getDefaultPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE unsigned getLocation() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             rq::SymbolKind kind, const rq::Parameter *next_ptr,
                             rq::Name name, const rq::QualifiedType &type,
                             rq::ModifierFuseFlags modifier_fuse_flags,
                             rq::ParameterInfoFlags param_flags,
                             const rq::Entity *default_ptr, unsigned location);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct ParameterListDetail final {
  using Self = ParameterListDetail;

  llvm::SmallVector<rq::ParameterDetail, 2> _parameter_detail_list{};
  rq::ParameterInfoFlags _flags{rq::ParameterInfoFlags::POSITIONAL};
  rq::ParameterInfoFlags _found_parameter_marks{rq::ParameterInfoFlags::NONE};

  explicit RQ_ALWAYS_INLINE ParameterListDetail() = default;

  [[nodiscard]] RQ_ALWAYS_INLINE bool getFoundPositionalParametersEnd() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getFoundNonpositionalParametersBegin() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getFoundLockedParametersBegin() const;
  RQ_ALWAYS_INLINE void appendPositionaParametersEnd();
  RQ_ALWAYS_INLINE void appendNonpositionalParametersBegin();
  RQ_ALWAYS_INLINE void appendLockedParametersBegin();
  RQ_ALWAYS_INLINE void
  appendParameter(rq::Name name, rq::QualifiedType &type,
                  rq::ModifierFuseFlags modifier_fuse_flags,
                  rq::Entity *default_ptr,
                  std::optional<unsigned> location = std::nullopt);
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::ArrayRef<rq::ParameterDetail>
  getParameterDetailSpan() const;
};

struct ParameterList : public rq::Symbol {
  using Self = rq::ParameterList;

  rq::Parameter *_first_ptr;

  explicit RQ_ALWAYS_INLINE ParameterList(rq::SymbolKind kind,
                                          rq::Parameter *first_parameter_ptr);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Parameter>
  getParameterSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Parameter>
  getConstParameterSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Parameter>
  getParameterSubrange();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct SignatureType final : public rq::ParameterList,
                             public llvm::FoldingSetNode {
  using Self = rq::SignatureType;

  rq::QualifiedType *_return_type_ptr;
  rq::Name _return_name;

  explicit RQ_ALWAYS_INLINE SignatureType(rq::Parameter *first_parameter_ptr,
                                          rq::QualifiedType &return_type,
                                          rq::Name return_name);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getReturnType() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getReturnType();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getReturnName() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Parameter *first_parameter_ptr,
                             const rq::QualifiedType &return_type,
                             rq::Name return_name);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct LayoutType final : public rq::ParameterList,
                          public llvm::FoldingSetNode {
  using Self = rq::LayoutType;

  explicit RQ_ALWAYS_INLINE LayoutType(rq::Parameter *first_parameter_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Parameter *first_parameter_ptr);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct PlacementType final : public rq::Symbol, public llvm::FoldingSetNode {
  using Self = rq::PlacementType;

  rq::Proc *_proc_ptr;

  explicit RQ_ALWAYS_INLINE PlacementType(rq::Proc &function);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Proc &getProc() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Proc &getProc();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const rq::Proc &function);

  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const;
};

struct TableMember : public rq::Symbol {
  using Self = rq::TableMember;

  rq::SymbolTable *_container_ptr{nullptr};
  rq::Module *_module_ptr{nullptr};
  rq::ModifierFuseFlags _modifier_fuse_flags{rq::ModifierFuseFlags::NONE};

  explicit RQ_ALWAYS_INLINE TableMember(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setContainer(rq::SymbolTable &container);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *getContainerPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *getContainerPtr() const;
  RQ_ALWAYS_INLINE void setModule(rq::Module &module);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Module *getModulePtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Module *getModulePtr();
  RQ_ALWAYS_INLINE void
  setModifierFuseFlags(rq::ModifierFuseFlags modifier_fuse_flags);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModifierFuseFlags
  getModifierFuseFlags() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EagerDeclaration : public rq::TableMember {
  using Self = rq::EagerDeclaration;

  rq::Name _name{};
  rq::SymbolTable *_host_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EagerDeclaration(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setName(rq::Name name);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;
  RQ_ALWAYS_INLINE void setHost(rq::SymbolTable &host);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *getHostPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *getHostPtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Anchor final : public rq::EagerDeclaration {
  using Self = rq::Anchor;

  rq::EagerScope *_vessel_ptr{nullptr};
  rq::PreReflectionValue *_first_reflection_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Anchor();

  RQ_ALWAYS_INLINE void setVessel(rq::EagerScope &scope);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::EagerScope *getVesselPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::EagerScope *getVesselPtr() const;
  RQ_ALWAYS_INLINE void addReflection(rq::PreReflectionValue &reflection);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::PreReflectionValue>
  getReflectionSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrangeConst() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Enumerator final : public rq::EagerDeclaration {
  using Self = rq::Enumerator;

  rq::ConstantInt *_word_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Enumerator();

  RQ_ALWAYS_INLINE void setWord(rq::ConstantInt &word);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantInt *getWordPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantInt *getWordPtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EagerVariable : public rq::EagerDeclaration {
  using Self = rq::EagerVariable;

  rq::QualifiedType *_type_ptr{nullptr};
  rq::PreReflectionValue *_first_reflection_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EagerVariable(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setQualifiedType(rq::QualifiedType &type);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *getQualifiedTypePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
  getQualifiedTypePtr() const;
  RQ_ALWAYS_INLINE void addReflection(rq::PreReflectionValue &reflection);
  RQ_ALWAYS_INLINE void invalidateReflections();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::PreReflectionValue>
  getReflectionSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrangeConst() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct PostEagerVariable : public rq::EagerVariable {
  using Self = rq::PostEagerVariable;

  llvm::Value *_llvm_value_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PostEagerVariable();

  RQ_ALWAYS_INLINE void setLlvmValue(llvm::Value &llvm_value);
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::Value *getLlvmValuePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const llvm::Value *getLlvmValuePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct PreEagerVariable : public rq::EagerVariable {
  using Self = rq::PreEagerVariable;

  rq::PreMultiHandle _value_handle{};

  explicit RQ_ALWAYS_INLINE PreEagerVariable();

  RQ_ALWAYS_INLINE void setValueHandle(rq::PreMultiHandle handle);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreMultiHandle getValueHandle() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreMultiHandle takeValueHandle();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ContainingTableIteratorPolicy final {
  using State = rq::SymbolTable;

  RQ_ALWAYS_INLINE void next(State *&inout_state_ptr) const;

  [[nodiscard]] RQ_ALWAYS_INLINE State &
  value(State *const &inout_state_ptr) const;

  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getIsDone(State *const &inout_state_ptr) const;
};

struct ConstContainingTableIteratorPolicy final {
  using State = rq::SymbolTable;

  RQ_ALWAYS_INLINE void next(const State *&inout_state_ptr) const;

  [[nodiscard]] RQ_ALWAYS_INLINE const State &
  value(const State *const &inout_state_ptr) const;

  [[nodiscard]] RQ_ALWAYS_INLINE bool
  getIsDone(const State *const &inout_state_ptr) const;
};

using ContainingTableIterator =
    rq::Iterator<rq::SymbolTable *, rq::ContainingTableIteratorPolicy,
                 rq::SymbolTable>;

using ConstContainingTableIterator =
    rq::Iterator<const rq::SymbolTable *,
                 rq::ConstContainingTableIteratorPolicy, const rq::SymbolTable>;

struct SymbolTable : public rq::TableMember {
  using Self = rq::SymbolTable;
  using InclusiveAscendingIterator = rq::ContainingTableIterator;
  using ConstInclusiveAscendingIterator = rq::ConstContainingTableIterator;
  using MemberMap = llvm::DenseMap<rq::Name, rq::NodeList<rq::TableMember>>;

  MemberMap _member_map{};

  explicit RQ_ALWAYS_INLINE SymbolTable(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setContainer(rq::SymbolTable &container);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *getContainerPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *getContainerPtr() const;
  inline void addMember(rq::BumpPtrAllocator &allocator, rq::Name name,
                        rq::TableMember &member);
  [[nodiscard]] RQ_ALWAYS_INLINE MemberMap &getMemberMap();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListRef<rq::TableMember>
  lookupList(rq::Name name);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstNodeListRef<rq::TableMember>
  lookupList(rq::Name name) const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Subrange<InclusiveAscendingIterator>
  getInclusiveAscendingSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Subrange<ConstInclusiveAscendingIterator>
  getInclusiveAscendingSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Subrange<ConstInclusiveAscendingIterator>
  getConstInclusiveAscendingSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct SymbolicPath final : public llvm::FoldingSetNode {
  using Self = rq::SymbolicPath;

  rq::SymbolicPath *_next_ptr;
  rq::Expression *_expression_ptr;
  rq::Name _name;

  explicit RQ_ALWAYS_INLINE SymbolicPath(rq::SymbolicPath *next_ptr,
                                         rq::Expression &expression,
                                         rq::Name name);

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getExpression() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getExpression();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolicPath *getNextPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolicPath *getNextPtr();
};

enum class ModuleKind : std::uint_fast8_t { NONE, SOURCE, IMPORT };

enum class RequiteFileKind : std::uint_fast8_t {
  NORMATIVE,
  DESCRIPTIVE,
  GENERATED
};

[[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getName(rq::ModuleKind kind);

constexpr llvm::StringRef REQUITE_EXTENSION = ".rq";
constexpr llvm::StringRef DESCRIPTIVE_REQUITE_EXTENSION = ".drq";
constexpr llvm::StringRef GENERATED_REQUITE_EXTENSION = ".grq";

struct ModuleDetail final {
  using Self = rq::ModuleDetail;

  rq::ModuleKind _module_kind;
  rq::RequiteFileKind _file_kind;
  rq::Expression *_expression_ptr{nullptr};
  llvm::StringRef _extensionless_path;
  llvm::StringRef _buffer;
  llvm::StringRef _original_path;
  llvm::StringRef _original_buffer;
  std::vector<rq::Token> _tokens{};

  explicit RQ_ALWAYS_INLINE ModuleDetail(rq::ModuleKind kind,
                                         rq::RequiteFileKind file_kind,
                                         llvm::StringRef extensionless_path,
                                         llvm::StringRef buffer);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModuleKind getModuleKind() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::RequiteFileKind getFileKind() const;
  RQ_ALWAYS_INLINE void setOrChangeExpression(rq::Expression *expression_ptr);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getExpressionPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getExpressionPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getExtensionlessPath() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getBuffer() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getOriginalPath() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getOriginalBuffer() const;
  RQ_ALWAYS_INLINE void setOriginalSource(llvm::StringRef path,
                                          llvm::StringRef buffer);
  [[nodiscard]] RQ_ALWAYS_INLINE std::vector<rq::Token> &getTokens();
  [[nodiscard]] RQ_ALWAYS_INLINE const std::vector<rq::Token> &
  getTokens() const;
};

struct Module final : public rq::SymbolTable {
  using Self = rq::Module;

  rq::ModuleKind _module_kind;
  rq::RequiteFileKind _file_kind;
  rq::Expression *_expression_ptr;
  rq::Expression *_generated_expression_ptr{nullptr};
  llvm::StringRef _extensionless_path;
  llvm::StringRef _buffer;
  llvm::StringRef _original_path;
  llvm::StringRef _original_buffer;
  rq::Import *_first_import_ptr{nullptr};
  std::uint64_t _synonym_uid_generation{1};

  explicit RQ_ALWAYS_INLINE Module(rq::ModuleDetail &&detail);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ModuleKind getModuleKind() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::RequiteFileKind getFileKind() const;
  [[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t acquireSynonymUid();
  RQ_ALWAYS_INLINE void observeSynonymUid(std::uint64_t uid);
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getExtensionlessPath() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getBuffer() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getOriginalPath() const;
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getOriginalBuffer() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getUsesOriginalSource() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getExpressionPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getExpressionPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getExpression() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getExpression();
  RQ_ALWAYS_INLINE void setGeneratedExpression(rq::Expression *expression_ptr) {
    this->_generated_expression_ptr = expression_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
  getGeneratedExpressionPtr() const {
    return this->_generated_expression_ptr;
  }
  RQ_ALWAYS_INLINE void addImport(rq::Import &import);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Import>
  getImportSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Import>
  getImportSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Import>
  getConstImportSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct CTable final : public rq::SymbolTable {
  using Self = rq::CTable;

  explicit RQ_ALWAYS_INLINE CTable();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EagerScope : public rq::SymbolTable {
  using Self = rq::EagerScope;

  rq::Expression *_expression_ptr{nullptr};
  rq::PreReflectionValue *_first_reflection_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EagerScope(rq::SymbolKind kind, rq::Module &module);

  RQ_ALWAYS_INLINE void setExpression(rq::Expression &expression);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getExpressionPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getExpressionPtr() const;
  RQ_ALWAYS_INLINE void addReflection(rq::PreReflectionValue &reflection);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::PreReflectionValue>
  getReflectionSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::PreReflectionValue>
  getReflectionSubrangeConst() const;
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ScopeStatement final : public rq::EagerScope {
  using Self = rq::ScopeStatement;

  explicit RQ_ALWAYS_INLINE ScopeStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct FoldStatement final : public rq::EagerScope {
  using Self = rq::FoldStatement;
  explicit RQ_ALWAYS_INLINE FoldStatement(rq::Module &module);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct WhileStatement final : public rq::EagerScope {
  using Self = rq::WhileStatement;

  explicit RQ_ALWAYS_INLINE WhileStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ForStatement final : public rq::EagerScope {
  using Self = rq::ForStatement;

  explicit RQ_ALWAYS_INLINE ForStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct CaseStatement final : public rq::EagerScope {
  using Self = rq::CaseStatement;

  explicit RQ_ALWAYS_INLINE CaseStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct SwitchStatement final : public rq::EagerScope {
  using Self = rq::SwitchStatement;

  explicit RQ_ALWAYS_INLINE SwitchStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct IfStatement final : public rq::EagerScope {
  using Self = rq::IfStatement;

  explicit RQ_ALWAYS_INLINE IfStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ElseIfStatement final : public rq::EagerScope {
  using Self = rq::ElseIfStatement;

  explicit RQ_ALWAYS_INLINE ElseIfStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ElseStatement final : public rq::EagerScope {
  using Self = rq::ElseStatement;

  explicit RQ_ALWAYS_INLINE ElseStatement(rq::Module &module);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct NamedTable : public rq::SymbolTable {
  using Self = rq::NamedTable;

  rq::Name _name;

  explicit RQ_ALWAYS_INLINE NamedTable(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setName(rq::Name name);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Namespace final : public rq::NamedTable {
  using Self = rq::Namespace;

  explicit RQ_ALWAYS_INLINE Namespace();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyDeclaration : public rq::NamedTable {
  using Self = rq::LazyDeclaration;

  rq::Expression *_expression_ptr{nullptr};
  rq::SymbolTable *_host_ptr{nullptr};
  llvm::StringRef _mangled_name{};
  rq::LazyState _state{rq::LazyState::NONE};

  explicit RQ_ALWAYS_INLINE LazyDeclaration(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setState(rq::LazyState state);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::LazyState getState() const;
  RQ_ALWAYS_INLINE void setExpression(rq::Expression &expression);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getExpressionPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getExpressionPtr() const;
  RQ_ALWAYS_INLINE void setHostTable(rq::SymbolTable &host);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolTable *getHostTablePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolTable *getHostTablePtr() const;
  void setMangledName(llvm::StringRef mangled_name);
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::StringRef getMangledName() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Implementation : public rq::LazyDeclaration {
  using Self = rq::Implementation;

  rq::Symbol *_parent_ptr{nullptr};
  rq::Implementation *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Implementation(rq::SymbolKind kind);

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Symbol *getParentPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Symbol *getParentPtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Enum : public rq::Implementation {
  using Self = rq::Enum;

  rq::QualifiedType *_underlying_type_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Enum(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setUnderlyingType(rq::QualifiedType &underlying_type);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *getUnderlyingTypePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
  getUnderlyingTypePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EnumOverload final : public rq::Enum {
  using Self = rq::EnumOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE EnumOverload();

  RQ_ALWAYS_INLINE void setParentEnumPolymorph(rq::EnumPolymorph &parent);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::EnumPolymorph *getParentEnumPolymorphPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::EnumPolymorph *
  getParentEnumPolymorphPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EnumSpecialization final : public rq::Enum {
  using Self = rq::EnumSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EnumSpecialization();

  RQ_ALWAYS_INLINE void setParentEnumTemplate(rq::EnumTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::EnumTemplate *getParentEnumTemplatePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::EnumTemplate *
  getParentEnumTemplatePtr() const;
  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyVariable : public rq::Implementation {
  using Self = rq::LazyVariable;

  rq::QualifiedType *_type_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE LazyVariable(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setQualifiedType(rq::QualifiedType &type);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *getQualifiedTypePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
  getQualifiedTypePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyVariableOverload : public rq::LazyVariable {
  using Self = rq::LazyVariableOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE LazyVariableOverload();

  RQ_ALWAYS_INLINE void
  setParentLazyVariablePolymorph(rq::LazyVariablePolymorph &parent);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariablePolymorph *getParentPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::LazyVariablePolymorph *
  getParentPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyVariableSpecialization : public rq::LazyVariable {
  using Self = rq::LazyVariableSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE LazyVariableSpecialization();

  RQ_ALWAYS_INLINE void
  setParentLazyVariableTemplate(rq::LazyVariableTemplate &parent);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::LazyVariableTemplate *
  getParentLazyVariableTemplatePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::LazyVariableTemplate *
  getParentLazyVariableTemplatePtr() const;
  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Adapter : public rq::Implementation {
  using Self = rq::Adapter;

  rq::Realization *_realization_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Adapter(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setRealization(rq::Realization &realization);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Realization *getRealizationPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Realization *
  getRealizationPtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AdapterOverload final : public rq::Adapter {
  using Self = rq::AdapterOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE AdapterOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AdapterSpecialization final : public rq::Adapter {
  using Self = rq::AdapterSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE AdapterSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Interface : public rq::Implementation {
  using Self = rq::Interface;

  explicit RQ_ALWAYS_INLINE Interface(rq::SymbolKind kind);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct InterfaceOverload final : public rq::Interface {
  using Self = rq::InterfaceOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE InterfaceOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct InterfaceSpecialization final : public rq::Interface {
  using Self = rq::InterfaceSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE InterfaceSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Class : public rq::Implementation {
  using Self = rq::Class;

  rq::QualifiedType *_best_layout_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Class(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setBestLayout(rq::QualifiedType &best);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType *getBestLayoutPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType *
  getBestLayoutPtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ClassOverload final : public rq::Class {
  using Self = rq::ClassOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE ClassOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;
  RQ_ALWAYS_INLINE void changeBestLayout(rq::QualifiedType &best);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ClassSpecialization final : public rq::Class {
  using Self = rq::ClassSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE ClassSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Proc : public rq::Implementation {
  using Self = rq::Proc;

  rq::SignatureType *_signature_type_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Proc(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setSignatureType(rq::SignatureType &signature);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SignatureType *getSignatureTypePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SignatureType *
  getSignatureTypePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ProcOverload final : public rq::Proc {
  using Self = rq::ProcOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE ProcOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ProcSpecialization final : public rq::Proc {
  using Self = rq::ProcSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE ProcSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Route : public rq::Implementation {
  using Self = rq::Route;

  rq::SymbolicPath *_path_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Route(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setSymbolicPath(rq::SymbolicPath &symbolic_path);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::SymbolicPath *getSymbolicPathPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::SymbolicPath *
  getSymbolicPathPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::SymbolicPath>
  getSymbolicPathSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::SymbolicPath>
  getSymbolicPathSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::SymbolicPath>
  getConstSymbolicPathSubrange() const;
  [[nodiscard]] inline rq::SymbolTable *getDerivedRouteStartPtr();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Alias : public rq::Route {
  using Self = rq::Alias;

  explicit RQ_ALWAYS_INLINE Alias(rq::SymbolKind kind);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AliasOverload final : public rq::Alias {
  using Self = rq::AliasOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE AliasOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AliasSpecialization final : public rq::Alias {
  using Self = rq::AliasSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE AliasSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Portal final : public rq::Route {
  using Self = rq::Portal;

  rq::Import *_import_ptr{nullptr};
  rq::Portal *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Portal();

  RQ_ALWAYS_INLINE void setImport(rq::Import &import);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Import *getImportPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Import *getImportPtr();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Concept : public rq::Implementation {
  using Self = rq::Concept;

  explicit RQ_ALWAYS_INLINE Concept(rq::SymbolKind kind);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ConceptOverload final : public rq::Concept {
  using Self = rq::ConceptOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE ConceptOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ConceptSpecialization final : public rq::Concept {
  using Self = rq::ConceptSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE ConceptSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Variant : public rq::Implementation {
  using Self = rq::Variant;

  explicit RQ_ALWAYS_INLINE Variant(rq::SymbolKind kind);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct VariantOverload final : public rq::Variant {
  using Self = rq::VariantOverload;

  rq::NodeList<rq::Expression *> _prototype_expression_ptr_list{};

  explicit RQ_ALWAYS_INLINE VariantOverload();

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NodeList<rq::Expression *> &
  getPrototypeExpressionPtrList();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNodeListRef<rq::Expression *>
  getPrototypeExpressionPtrList() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct VariantSpecialization final : public rq::Variant {
  using Self = rq::VariantSpecialization;

  rq::ConstantArrayValue *_template_tuple_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE VariantSpecialization();

  RQ_ALWAYS_INLINE void
  setTemplateTuple(rq::ConstantArrayValue &template_tuple);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayValue *getTemplateTuplePtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayValue *
  getTemplateTuplePtr() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Template : public rq::LazyDeclaration {
  using Self = rq::Template;

  rq::Template *_next_ptr{nullptr};
  rq::Implementation *_first_specialization_ptr{nullptr};
  rq::LayoutType *_layout_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Template(rq::SymbolKind kind);

  RQ_ALWAYS_INLINE void setLayout(rq::LayoutType &layout);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::LayoutType *getLayoutPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::LayoutType *getLayoutPtr() const;
  [[nodiscard]] rq::NextSubrange<rq::Implementation>
  getSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation>
  getSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation>
  getConstSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EnumTemplate final : public rq::Template {
  using Self = rq::EnumTemplate;

  explicit RQ_ALWAYS_INLINE EnumTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation, rq::EnumSpecialization>
  getEnumSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::EnumSpecialization>
  getEnumSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::EnumSpecialization>
  getConstEnumSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ClassTemplate final : public rq::Template {
  using Self = rq::ClassTemplate;

  explicit RQ_ALWAYS_INLINE ClassTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation, rq::ClassSpecialization>
  getClassSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::ClassSpecialization>
  getClassSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::ClassSpecialization>
  getConstClassSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct InterfaceTemplate final : public rq::Template {
  using Self = rq::InterfaceTemplate;

  explicit RQ_ALWAYS_INLINE InterfaceTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation,
                                 rq::InterfaceSpecialization>
  getInterfaceSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::InterfaceSpecialization>
  getInterfaceSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::InterfaceSpecialization>
  getConstInterfaceSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyVariableTemplate final : public rq::Template {
  using Self = rq::LazyVariableTemplate;

  explicit RQ_ALWAYS_INLINE LazyVariableTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation,
                                 rq::LazyVariableSpecialization>
  getLazyVariableTemplateSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::LazyVariableSpecialization>
  getLazyVariableTemplateSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::LazyVariableSpecialization>
  getConstLazyVariableTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AdapterTemplate final : public rq::Template {
  using Self = rq::AdapterTemplate;

  explicit RQ_ALWAYS_INLINE AdapterTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation, rq::AdapterSpecialization>
  getAdapterSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::AdapterSpecialization>
  getAdapterSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::AdapterSpecialization>
  getConstAdapterSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ProcTemplate final : public rq::Template {
  using Self = rq::ProcTemplate;

  explicit RQ_ALWAYS_INLINE ProcTemplate();

  [[nodiscard]] rq::NextSubrange<rq::Implementation, rq::ProcSpecialization>
  getProcSpecializationSubrange();
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::ProcSpecialization>
  getProcSpecializationSubrange() const;
  [[nodiscard]] rq::ConstNextSubrange<rq::Implementation,
                                      rq::ProcSpecialization>
  getConstProcSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AliasTemplate final : public rq::Template {
  using Self = rq::AliasTemplate;

  explicit RQ_ALWAYS_INLINE AliasTemplate();

  [[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                        rq::AliasSpecialization>
  getAliasSpecializationSubrange();
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::AliasSpecialization>
  getAliasSpecializationSubrange() const;
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::AliasSpecialization>
  getConstAliasSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ConceptTemplate final : public rq::Template {
  using Self = rq::ConceptTemplate;

  explicit RQ_ALWAYS_INLINE ConceptTemplate();

  [[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                        rq::ConceptSpecialization>
  getConceptSpecializationSubrange();
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::ConceptSpecialization>
  getConceptSpecializationSubrange() const;
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::ConceptSpecialization>
  getConstConceptSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct VariantTemplate final : public rq::Template {
  using Self = rq::VariantTemplate;

  explicit RQ_ALWAYS_INLINE VariantTemplate();

  [[nodiscard]] inline rq::NextSubrange<rq::Implementation,
                                        rq::VariantSpecialization>
  getVariantSpecializationSubrange();
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::VariantSpecialization>
  getVariantSpecializationSubrange() const;
  [[nodiscard]] inline rq::ConstNextSubrange<rq::Implementation,
                                             rq::VariantSpecialization>
  getConstVariantSpecializationSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Polymorph : public rq::TableMember {
  using Self = rq::Polymorph;

  rq::Implementation *_first_overload_ptr{nullptr};
  rq::Template *_first_template_ptr{nullptr};
  rq::Name _name{};

  explicit RQ_ALWAYS_INLINE Polymorph(rq::SymbolKind kind);
  RQ_ALWAYS_INLINE void setName(rq::Name name);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Implementation>
  getOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Implementation>
  getOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Implementation>
  getConstOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Template>
  getTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Template>
  getTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Template>
  getConstTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ClassPolymorph final : public rq::Polymorph {
  using Self = rq::ClassPolymorph;

  explicit RQ_ALWAYS_INLINE ClassPolymorph();

  RQ_ALWAYS_INLINE void addClassOverload(rq::ClassOverload &class_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::ClassOverload>
      getClassOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>
      getClassOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ClassOverload>
      getConstClassOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addClassTemplate(rq::ClassTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::ClassTemplate>
      getClassTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>
      getClassTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ClassTemplate>
      getConstClassTemplateSubrang() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct EnumPolymorph final : public rq::Polymorph {
  using Self = rq::EnumPolymorph;

  explicit RQ_ALWAYS_INLINE EnumPolymorph();

  RQ_ALWAYS_INLINE void addEnumOverload(rq::EnumOverload &enum_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::EnumOverload>
      getEnumOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>
      getEnumOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::EnumOverload>
      getConstEnumOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addEnumTemplate(rq::EnumTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::EnumTemplate>
      getEnumTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>
      getEnumTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::EnumTemplate>
      getConstEnumTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct InterfacePolymorph final : public rq::Polymorph {
  using Self = rq::InterfacePolymorph;

  explicit RQ_ALWAYS_INLINE InterfacePolymorph();

  RQ_ALWAYS_INLINE void addInterfaceOverload(rq::InterfaceOverload &interface);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::InterfaceOverload>
      getInterfaceOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>
      getInterfaceOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::InterfaceOverload>
      getConstInterfaceOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addInterfaceTemplate(rq::InterfaceTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::InterfaceTemplate>
      getInterfaceTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>
      getInterfaceTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::InterfaceTemplate>
      getConstInterfaceTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AdapterPolymorph final : public rq::Polymorph {
  using Self = rq::AdapterPolymorph;

  explicit RQ_ALWAYS_INLINE AdapterPolymorph();

  RQ_ALWAYS_INLINE void addAdapterOverload(rq::AdapterOverload &adapter);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::AdapterOverload>
      getAdapterOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>
      getAdapterOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::AdapterOverload>
      getConstAdapterOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addAdapterTemplate(rq::AdapterTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::AdapterTemplate>
      getAdapterTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>
      getAdapterTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::AdapterTemplate>
      getConstAdapterTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ProcPolymorph final : public rq::Polymorph {
  using Self = rq::ProcPolymorph;

  explicit RQ_ALWAYS_INLINE ProcPolymorph();

  RQ_ALWAYS_INLINE void addProcOverload(rq::ProcOverload &function);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::ProcOverload>
      getProcOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>
      getProcOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ProcOverload>
      getConstProcOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addProcTemplate(rq::ProcTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::ProcTemplate>
      getProcTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>
      getProcTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ProcTemplate>
      getConstProcTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct LazyVariablePolymorph final : public rq::Polymorph {
  using Self = rq::LazyVariablePolymorph;

  explicit RQ_ALWAYS_INLINE LazyVariablePolymorph();

  RQ_ALWAYS_INLINE void
  addLazyVariableOverload(rq::LazyVariableOverload &variable);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::LazyVariableOverload>
      getLazyVariableOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>
      getLazyVariableOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::LazyVariableOverload>
      getConstLazyVariableOverloadSubrange() const;
  RQ_ALWAYS_INLINE void
  addLazyVariableTemplate(rq::LazyVariableTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::LazyVariableTemplate>
      getLazyVariableTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>
      getLazyVariableTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::LazyVariableTemplate>
      getConstLazyVariableTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct AliasPolymorph final : public rq::Polymorph {
  using Self = rq::AliasPolymorph;

  explicit RQ_ALWAYS_INLINE AliasPolymorph();

  RQ_ALWAYS_INLINE void addAliasOverload(rq::AliasOverload &alias);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::AliasOverload>
      getAliasOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::AliasOverload>
      getAliasOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::AliasOverload>
      getConstAliasOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addAliasTemplate(rq::AliasTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::AliasTemplate>
      getAliasTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::AliasTemplate>
      getAliasTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::AliasTemplate>
      getConstAliasTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct VariantPolymorph final : public rq::Polymorph {
  using Self = rq::VariantPolymorph;

  explicit RQ_ALWAYS_INLINE VariantPolymorph();

  RQ_ALWAYS_INLINE void addConceptOverload(rq::VariantOverload &concept_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::VariantOverload>
      getVariantOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::VariantOverload>
      getVariantOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::VariantOverload>
      getConstVariantOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addVariantTemplate(rq::VariantTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::VariantTemplate>
      getVariantTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::VariantTemplate>
      getVariantTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::VariantTemplate>
      getConstVariantTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct ConceptPolymorph final : public rq::Polymorph {
  using Self = rq::ConceptPolymorph;

  explicit RQ_ALWAYS_INLINE ConceptPolymorph();

  RQ_ALWAYS_INLINE void addConceptOverload(rq::ConceptOverload &concept_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Implementation, rq::ConceptOverload>
      getConceptOverloadSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ConceptOverload>
      getConceptOverloadSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Implementation, rq::ConceptOverload>
      getConstConceptOverloadSubrange() const;
  RQ_ALWAYS_INLINE void addConceptTemplate(rq::ConceptTemplate &template_);
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::NextSubrange<rq::Template, rq::ConceptTemplate>
      getConceptTemplateSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ConceptTemplate>
      getConceptTemplateSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE
      rq::ConstNextSubrange<rq::Template, rq::ConceptTemplate>
      getConceptConceptTemplateSubrange() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

struct Local final : public rq::Symbol {
  using Self = rq::Local;

  Local() = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Entity *entity_ptr);
};

} // namespace rq

#include <rq/detail/symbols.hpp>
