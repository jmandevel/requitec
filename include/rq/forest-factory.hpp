#pragma once

#include <rq/utility.hpp>

namespace rq {

struct Expression;

struct ForestFactory final {
  using Self = rq::ForestFactory;

  rq::Expression *_expression_ptr = nullptr;
  rq::Expression *_last_ptr = nullptr;

  ForestFactory() = default;
  ForestFactory(const Self &) = default;
  ForestFactory(Self &&) = default;
  ~ForestFactory() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasExpression() const {
    return this->_expression_ptr != nullptr;
  }
  RQ_ALWAYS_INLINE void setExpression(rq::Expression &expression) {
    rq::assignSingleValue(this->_expression_ptr, &expression);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getExpression() {
    return rq::dereferencePtr(this->_expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getExpression() const {
    return rq::dereferencePtr(this->_expression_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getExpressionPtr() {
    return this->_expression_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *
  getExpressionPtr() const {
    return this->_expression_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE bool getHasLast() const {
    return this->_last_ptr != nullptr;
  }
  RQ_ALWAYS_INLINE void setLast(rq::Expression &last) {
    this->_last_ptr = &last;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression &getLast() {
    return rq::dereferencePtr(this->_last_ptr);
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression &getLast() const {
    return rq::dereferencePtr(this->_last_ptr);
  }
  void appendTree(rq::Expression &tree);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *build() {
    rq::Expression *expression_ptr = this->getExpressionPtr();
    this->_expression_ptr = nullptr;
    this->_last_ptr = nullptr;
    return expression_ptr;
  }
};

} // namespace rq
