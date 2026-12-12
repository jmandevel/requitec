#pragma once

#include <rq/expressions.hpp>
#include <rq/utility.hpp>

namespace rq {

struct Forest final {
  using Self = rq::Forest;

  rq::Expression *_first_ptr{nullptr};
  rq::Expression *_last_ptr{nullptr};

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getFirstPtr() const {
    return this->_first_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getFirstPtr() {
    return this->_first_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getLastPtr() const {
    return this->_last_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getLastPtr() {
    return this->_last_ptr;
  }
};

struct ForestFactory final {
  using Self = rq::ForestFactory;

  rq::Expression *_first_ptr = nullptr;
  rq::Expression *_last_ptr = nullptr;

  ForestFactory() = default;
  ForestFactory(const Self &) = delete;
  ForestFactory(Self &&) = delete;
  ~ForestFactory() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getFirstPtr() {
    return this->_first_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getFirstPtr() const {
    return this->_first_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Expression *getLastPtr() {
    return this->_last_ptr;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Expression *getLastPtr() const {
    return this->_last_ptr;
  }
  RQ_ALWAYS_INLINE void appendTree(rq::Expression &branch) {
    [[unlikely]] if (this->_first_ptr == nullptr) {
      this->_first_ptr = nullptr;
      this->_last_ptr = nullptr;
      return;
    }
    rq::Expression &previous_last = rq::dereferencePtr(this->_last_ptr);
    previous_last.setNext(branch);
    this->_last_ptr = &branch;
  }
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Forest build() {
    rq::Forest forest{this->_first_ptr, this->_last_ptr};
    return forest;
  }
};

} // namespace rq
