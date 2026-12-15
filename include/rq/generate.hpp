#pragma once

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

struct Statement final {
  using Self = rq::Statement;

  bool _is_ok : 1;
  rq::Forest _postquite_forest;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Statement makeError() {
    return rq::Statement{false, rq::Forest{}};
  }

  [[nodiscard]] static rq::Statement makeOk(rq::Forest postquite_forest) {
    return rq::Statement{true, postquite_forest};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Forest getForest() const {
    return this->_postquite_forest;
  }
};

struct Modifiers final {
  using Self = rq::Modifiers;

  bool _is_ok : 1;
  const rq::Expression *_unascribed_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Modifiers makeError() {
    return rq::Modifiers{false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Modifiers
  makeOk(const rq::Expression &unascribed) {
    return rq::Modifiers{true, &unascribed};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getUnascribed() const {
    return rq::dereferencePtr(this->_unascribed_ptr);
  }
};

struct LValue final {
  using Self = rq::LValue;

  bool _is_ok : 1;
  bool _is_binding : 1;
  rq::Entity *_dest_ptr;

  [[nodiscard]] static rq::LValue makeError() {
    return rq::LValue{false, false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::LValue
  makeBinding(rq::Entity &dest) {
    return rq::LValue{true, true, &dest};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::LValue
  makeReassignment(rq::Entity &dest) {
    return rq::LValue{true, false, &dest};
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

struct Deduction final {
  using Self = rq::Deduction;

  bool _is_ok : 1;
  rq::QualifiedType *_type_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Deduction makeError() {
    return rq::Deduction{false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Deduction
  makeOk(rq::QualifiedType &type) {
    return rq::Deduction{true, &type};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasError() const {
    return !this->_is_ok;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getType() const {
    return rq::dereferencePtr(this->_type_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getType() {
    return rq::dereferencePtr(this->_type_ptr);
  }
};

struct Destination final {
  using Self = rq::Destination;

  rq::QualifiedType &_type;
  rq::Entity *_var_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Destination
  makeTempDestination(rq::QualifiedType &type) {
    return rq::Destination{type, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Destination
  makeVarDestination(rq::QualifiedType &type, rq::Entity &var) {
    return rq::Destination{type, &var};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTemp() const {
    return this->_var_ptr == nullptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getType() const {
    return this->_type;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getType() {
    return this->_type;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &getVar() const {
    return rq::dereferencePtr(this->_var_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getVar() {
    return rq::dereferencePtr(this->_var_ptr);
  }
};

struct RValue final {
  using Self = rq::RValue;

  bool _is_ok : 1;
  bool _is_temp : 1;
  rq::PreMultiHandle _handle;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue makeError() {
    return rq::RValue{false, false, {}};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue
  makeTemporary(rq::PreMultiHandle handle) {
    return rq::RValue{true, true, handle};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue
  makeBorrowed(rq::PreMultiHandle handle) {
    return rq::RValue{true, false, handle};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTemp() const {
    return this->_is_temp;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreMultiHandle getTemporaryHandle() {
    RQ_ASSERT(this->getIsTemp(), "value is not an owned temporary");
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreMultiHandle getHandle() const {
    RQ_ASSERT(!this->getIsTemp(), "value is owned temporary");
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }
};

struct PreScope final {
  using Self = rq::PreScope;

  rq::SymbolTable &scope;
  rq::Checkpoint &checkpoint;
};

struct Generator final {
  using Self = rq::Generator;

  bool _is_ok : 1 {true};
  rq::Context *_context_ptr;
  rq::MultiGenArena<rq::PreValue> _pre_value_arena{};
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

  [[nodiscard]] bool generateSourceModule();

  void surveyModule(rq::Module &module);

  void validateModifiers(rq::ModifierFuseFlags found,
                         rq::ModifierFuseFlags allowed);

  [[nodiscard]] rq::Modifiers surveyModifiers(rq::SymbolTable &scope,
                                              const rq::Expression &ex4,
                                              rq::ModifierFactory &mods);

  [[nodiscard]] rq::Statement surveyStatement(rq::SymbolTable &scope,
                                              const rq::Expression &ex4);

  [[nodiscard]] rq::LValue surveyLValue(rq::SymbolTable &scope,
                                        const rq::Expression &ex4,
                                        rq::ModifierFactory &mods);

  [[nodiscard]] rq::Deduction surveyDeduced(rq::SymbolTable &scope,
                                            const rq::Expression &ex4,
                                            rq::ModifierFactory &mods);

  [[nodiscard]] rq::RValue surveyRValue(rq::SymbolTable &scope,
                                        const rq::Expression &ex5,
                                        rq::Destination &dest);

  /////////////////
  // resolve.cpp //
  /////////////////
  [[nodiscard]] bool resolveTree(rq::SymbolTable &host,
                                 rq::Expression &expression);

  [[nodiscard]] bool resolveIdentifierLiteral(rq::SymbolTable &host,
                                              rq::Expression &expression);

  [[nodiscard]] bool resolveBranches(rq::SymbolTable &host,
                                     rq::Expression &expression);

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

  [[nodiscard]] bool situateUnsituatedAscribeExpression(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Keyword situated_keyword,
      rq::Situation branchn_situation, rq::Situation last_situation);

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
