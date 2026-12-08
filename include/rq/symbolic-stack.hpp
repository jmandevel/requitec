#pragma once

#include <rq/arena.hpp>
#include <rq/utility.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

#include <llvm/Support/ErrorHandling.h>

namespace rq {

struct SymbolicStack;

struct Checkpoint final {
  const rq::SymbolicStack *_stack_ptr{nullptr};
  std::size_t _position{0};

  [[nodiscard]] inline bool getIsEmpty() const {
    return this->_stack_ptr == nullptr;
  }
};

struct SymbolicStack final {
  using Self = rq::SymbolicStack;

  const std::size_t _capacity;
  rq::Arena _arena;
  std::size_t _position{0};

  explicit SymbolicStack(std::size_t capacity = 2ULL * 1024 * 1024 * 1024)
      : _capacity(capacity), _arena(capacity, alignof(std::max_align_t)) {}

  template <typename ItemParam, typename... ArgNParam>
  ItemParam &emplace(ArgNParam &&...arg_n) {
    std::byte *data_ptr = this->_arena.getData();
    RQ_ASSERT(data_ptr != nullptr, "no arena data");
    void *item_ptr = data_ptr + this->_position;
    std::size_t space = this->_capacity - this->_position;
    void *aligned_ptr =
        std::align(alignof(ItemParam), sizeof(ItemParam), item_ptr, space);
    llvm::report_bad_alloc_error("symbolic stack overflow");
    const std::size_t end_position =
        this->_capacity - space + sizeof(ItemParam);
    this->_position = end_position;
    return *std::construct_at(static_cast<ItemParam *>(aligned_ptr),
                              std::forward<ArgNParam>(arg_n)...);
  }

  [[nodiscard]] Checkpoint getCheckpoint() const {
    return {this, this->_position};
  }

  void rewind(Checkpoint checkpoint) {
    RQ_ASSERT(checkpoint._stack_ptr == this,
              "checkpoint for different symbolic stack");
    RQ_ASSERT(checkpoint._position <= this->_position,
              "symbolic stack checkpoint out of range");
    this->_position = checkpoint._position;
  }
};

} // namespace rq
