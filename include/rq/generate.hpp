#pragma once

#include <rq/any-stack.hpp>
#include <rq/entity.hpp>
#include <rq/expressions.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/name.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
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

  [[nodiscard]] rq::EvaluationResult
  evaluateStringLiteral(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateGlyphLiteral(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStorageLiteral(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLogicalAnd(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLogicalOr(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLogicalComplement(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLogicalChain(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest,
                       bool stop_value);

  [[nodiscard]] rq::EvaluationResult
  evaluateBooleanOperand(rq::SymbolTable &host, rq::Expression &operand,
                         bool &out_value);

  [[nodiscard]] rq::EvaluationResult evaluateGreater(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateGreaterEqual(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLess(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLessEqual(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEqual(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNotEqual(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateComparison(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] bool comparisonHolds(rq::Keyword op,
                                     llvm::APFloat::cmpResult order) const;
  [[nodiscard]] llvm::APFloat::cmpResult
  compareValues(const rq::ManualPreValue &lhs, const rq::ManualPreValue &rhs,
                const rq::Symbol &type) const;

  [[nodiscard]] rq::EvaluationResult evaluateInstantiateExtensionType(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInstantiateConformity(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInstantiateRealization(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAscribeQualifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] bool
  evaluateInstantiateModifierAttachment(rq::SymbolTable &host,
                                        const rq::Expression &expression,
                                        rq::ModifierFactory &mods);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateQualifierAttachment(rq::SymbolTable &host,
                                         rq::Expression &expression,
                                         rq::QualifierFactory &qualifiers);

  [[nodiscard]] rq::EvaluationResult
  evaluateAsIdentifierOf(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConcatenate(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateJuxt(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateJuxtType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateJuxtRangeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                      rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateTrip(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTripRangeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                      rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdd(rq::SymbolTable &host,
                                                 rq::Expression &expression,
                                                 rq::QualifiedType &qtype,
                                                 rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSubtract(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMultiply(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateDivide(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateModulus(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateWrappingAdd(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateWrappingSubtract(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateWrappingMultiply(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSaturatingAdd(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSaturatingSubtract(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSaturatingMultiply(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateNegate(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMathOperator(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  void applyIntegerMath(rq::Keyword op, llvm::APInt &lhs,
                        const llvm::APInt &rhs, bool is_signed) const;
  void applyFloatMath(rq::Keyword op, llvm::APFloat &lhs,
                      const llvm::APFloat &rhs) const;

  [[nodiscard]] rq::EvaluationResult evaluateAsOf(rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateOfOf(rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateCastOf(rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseCastOf(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSignatureCastOf(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseOr(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseAnd(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseXor(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseComplement(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseShiftLeft(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseShiftRight(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseRotateLeft(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitwiseRotateRight(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateContentOf(rq::Expression &expression, rq::QualifiedType &qtype,
                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePtrOf(rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSliceOf(rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateProcPtrOf(rq::Expression &expression, rq::QualifiedType &qtype,
                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateRefOf(rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateDataPtrOf(rq::Expression &expression, rq::QualifiedType &qtype,
                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateMoveOf(rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateTakeOf(rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateCall(rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEmplaceOf(rq::Expression &expression, rq::QualifiedType &qtype,
                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInvokeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateComposeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateDecomposeOf(rq::Expression &expression, rq::QualifiedType &qtype,
                      rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdaptOf(rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInitOf(rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInplaceDestroyOf(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInplaceInitOf(rq::Expression &expression, rq::QualifiedType &qtype,
                        rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateWrap(rq::Expression &expression, rq::QualifiedType &qtype,
                          rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateArray(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateStackArray(rq::Expression &expression,
                                rq::QualifiedType &qtype,
                                rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateRef(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiatePtr(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateSlice(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateSplit(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateGeneric(rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateComposition(rq::Expression &expression,
                                 rq::QualifiedType &qtype,
                                 rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateAdaption(rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateTuple(rq::Expression &expression, rq::QualifiedType &qtype,
                           rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateLayout(rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSpecialize(rq::Expression &expression, rq::QualifiedType &qtype,
                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInstantiateSignature(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::QualifiedType *
  evaluateSignatureBindingType(rq::SymbolTable &host, rq::Expression &binding,
                               rq::Name &out_name);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiatePlacement(rq::Expression &expression,
                               rq::QualifiedType &qtype,
                               rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateParameter(rq::Expression &expression,
                               rq::QualifiedType &qtype,
                               rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateProc(rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateArray(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStackArray(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateTrue(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateFalse(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMaxAlign(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCallsite(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIntegerLiteralType(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFloatLiteralType(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStringLiteralType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateGlyphLiteralType(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRandomSymbolType(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUninitType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIndeterminateType(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateUnknown(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInferenceType(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateExpressionType(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateExpressionRangeType(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRangeType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateVoidType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoReturnType(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBoolType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateHalfType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSingleType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateDoubleType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateQuadrupleType(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBinary16Type(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBinary32Type(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBinary64Type(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBinary128Type(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBFloat16Type(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSIntType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUIntType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFSIntType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFUIntType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLSIntType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLUIntType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSSizeType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUSizeType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSIndexType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUIndexType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCharType(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAsciiType(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUtf8Type(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUtf32Type(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariadicArgumentsType(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateNextVariadicArgumentOf(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCheckGlobal(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCheckFrame(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateValidate(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInstantiateSequenceType(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateWhilstType(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateDoType(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInstantiateSequence(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateImportOf(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateC(rq::SymbolTable &host,
                                               rq::Expression &expression,
                                               rq::QualifiedType &qtype,
                                               rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoModifier(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAnchorModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInitsModifier(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFlankModifier(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateOpaqueModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePublicModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateExportModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePartiallyMutableModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEagerModifier(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLazyModifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePostModifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePreModifier(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAliasModifier(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEnumeratorModifier(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConceptModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRuntimeModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateComtimeModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAnytimeModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStartupModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSingletonModifier(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCaptureModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInlineModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePureModifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMangleModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePackModifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLikelyModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUnlikelyModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateDepreciatedModifier(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateExperimentalModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMovableModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCopyableModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateVariadicModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePolyadicModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLocationModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTemplateModifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConstraintModifier(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAutoModifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateVirtualModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRequireModifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEnsureModifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentElementCountModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentAtModifier(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentSliceModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentDestroyModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentPeekModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentConsumeModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentProbeModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentIterateModifier(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoMutQualifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePartialMutQualifier(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMutQualifier(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoBoundQualifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBoundQualifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoAlignQualifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAlignQualifier(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoUninitQualifier(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUninitQualifier(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNoTextualQualifier(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTextualQualifier(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateModuleOf(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMemberOf(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateBakeOf(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateByteSizeOf(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBitDepthOf(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateBoundOf(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAlignOf(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateElementCountOf(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSnippetOf(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateNameOf(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLineOf(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateColumnOf(rq::SymbolTable &host, rq::Expression &expression,
                   rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateIsOf(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateHoldsOf(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateTypeOf(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateHasMemberOf(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateHasOf(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateGetOf(rq::SymbolTable &host,
                                                   rq::Expression &expression,
                                                   rq::QualifiedType &qtype,
                                                   rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSignatureOf(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSynonymOf(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAtOf(rq::SymbolTable &host,
                                                  rq::Expression &expression,
                                                  rq::QualifiedType &qtype,
                                                  rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePeekOf(rq::SymbolTable &host,
                                                    rq::Expression &expression,
                                                    rq::QualifiedType &qtype,
                                                    rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateProbeOf(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIterateOf(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUnderlyingValueOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUnderlyingTypeOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateReflectOf(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStorageOf(rq::SymbolTable &host, rq::Expression &expression,
                    rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEagerOf(rq::SymbolTable &host,
                                                     rq::Expression &expression,
                                                     rq::QualifiedType &qtype,
                                                     rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateOverloadOf(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentElementCountOf(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentAtOf(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentSliceOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentDestroyOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentPeekOf(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentConsumeOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentProbeOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateInherentIterateOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePolymorphOf(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSynonymWithUidOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateParameterRangeOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNextAfterOf(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateOverloadRangeOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSpecializationRangeOf(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTemplateOf(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTemplateRangeOf(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConstructorRangeOf(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateResolveTemplateOf(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateResolveProcOf(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateResolveAdapterOf(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAnyConcept(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTypeConcept(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateComtimeConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRuntimeConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAnytimeConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIteratorConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRouteConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFigurativeConcept(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateReflectionConcept(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePrimitiveConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateFittingPrimitiveConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePlatformPrimitiveConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateStandardPrimitiveConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateScaledPrimitiveConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSignedConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateUnsignedConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIntConcept(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateExactIntConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFastIntConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLeastIntConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateFloatConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBinaryConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateBFloatConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateGlyphConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConceptConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSubsymbolConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateArrayConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateStackArrayConcept(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRefConcept(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePtrConcept(rq::SymbolTable &host, rq::Expression &expression,
                     rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSliceConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSplitConcept(rq::SymbolTable &host, rq::Expression &expression,
                       rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateCompositionConcept(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAdaptionConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateModuleConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateImportConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePortalConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateRealizationConcept(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateConformityConcept(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTripConcept(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateJuxtConcept(rq::SymbolTable &host, rq::Expression &expression,
                      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSequenceConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIntervalConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInfiniteSequenceConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateFiniteSequenceConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEagerDeclarationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAnchorConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEnumeratorConcept(rq::SymbolTable &host, rq::Expression &expression,
                            rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateVariableConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEagerVariableConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePostEagerVariableConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePreEagerVariableConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateParameterConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSignatureParameterConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLayoutParameterConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateParameterListConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSignatureConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateLayoutConcept(rq::SymbolTable &host, rq::Expression &expression,
                        rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePlacementConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSynonymConcept(rq::SymbolTable &host, rq::Expression &expression,
                         rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateSymbolTableConcept(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateNamespaceConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEagerScopingStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateIfStatementConcept(rq::SymbolTable &host, rq::Expression &expression,
                             rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateElseIfStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateElseStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSwitchStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateCaseStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateForStatementConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateWhileStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateScopeStatementConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateOverloadConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateTemplateConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateClassImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateClassOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateClassSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateClassTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEnumImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEnumOverloadConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEnumSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateEnumTemplateConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInterfaceImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInterfaceOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInterfaceSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInterfaceTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdapterImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdapterOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdapterSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAdapterTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateProcImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateProcOverloadConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateProcSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateProcTemplateConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLazyVariableImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLazyVariableOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLazyVariableSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLazyVariableTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAliasImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAliasOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAliasSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAliasTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateConceptImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateConceptOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateConceptSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateConceptTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariantImplementationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariantOverloadConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariantSpecializationConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariantTemplateConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateAttributeConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateModifierConcept(rq::SymbolTable &host, rq::Expression &expression,
                          rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAnchorModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateForkedInitializationModifierConcept(rq::SymbolTable &host,
                                              rq::Expression &expression,
                                              rq::QualifiedType &qtype,
                                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateContainerModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVisibilityModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAccessModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateMutabilityModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEvaluationTimeModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateDialectModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateTenureModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInitializationTimeModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateClosureModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLinkageModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSideEffectsModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateMangleModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluatePackModifierConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateBranchTrendModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateSupportNoticeModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateMovableModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateCopyableModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVariadicModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluatePolyadicModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateOffsetModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateLazyDeclarationModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateConstraintModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateDeductionModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateVirtualityModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateRequireModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateEnsureModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateInherentModifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateQualifierConcept(rq::SymbolTable &host, rq::Expression &expression,
                           rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult
  evaluateMutQualifierConcept(rq::SymbolTable &host, rq::Expression &expression,
                              rq::QualifiedType &qtype,
                              rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateBoundQualifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateAlignQualifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateUninitQualifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  [[nodiscard]] rq::EvaluationResult evaluateTextualQualifierConcept(
      rq::SymbolTable &host, rq::Expression &expression,
      rq::QualifiedType &qtype, rq::PreMultiHandle dest);

  void storeIntegerValue(rq::Expression &expression, rq::QualifiedType &qtype,
                         rq::PreMultiHandle dest, llvm::APInt value);

  [[nodiscard]] rq::ManualPreValue &
  createLiteralTemporary(rq::Expression &expression, rq::QualifiedType &qtype);

  [[nodiscard]] rq::QualifiedType *evaluateQtype(rq::SymbolTable &host,
                                                 rq::Expression &expression);

  [[nodiscard]] rq::EvaluationResult
  evaluateReflectedSymbol(rq::SymbolTable &host, rq::Expression &expression,
                          rq::Symbol *&out_symbol_ptr);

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
