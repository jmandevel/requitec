#pragma once

#include <rq/entity.hpp>
#include <rq/symbols.hpp>

#include <llvm/ADT/DenseMap.h>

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
enum class WhilstKind : std::uint_fast8_t;
enum class DoKind : std::uint_fast8_t;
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
struct Wrap;

struct RequiteEmitter final {
  using Self = rq::RequiteEmitter;

  rq::Context &_context;
  llvm::raw_ostream &_output;
  unsigned _scope_uid_generation = 0;
  llvm::DenseMap<const rq::SymbolTable *, unsigned> _scope_uid_map{};

  explicit RQ_ALWAYS_INLINE RequiteEmitter(rq::Context &context,
                                           llvm::raw_ostream &output)
      : _context(context), _output(output) {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Context &getContext() {
    return this->_context;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Context &getContext() const {
    return this->_context;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE llvm::raw_ostream &getOutput() {
    return this->_output;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const llvm::raw_ostream &getOutput() const {
    return this->_output;
  }
  [[nodiscard]] unsigned getScopeUid(const rq::SymbolTable &table);
  [[nodiscard]] llvm::StringRef getOutName(const rq::PostEagerVariable &var);

  void emitIndent(unsigned indent);
  void emitEntity(const rq::Entity &entity);
  void emitImport(const rq::Import &import);
  void emitModule(const rq::Module &module);
  void emitEagerScope(const rq::EagerScope &scope);
  RQ_ALWAYS_INLINE void emitIfStatement(const rq::IfStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitElseIfStatement(const rq::ElseIfStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitElseStatement(const rq::ElseStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitSwitchStatement(const rq::SwitchStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitCaseStatement(const rq::CaseStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitForStatement(const rq::ForStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitWhileStatement(const rq::WhileStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitScopeStatement(const rq::ScopeStatement &scope) {
    this->emitEagerScope(scope);
  }
  RQ_ALWAYS_INLINE void emitFoldStatement(const rq::FoldStatement &scope) {
    this->emitEagerScope(scope);
  }
  void emitNamespace(const rq::Namespace &namespace_);
  void emitRealization(const rq::Realization &realization);
  void emitConformity(const rq::Conformity &conformity);
  void emitAdaption(const rq::Adaption &adaption);
  void
  emitSpecializedArraySubsymbol(const rq::SpecializedArraySubsymbol &array);
  void emitName(rq::Name name);
  void emitFullPath(const rq::SymbolTable &table);
  void emitLazyOverload(const rq::LazyDeclaration &declaration);
  RQ_ALWAYS_INLINE void emitClassOverload(const rq::ClassOverload &overload) {
    this->emitLazyOverload(overload);
  }
  RQ_ALWAYS_INLINE void emitEnumOverload(const rq::EnumOverload &overload) {
    this->emitLazyOverload(overload);
  }
  RQ_ALWAYS_INLINE void
  emitInterfaceOverload(const rq::InterfaceOverload &overload) {
    this->emitLazyOverload(overload);
  }
  RQ_ALWAYS_INLINE void
  emitAdapterOverload(const rq::AdapterOverload &overload) {
    this->emitLazyOverload(overload);
  }
  RQ_ALWAYS_INLINE void emitProcOverload(const rq::ProcOverload &overload) {
    this->emitLazyOverload(overload);
  }
  void emitLazyVariableOverload(const rq::LazyVariableOverload &overload);
  RQ_ALWAYS_INLINE void
  emitConceptOverload(const rq::ConceptOverload &overload) {
    this->emitLazyOverload(overload);
  }
  RQ_ALWAYS_INLINE void
  emitVariantOverload(const rq::VariantOverload &overload) {
    this->emitLazyOverload(overload);
  }
  void emitLazyTemplate(const rq::LazyDeclaration &declaration);
  void emitPolymorph(const rq::Polymorph &polymorph);
  RQ_ALWAYS_INLINE void emitClassTemplate(const rq::ClassTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void emitEnumTemplate(const rq::EnumTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void
  emitInterfaceTemplate(const rq::InterfaceTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void emitAdapterTemplate(const rq::AdapterTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void emitProcTemplate(const rq::ProcTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void
  emitLazyVariableTemplate(const rq::LazyVariableTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void emitConceptTemplate(const rq::ConceptTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  RQ_ALWAYS_INLINE void emitVariantTemplate(const rq::VariantTemplate &symbol) {
    this->emitLazyTemplate(symbol);
  }
  void emitWrap(const rq::Wrap &wrap);
  void emitQualifiedType(const rq::QualifiedType &type);
  void emitJuxtType(const rq::JuxtType &type);
  void emitModifiers(rq::ModifierFuseFlags flags);
  void emitModifierTrip(rq::ModifierFuseFlags flags, unsigned location);
  void emitParameter(const rq::Parameter &parameter);
  void emitParameterChain(const rq::Parameter &parameter);
  void emitParameterArguments(const rq::Parameter &parameter);
  void emitParameters(const rq::ParameterList &parameters);
  void emitSignatureType(const rq::SignatureType &type);
  void emitLayoutType(const rq::LayoutType &type);
  void emitPlacementType(const rq::PlacementType &type);
  void emitSynonymType(const rq::SynonymType &type);
  void emitUnidentifiedSynonymType(const rq::UnidentifiedSynonymType &type);
  void emitIdentifiedSynonymType(const rq::IdentifiedSynonymType &type);
  void emitCompositionType(const rq::CompositionType &type);
  RQ_ALWAYS_INLINE void emitInterface(const rq::Interface &interface) {
    this->emitFullPath(interface);
  }
  void emitProc(const rq::Proc &proc);
  void emitTrip(const rq::Trip &trip);
  void emitEnumerator(const rq::Enumerator &enumerator);
  void emitArithmeticSequenceSubsymbol(
      const rq::ArithmeticSequenceSubsymbol &sequence);
  void emitWhilst(rq::WhilstKind condition);
  void emitDo(rq::DoKind step);
  void emitModuleAst(const rq::Module &module, const rq::Expression *first_ptr);
  RQ_ALWAYS_INLINE void emitModuleSituatedAst(const rq::Module &module) {
    this->emitModuleAst(module, module.getExpressionPtr());
  }
  RQ_ALWAYS_INLINE void emitModuleGeneratedAst(const rq::Module &module) {
    const rq::Expression *first_ptr = module.getGeneratedExpressionPtr();
    if (first_ptr != nullptr) {
      this->emitModuleAst(module, first_ptr);
    }
  }
  void emitNullaryExpression(rq::Keyword keyword);
  void emitExpression(const rq::Expression &top, unsigned indent);
};

} // namespace rq
