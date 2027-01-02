#pragma once

#include <rq/entity.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/name.hpp>
#include <rq/utility.hpp>
#include <rq/value.hpp>

#include <llvm/ADT/SmallPtrSet.h>

namespace rq {

struct Context;
struct Expression;
struct SymbolTable;
struct QualifiedType;
struct Route;
struct SymbolicPath;
struct Module;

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

enum class ReductionResult { ERROR, INDETERMINATE, DETERMINMATE };

struct Generator final {
  using Self = rq::Generator;

  rq::Context &_context;
  rq::MultiGenArena<rq::Value> _value_arena{};

  explicit RQ_ALWAYS_INLINE Generator(rq::Context &context)
      : _context{context} {}
  Generator(const Self &) = delete;
  Generator(Self &&) = delete;
  ~Generator() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Context &getContext() const {
    return this->_context;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Context &getContext() {
    return this->_context;
  }

  [[nodiscard]] bool generateSourceModule();

  [[nodiscard]] bool surveyModule(rq::Module &module);

  [[nodiscard]] bool surveyGlobalStatement(rq::SymbolTable &host,
                                           rq::Expression &expression);

  [[nodiscard]] bool introspectRvalue(rq::SymbolTable &host,
                                      rq::Expression &expression);

  [[nodiscard]] rq::ReductionResult reduceValue(rq::SymbolTable &host,
                                                rq::Expression &expression,
                                                rq::QualifiedType &qtype);

  [[nodiscard]] rq::ReductionResult
  reduceValue(rq::SymbolTable &host, rq::Expression &expression,
              rq::QualifiedType &qtype, std::vector<rq::Store> &inout_temps);

  [[nodiscard]] rq::Name evaluateName(rq::SymbolTable &host,
                                      rq::Expression &expression);

  [[nodiscard]] bool evaluateValue(rq::SymbolTable &host,
                                   rq::Expression &expression, rq::Store dest);

  [[nodiscard]] bool evaluateIntegerLiteral(rq::Expression &expression,
                                            rq::Store dest);

  [[nodiscard]] bool evaluateFloatLiteral(rq::Expression &expression,
                                          rq::Store dest);

  [[nodiscard]] bool evaluateNaryNumericOperator(rq::SymbolTable &host,
                                                 rq::Expression &expression,
                                                 rq::Store dest);

  [[nodiscard]] rq::QualifiedType *
  deduceQualifiedType(rq::SymbolTable &host, rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  deduceArithmeticQualifiedType(rq::SymbolTable &host,
                                rq::Expression &expression);

  [[nodiscard]] rq::QualifiedType *
  mergeArithmeticQualifiedTypes(rq::QualifiedType *original_ptr,
                                rq::QualifiedType *narrowed_ptr);

  [[nodiscard]] rq::QualifiedType *
  completeQualifiedType(rq::QualifiedType &qtype);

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

  [[nodiscard]] rq::Entity *tryResolveBuiltin(rq::Name name);

  [[nodiscard]] bool resolveIdentifierOf(rq::SymbolTable &host,
                                         rq::Expression &expression);

  [[nodiscard]] bool implementAll(rq::Module &module);

  [[nodiscard]] bool tryImplement(rq::TableMember &member);

  [[nodiscard]] rq::Store createStore(rq::QualifiedType &qtype);

  [[nodiscard]] bool destroyStore(rq::Store store);

  [[nodiscard]] rq::Entity *tryAcquireEntity(rq::Store store);
};

} // namespace rq
