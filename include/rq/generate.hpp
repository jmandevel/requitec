#pragma once

#include "rq/entity.hpp"
#include <rq/any-stack.hpp>
#include <rq/expressions.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/name.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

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

struct LValueInfo final {
  using Self = rq::LValueInfo;

  bool _is_ok : 1;
  bool _is_binding : 1;
  rq::Entity *_dest_ptr;

  [[nodiscard]] static rq::LValueInfo makeError() {
    return rq::LValueInfo{false, false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::LValueInfo
  makeBinding(rq::Entity &dest) {
    return rq::LValueInfo{true, true, &dest};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::LValueInfo
  makeReassignment(rq::Entity &dest) {
    return rq::LValueInfo{true, false, &dest};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsBinding() const {
    return this->_is_binding;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &getDest() const {
    return rq::dereferencePtr(this->_dest_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getDest() {
    return rq::dereferencePtr(this->_dest_ptr);
  }
};

struct DeductionInfo final {
  using Self = rq::DeductionInfo;

  bool _is_ok : 1;
  bool _is_concept : 1;
  rq::QualifiedType *_type_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::DeductionInfo makeError() {
    return rq::DeductionInfo{false, false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::DeductionInfo
  makeType(rq::QualifiedType &type) {
    return rq::DeductionInfo{true, false, &type};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::DeductionInfo makeConcept() {
    return rq::DeductionInfo{true, true, nullptr};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsConcept() const {
    return this->_is_concept;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getType() const {
    return rq::dereferencePtr(this->_type_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getType() {
    return rq::dereferencePtr(this->_type_ptr);
  }
};

struct RValueInfo final {
  using Self = rq::RValueInfo;

  bool _is_ok : 1;
  rq::PreValueVariant _value;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValueInfo makeError() {
    return rq::RValueInfo{false, rq::UnsetValue()};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValueInfo
  makeValue(rq::PreValueVariant &&value) {
    return rq::RValueInfo{true, std::move(value)};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::PreValueVariant &getValue() const {
    return this->_value;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreValueVariant &getValue() {
    return this->_value;
  }
};

struct PreScope final {
  using Self = rq::PreScope;

  rq::SymbolTable &scope;
  rq::Checkpoint &checkpoint;
};

struct Temporary final {
  rq::PreMultiHandle handle;
  rq::QualifiedType &type;
};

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

  void surveyModule(rq::Module &module);

  ///////////////////
  // survey.cpp //
  ///////////////////
  void validateModifiers(rq::ModifierFuseFlags found,
                         rq::ModifierFuseFlags allowed);

  [[nodiscard]] rq::ModifierInfo
  surveyModifiers(rq::SymbolTable &scope, const rq::Expression &expression,
                  rq::ModifierFactory &mods);

  [[nodiscard]] rq::StatementInfo
  surveyStatement(rq::SymbolTable &scope, const rq::Expression &expression);

  /////////////////
  // resolve.cpp //
  /////////////////
  [[nodiscard]] bool resolveTree(rq::SymbolTable &host,
                                 rq::Expression &expression);

  [[nodiscard]] bool resolveBranches(rq::SymbolTable &host,
                                     rq::Expression &expression);

  ///////////////////
  // deduction.cpp //
  ///////////////////
  [[nodiscard]] rq::DeductionInfo deduceType(rq::SymbolTable &host,
                                             rq::Expression &expression);

  [[nodiscard]] rq::DeductionInfo deduceStorageType(rq::Expression &expression);

  [[nodiscard]] rq::DeductionInfo
  deduceTemporaryType(rq::Expression &expression);

  //////////////////
  // evaluate.cpp //
  //////////////////
  [[nodiscard]] bool evaluateTree(rq::SymbolTable &host,
                                  rq::Expression &expression,
                                  const rq::DeductionInfo &deduction);

  /////////////////
  // execute.cpp //
  /////////////////
  [[nodiscard]] bool executeTree(rq::SymbolTable &host,
                                 const rq::Expression &expression);

  //////////////////
  // prequite.cpp //
  //////////////////
  void enterScope(rq::SymbolTable &scope);

  void leaveScope(rq::SymbolTable &scope);

  void destroyPreValue(rq::PreMultiHandle handle, rq::QualifiedType &type);

  /////////////////
  // situate.cpp //
  /////////////////
  [[nodiscard]] bool situateTree(rq::Module &module, rq::Situation situation,
                                 rq::Expression &expression);

  [[nodiscard]] bool situateTagBranch(rq::Module &module,
                                      rq::Situation branch_situation,
                                      rq::Expression &branch);

  [[nodiscard]] bool situateStatementBranch(rq::Module &module,
                                            rq::Situation situation,
                                            rq::Expression &branch);

  [[nodiscard]] bool situateChainBranch(rq::Module &module,
                                        rq::Situation situation,
                                        rq::Expression &branch);

  [[nodiscard]] bool situateNullary(rq::Situation situation,
                                    rq::Expression &expression);

  [[nodiscard]] bool situateNullaryOrUnaryTag(rq::Module &module,
                                              rq::Situation situation,
                                              rq::Expression &expression,
                                              rq::Situation branch0_situation);

  [[nodiscard]] bool situateUnaryTag(rq::Module &module,
                                     rq::Situation situation,
                                     rq::Expression &expression,
                                     rq::Situation branch0_situation);

  [[nodiscard]] bool situateUnaryOrBinaryTag(rq::Module &module,
                                             rq::Situation situation,
                                             rq::Expression &expression,
                                             rq::Situation branch0_situation,
                                             rq::Situation branch1_situation);

  [[nodiscard]] bool situateBinaryTag(rq::Module &module,
                                      rq::Situation situation,
                                      rq::Expression &expression,
                                      rq::Situation branch0_situation,
                                      rq::Situation branch1_situation);

  [[nodiscard]] bool situateBinaryOrTernaryTag(rq::Module &module,
                                               rq::Situation situation,
                                               rq::Expression &expression,
                                               rq::Situation branch0_situation,
                                               rq::Situation branch1_situation,
                                               rq::Situation branch2_situation);

  [[nodiscard]] bool situateTernaryTag(rq::Module &module,
                                       rq::Situation situation,
                                       rq::Expression &expression,
                                       rq::Situation branch0_situation,
                                       rq::Situation branch1_situation,
                                       rq::Situation branch2_situation);

  [[nodiscard]] bool situateNaryTag(rq::Module &module, rq::Situation situation,
                                    rq::Expression &expression,
                                    unsigned minimum_branch_count,
                                    rq::Situation branchn_situation);

  [[nodiscard]] bool situateNaryDifferentFirstTag(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Situation branch0_situation,
      rq::Situation branchn_situation);

  [[nodiscard]] bool situateNaryDifferentLastTag(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Situation branchn_situation,
      rq::Situation last_situation);

  [[nodiscard]] bool situateNaryDifferentFirstAndLastTag(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Situation branch0_situation,
      rq::Situation branchn_situation, rq::Situation last_situation);

  [[nodiscard]] bool situateNaryDifferentFirstParamterBranches(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      rq::Situation branch0_situation);

  [[nodiscard]] bool situateNaryParameterBranches(rq::Module &module,
                                                  rq::Situation situation,
                                                  rq::Expression &expression);

  [[nodiscard]] bool situateNaryFromFirstParameterBranches(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      rq::Expression &first_parameter);

  [[nodiscard]] bool situateStatement(rq::Module &module,
                                      rq::Expression &expression);

  [[nodiscard]] bool
  situateNameStatementTagStatement(rq::Module &module, rq::Situation situation,
                                   rq::Expression &expression);

  [[nodiscard]] bool situateNameStatementTag(rq::Module &module,
                                             rq::Situation situation,
                                             rq::Expression &expression);

  [[nodiscard]] bool situateStatementTagStatement(rq::Module &module,
                                                  rq::Situation situation,
                                                  rq::Expression &expression);

  [[nodiscard]] bool
  situateStatementMultiTagStatement(rq::Module &module, rq::Situation situation,
                                    rq::Expression &expression,
                                    rq::Situation tag_situation);

  [[nodiscard]] bool situateCatchStatement(rq::Module &module,
                                           rq::Situation situation,
                                           rq::Expression &expression);

  [[nodiscard]] bool situateArmStatement(rq::Module &module,
                                         rq::Situation situation,
                                         rq::Expression &expression);

  [[nodiscard]] bool situateForStatement(rq::Module &module,
                                         rq::Situation situation,
                                         rq::Expression &expression);

  [[nodiscard]] bool stiuateNameStatement(rq::Module &module,
                                          rq::Situation situation,
                                          rq::Expression &expression,
                                          rq::Situation name_situation);

  [[nodiscard]] bool situateStatementSequenceBranch(rq::Module &module,
                                                    rq::Expression &branch,
                                                    rq::ChainKind &chain);

  [[nodiscard]] bool
  situateStatementBranchesBeforeTag(rq::Module &module, rq::Expression &first,
                                    rq::Expression *&tag_ptr);

  [[nodiscard]] bool situateStatementBranches(rq::Module &module,
                                              rq::Expression *first_ptr);

  ////////////////
  // lookup.cpp //
  ////////////////
  void lookup(rq::SymbolTable &host, llvm::ArrayRef<rq::PathComponent> path,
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

  [[nodiscard]] rq::Entity *tryLookupBuiltin(rq::Name name);
};

} // namespace rq
