#pragma once

#include <rq/any-stack.hpp>
#include <rq/expressions.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/name.hpp>
#include <rq/see-value.hpp>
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
  rq::Expression *_expression_ptr;

  explicit RQ_ALWAYS_INLINE PathComponent(llvm::StringRef name,
                                          rq::Keyword keyword,
                                          rq::Expression &expression)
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

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getExpression() {
    return rq::dereferencePtr(this->_expression_ptr);
  }
};

struct SymbolicPathSnapshot final {
  using Self = rq::SymbolicPathSnapshot;

  rq::Route &route;
  rq::SymbolicPath &symbolic_path;
  rq::SymbolTable &host;
};

struct OutAst final {
  using Self = rq::OutAst;

  bool _is_ok : 1;
  rq::Forest _out_forest;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::OutAst makeError() {
    return rq::OutAst{false, rq::Forest{}};
  }

  [[nodiscard]] static rq::OutAst makeOk(rq::Forest forest) {
    return rq::OutAst{true, forest};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Forest getForest() const {
    return this->_out_forest;
  }
};

struct Modifiers final {
  using Self = rq::Modifiers;

  bool _is_ok : 1;
  const rq::Expression *_unascribed_ex4_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Modifiers makeError() {
    return rq::Modifiers{false, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Modifiers
  makeUnascribed(const rq::Expression &ex4) {
    return rq::Modifiers{true, &ex4};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasError() const {
    return !this->_is_ok;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &
  getUnascribedEx4() const {
    return rq::dereferencePtr(this->_unascribed_ex4_ptr);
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
  rq::Expression *_ex5_ptr;
  rq::QualifiedType *_type_ptr;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Deduction makeError() {
    return rq::Deduction{false, nullptr, nullptr};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::Deduction
  makeType(rq::Expression &ex5, rq::QualifiedType &type) {
    return rq::Deduction{true, &ex5, &type};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasError() const {
    return !this->_is_ok;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getEx5() const {
    return rq::dereferencePtr(this->_ex5_ptr);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getEx5() {
    return rq::dereferencePtr(this->_ex5_ptr);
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

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &getFar() {
    return rq::dereferencePtr(this->_var_ptr);
  }
};

struct RValue final {
  using Self = rq::RValue;

  bool _is_ok : 1;
  bool _is_temp : 1;
  rq::Expression *_ex5_ptr;
  rq::SeeMultiHandle _handle;

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue makeError() {
    return rq::RValue{false, false, nullptr, {}};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue
  makeTemporary(rq::Expression &ex5, rq::SeeMultiHandle handle) {
    return rq::RValue{true, true, &ex5, handle};
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE rq::RValue
  makeBorrowed(rq::Expression &ex5, rq::SeeMultiHandle handle) {
    return rq::RValue{true, false, &ex5, handle};
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsTemp() const {
    return this->_is_temp;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::SeeMultiHandle takeTemporaryHandle() {
    RQ_ASSERT(this->getIsTemp(), "value is not an owned temporary");
    rq::SeeMultiHandle handle = this->_handle;
    this->_handle = rq::SeeMultiHandle{};
    this->_is_temp = false;
    this->_is_ok = false;
    return handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::SeeMultiHandle getHandle() const {
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsOk() const { return this->_is_ok; }
};

struct PreScope final {
  rq::SymbolTable *_scope_ptr;
  rq::Checkpoint _checkpoint;
};

struct Generator final {
  using Self = rq::Generator;

  bool _is_ok : 1 {true};
  rq::Context *_context_ptr;
  rq::MultiGenArena<rq::SeeValue> _see_value_arena{};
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
  void enterScope(rq::SymbolTable &scope);
  void leaveScope(rq::SymbolTable &scope);
  void discardTemporary(rq::RValue &value);
  void destroyOwnedInteger(rq::SeeMultiHandle handle);
  [[nodiscard]] rq::PreEagerVariable &
  _lookupPreInteger(rq::SymbolTable &scope, const rq::Expression &expression);
  [[nodiscard]] rq::QualifiedType &_inferIntegerType(rq::SymbolTable &scope,
                                                     const rq::Expression &ex4);
  [[nodiscard]] rq::QualifiedType *_findIntegerType(rq::SymbolTable &scope,
                                                    const rq::Expression &ex4);
  [[nodiscard]] rq::Deduction
  _surveyIntegerDeduction(rq::SymbolTable &scope,
                          const rq::Expression &type_ex4,
                          const rq::Expression &ex4);
  [[nodiscard]] rq::RValue _surveyIntegerMath(rq::SymbolTable &scope,
                                              rq::Expression &ex5,
                                              rq::Destination &dest);
  [[nodiscard]] const llvm::APInt &
  _getInteger(const rq::SeeMultiHandle &handle) const;
  [[nodiscard]] rq::SeeMultiHandle _makeInteger(llvm::APInt integer);
  void _setIntegerLiteral(rq::Expression &ex5, const llvm::APInt &integer,
                          bool is_signed);

  [[nodiscard]] rq::OutAst surveyGlobalStatement(rq::SymbolTable &scope,
                                                 const rq::Expression &ex4);

  void validateModifiers(rq::ModifierFuseFlags found,
                         rq::ModifierFuseFlags allowed);

  [[nodiscard]] rq::Modifiers surveyModifiers(rq::SymbolTable &scope,
                                              const rq::Expression &ex4,
                                              rq::ModifierFactory &mods);

  [[nodiscard]] rq::OutAst surveyAssignment(rq::SymbolTable &scope,
                                            const rq::Expression &ex4,
                                            const rq::Expression &ascribed_ex4,
                                            rq::ModifierFactory &mods);

  [[nodiscard]] rq::LValue surveyLValue(rq::SymbolTable &scope,
                                        const rq::Expression &ex4,
                                        rq::ModifierFactory &mods);

  [[nodiscard]] rq::Deduction surveyDeduction(rq::SymbolTable &scope,
                                              const rq::Expression &type_ex4,
                                              const rq::Expression &ex4,
                                              rq::ModifierFactory &mods);

  [[nodiscard]] rq::RValue surveyRValue(rq::SymbolTable &scope,
                                        rq::Expression &ex5,
                                        rq::Destination &dest);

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
