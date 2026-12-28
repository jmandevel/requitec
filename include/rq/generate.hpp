#pragma once

#include <rq/any-stack.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/name.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APInt.h>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/ADT/SmallVector.h>

#include <vector>

namespace rq {

struct Context;
struct SymbolTable;
struct Route;
struct SymbolicPath;
struct QualifiedType;

struct PathComponent final {
  using Self = rq::PathComponent;

  rq::Keyword _keyword;
  std::string _name;
  const rq::Expression *_expression_ptr;

  explicit RQ_ALWAYS_INLINE PathComponent(llvm::StringRef name,
                                          rq::Keyword keyword,
                                          const rq::Expression &expression)
      : _keyword(keyword), _name(name), _expression_ptr(&expression) {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Name getName() const {
    if (this->_keyword == rq::Keyword::NONE) {
      return rq::Name{this->_name};
    }
    return rq::Name{this->_keyword};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getExpression() const {
    return rq::dereferencePtr(this->_expression_ptr);
  }
};

struct SymbolicPathSnapshot final {
  using Self = rq::SymbolicPathSnapshot;

  rq::Route &route;
  rq::SymbolicPath &symbolic_path;
  rq::SymbolTable &host;
};

struct StatementInfo final {
  using Self = rq::StatementInfo;

  bool _is_ok : 1;
  rq::Forest _postquite_forest;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::StatementInfo makeError() {
    return rq::StatementInfo{false, rq::Forest{}};
  }

  [[nodiscard]] static rq::StatementInfo makeOk(rq::Forest postquite_forest) {
    return rq::StatementInfo{true, postquite_forest};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Forest getForest() const {
    return this->_postquite_forest;
  }
};

struct ModifierInfo final {
  using Self = rq::ModifierInfo;

  bool _is_ok : 1;
  const rq::Expression *_unascribed_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::ModifierInfo makeError() {
    return rq::ModifierInfo{false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::ModifierInfo
  makeOk(const rq::Expression &unascribed) {
    return rq::ModifierInfo{true, &unascribed};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getUnascribed() const {
    return rq::dereferencePtr(this->_unascribed_ptr);
  }
};

struct PreScope final {
  using Self = rq::PreScope;

  rq::SymbolTable &scope;
  rq::Checkpoint checkpoint;
};

struct Temporary final {
  rq::PreMultiHandle handle;
  rq::QualifiedType &type;
};

enum class EvaluationResult { ERROR, INDETERMINATE, DETERMINATE };

struct Generator final {
  using Self = rq::Generator;

  bool _is_ok : 1 {true};
  rq::Context *_context_ptr;
  rq::MultiGenArena<rq::ManualPreValue> _pre_value_arena{};
  std::vector<rq::Temporary> _temporaries;
  rq::AnyStack _pre_local_stack{};
  llvm::SmallVector<PreScope, 4> _pre_scopes;

  explicit RQ_ALWAYS_INLINE Generator(rq::Context &context)
      : _context_ptr(&context) {}

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  RQ_ALWAYS_INLINE void setNotOk() { this->_is_ok = false; }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Context &getContext() const {
    return rq::dereferencePtr(this->_context_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Context &getContext() {
    return rq::dereferencePtr(this->_context_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE std::size_t getTemporaryCount() const {
    return this->_temporaries.size();
  }

  [[nodiscard]] inline std::size_t createTemporary(std::size_t slot_count,
                                                   rq::QualifiedType &qtype) {
    rq::PreMultiHandle handle = this->_pre_value_arena.acquireSlots(slot_count);
    std::ignore = this->_temporaries.emplace_back(rq::Temporary{handle, qtype});
    return this->_temporaries.size() - 1;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Temporary &
  getTemporary(std::size_t temporary_i) const {
    RQ_ASSERT(temporary_i < this->_temporaries.size(),
              "temporary index out of range");
    return this->_temporaries[temporary_i];
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Temporary &
  getTemporary(std::size_t temporary_i) {
    RQ_ASSERT(temporary_i < this->_temporaries.size(),
              "temporary index out of range");
    return this->_temporaries[temporary_i];
  }

  [[nodiscard]] bool generateSourceModule();

  ////////////////
  // survey.cpp //
  ////////////////
  [[nodiscard]] bool surveyModule(rq::Module &module);

  [[nodiscard]] bool surveyModifiers(rq::SymbolTable &host,
                                     rq::Expression &expression,
                                     rq::ModifierFactory &mods);

  [[nodiscard]] rq::StatementInfo
  surveyGlobalStatement(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::StatementInfo surveyAssign(rq::SymbolTable &host,
                                               rq::Expression &expression,
                                               rq::ModifierFactory &mods);

  ////////////////
  // naming.cpp //
  ////////////////
  [[nodiscard]] rq::Name nameSymbol(rq::Expression &identifier);

  ///////////////
  // types.cpp //
  ///////////////
  [[nodiscard]] rq::QualifiedType *deduceType(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceArithmeticBranches(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  getCommonArithmeticType(rq::QualifiedType *original_ptr,
                          rq::QualifiedType *narrowed_ptr);

  [[nodiscard]] rq::QualifiedType *deduceStorage(rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceTemporary(rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceConcatenateBranches(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  getCommonConcatenateType(rq::QualifiedType *original_ptr,
                           rq::QualifiedType *narrowed_ptr);

  [[nodiscard]] rq::QualifiedType *deduceJuxt(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceCastOf(rq::SymbolTable &host,
                                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceBitwiseBranches(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  getCommonBitwiseType(rq::QualifiedType *original_ptr,
                       rq::QualifiedType *narrowed_ptr);

  [[nodiscard]] rq::QualifiedType *deduceOfOf(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceContentOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deducePtrOf(rq::SymbolTable &host,
                                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceSliceOf(rq::SymbolTable &host,
                                                 rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceProcPtrOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceRefOf(rq::SymbolTable &host,
                                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceDataPtrOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceMoveOf(rq::SymbolTable &host,
                                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceTakeOf(rq::SymbolTable &host,
                                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceCall(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceEmplaceOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceInvokeOf(rq::SymbolTable &host,
                                                  rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceComposeOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceDecomposeOf(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceAdaptOf(rq::SymbolTable &host,
                                                 rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceInitOf(rq::SymbolTable &host,
                                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceTuple(rq::SymbolTable &host,
                                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceSpecialize(rq::SymbolTable &host,
                                                    rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceArray(rq::SymbolTable &host,
                                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  getCommonElementType(rq::QualifiedType &first, rq::QualifiedType &second);

  [[nodiscard]] rq::QualifiedType *deduceStackArray(rq::SymbolTable &host,
                                                    rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceNextVariadicArgumentOf(rq::SymbolTable &host,
                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceSequence(rq::SymbolTable &host,
                                                  rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceMemberOf(rq::SymbolTable &host,
                                                  rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceGetOf(rq::SymbolTable &host,
                                               rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceAtOf(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deducePeekOf(rq::SymbolTable &host,
                                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceIterateOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceUnderlyingValueOf(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *deduceStorageOf(rq::SymbolTable &host,
                                                   rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  completeQualifiedType(rq::QualifiedType &qtype);

  [[nodiscard]] rq::QualifiedType *completeWrap(rq::QualifiedType &qtype);

  [[nodiscard]] rq::Symbol *completeSubsymbol(rq::Symbol &subsymbol);

  [[nodiscard]] rq::QualifiedType *completeJuxtType(rq::QualifiedType &qtype);

  [[nodiscard]] rq::QualifiedType *completeLayoutType(rq::QualifiedType &qtype);

  [[nodiscard]] rq::QualifiedType *
  matchQualifiedType(rq::QualifiedType &partial_dest_qtype,
                     rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::QualifiedType *
  matchInferenceType(rq::QualifiedType &partial_dest_qtype,
                     rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::QualifiedType *
  matchConcreteType(rq::QualifiedType &partial_dest_qtype,
                    rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::QualifiedType *
  matchWrap(rq::QualifiedType &partial_dest_qtype,
            rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::Symbol *matchSubsymbol(rq::Symbol &partial_dest_subsymbol,
                                           rq::Symbol &partial_src_subsymbol);

  [[nodiscard]] rq::QualifiedType *
  matchJuxtType(rq::QualifiedType &partial_dest_qtype,
                rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::QualifiedType *
  matchLayoutType(rq::QualifiedType &partial_dest_qtype,
                  rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] rq::QualifiedType *
  matchGeneric(rq::QualifiedType &partial_dest_qtype,
               rq::QualifiedType &partial_src_qtype);

  [[nodiscard]] bool satisfiesConcept(rq::Symbol &symbol,
                                      rq::Symbol &constraint);

  //////////////////
  // evaluate.cpp //
  //////////////////
  [[nodiscard]] rq::EvaluationResult evaluateValue(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIntegerLiteral(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFloatLiteral(rq::Expression &expression, rq::QualifiedType &qtype,
                       rq::PreMultiHandle dest);

  void storeIntegerValue(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest, llvm::APInt value);

  [[nodiscard]] rq::ManualPreValue &
  createLiteralTemporary(rq::Expression &expression, rq::QualifiedType &qtype);

  [[nodiscard]] rq::QualifiedType *evaluateQtype(rq::SymbolTable &host,
                                                 rq::Expression &expression);

  /////////////////
  // execute.cpp //
  /////////////////
  [[nodiscard]] bool executeTree(rq::SymbolTable &host,
                                 rq::Expression &expression);

  //////////////////
  // prequite.cpp //
  //////////////////
  void enterScope(rq::SymbolTable &scope);

  void leaveScope(rq::SymbolTable &scope);

  void destroyPreValue(rq::PreMultiHandle handle, rq::QualifiedType &type);

  //////////////////
  // resolver.cpp //
  //////////////////
  void resolvePath(rq::SymbolTable &host,
                   llvm::ArrayRef<rq::PathComponent> path,
                   llvm::SmallPtrSetImpl<rq::Entity *> &candidates);

  void dfsPath(rq::Module &module, rq::TableMember &receiver,
               llvm::ArrayRef<rq::PathComponent> path,
               llvm::SmallPtrSetImpl<rq::Entity *> &candidates);

  void dfsSymbolicPath(rq::Module &module, rq::SymbolTable &host,
                       llvm::ArrayRef<rq::PathComponent> path,
                       llvm::SmallPtrSetImpl<rq::Route *> &found_redirects,
                       llvm::ArrayRef<rq::SymbolicPathSnapshot> snapshot_stack,
                       rq::Route &redirect, rq::SymbolicPath &symbolic_path,
                       llvm::SmallPtrSetImpl<rq::Entity *> &candidates);

  [[nodiscard]] bool tryImplement(rq::TableMember &member);

  [[nodiscard]] rq::Entity *tryResolveBuiltin(rq::Name name);

  [[nodiscard]] bool resolveIdentifier(rq::SymbolTable &host,
                                       rq::Expression &expression);

  [[nodiscard]] bool resolveAsIdentifierOf(rq::SymbolTable &host,
                                           rq::Expression &expression);
};

} // namespace rq
