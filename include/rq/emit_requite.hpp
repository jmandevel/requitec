#pragma once

#include <rq/entity.hpp>

namespace llvm {
class raw_ostream;
}

namespace rq {

struct Context;
struct ClassOverload;
struct EnumOverload;
struct InterfaceOverload;
struct AdapterOverload;
struct ProcOverload;
struct LazyVariableOverload;
struct ConceptOverload;
struct VariantOverload;
struct CompositionType;
struct ArithmeticSequenceSubsymbol;
enum class ArithmeticConditionKind : std::uint_fast8_t;
enum class ArithmeticStepKind : std::uint_fast8_t;
enum class ModifierFuseFlags : std::uint_fast64_t;
struct Entity;
struct Enumerator;
struct Expression;
struct Import;
struct Interface;
struct JuxtType;
struct LazyDeclaration;
struct Module;
struct Namespace;
struct Name;
struct Parameter;
struct ParameterList;
struct PlacementType;
struct Proc;
struct QualifiedType;
struct SignatureType;
struct LayoutType;
struct SpecializedArraySubsymbol;
struct SymbolTable;
struct SynonymType;
struct UnidentifiedSynonymType;
struct IdentifiedSynonymType;
struct Trip;
struct UniqueEager;
struct Wrap;

struct RequiteEmitter final {
  rq::Context &_context;
  llvm::raw_ostream &_output;

  explicit RequiteEmitter(rq::Context &context, llvm::raw_ostream &output)
      : _context(context), _output(output) {}

  [[nodiscard]] rq::Context &getContext() { return this->_context; }
  [[nodiscard]] const rq::Context &getContext() const { return this->_context; }
  [[nodiscard]] llvm::raw_ostream &getOutput() { return this->_output; }
  [[nodiscard]] const llvm::raw_ostream &getOutput() const {
    return this->_output;
  }

  void emitIndent(unsigned indent);
  void emitEntity(const rq::Entity &entity);
  void emitImport(const rq::Import &import);
  void emitModule(const rq::Module &module);
  void emitNamespace(const rq::Namespace &namespace_);
  void emitRealization(const rq::Realization &realization);
  void emitConformity(const rq::Conformity &conformity);
  void emitAdaption(const rq::Adaption &adaption);
  void
  emitSpecializedArraySubsymbol(const rq::SpecializedArraySubsymbol &array);
  void emitName(rq::Name name);
  void emitFullPath(const rq::SymbolTable &table);
  void emitLazyOverload(const rq::LazyDeclaration &declaration);
  void emitClassOverload(const rq::ClassOverload &overload);
  void emitEnumOverload(const rq::EnumOverload &overload);
  void emitInterfaceOverload(const rq::InterfaceOverload &overload);
  void emitAdapterOverload(const rq::AdapterOverload &overload);
  void emitProcOverload(const rq::ProcOverload &overload);
  void emitLazyVariableOverload(const rq::LazyVariableOverload &overload);
  void emitConceptOverload(const rq::ConceptOverload &overload);
  void emitVariantOverload(const rq::VariantOverload &overload);
  void emitLazyTemplate(const rq::LazyDeclaration &declaration);
  void emitWrap(const rq::Wrap &wrap);
  void emitQualifiedType(const rq::QualifiedType &type);
  void emitJuxtType(const rq::JuxtType &type);
  void emitModifiers(rq::ModifierFuseFlags flags);
  void emitModifierTrip(rq::ModifierFuseFlags flags);
  void emitParameter(const rq::Parameter &parameter);
  void emitParameterChain(const rq::Parameter &parameter);
  void emitParameterArguments(const rq::Parameter &parameter);
  void emitParameters(const rq::ParameterList &parameters);
  void emitSignatureType(const rq::SignatureType &type);
  void emitLayoutType(const rq::LayoutType &type);
  void emitPlacementType(const rq::PlacementType &type);
  void emitSynonymType(const rq::SynonymType &type, std::uint64_t uid);
  void emitUnidentifiedSynonymType(const rq::UnidentifiedSynonymType &type);
  void emitIdentifiedSynonymType(const rq::IdentifiedSynonymType &type);
  void emitCompositionType(const rq::CompositionType &type);
  void emitInterface(const rq::Interface &interface);
  void emitProc(const rq::Proc &proc);
  void emitTrip(const rq::Trip &trip);
  void emitUniqueEager(const rq::UniqueEager &declaration);
  void emitEnumerator(const rq::Enumerator &enumerator);
  void emitArithmeticSequenceSubsymbol(
      const rq::ArithmeticSequenceSubsymbol &sequence);
  void emitArithmeticCondition(rq::ArithmeticConditionKind condition);
  void emitArithmeticStep(rq::ArithmeticStepKind step);
  void emitModuleAst(const rq::Module &module);
  void emitNullaryExpression(rq::Keyword keyword);
  void emitExpression(const rq::Expression &top, unsigned indent);
};

} // namespace rq
