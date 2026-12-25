#pragma once

#include <llvm/Support/ErrorHandling.h>
#include <rq/any-stack.hpp>
#include <rq/utility.hpp>

#include <memory>

namespace rq {

RQ_ALWAYS_INLINE Checkpoint::Checkpoint(void *position_ptr)
    : _position_ptr{position_ptr} {}

[[nodiscard]] RQ_ALWAYS_INLINE const void *Checkpoint::getPositionPtr() const {
  return this->_position_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE void *Checkpoint::getPositionPtr() {
  return this->_position_ptr;
}

inline AnyStack::AnyStack(std::size_t capacity)
    : _arena{capacity}, _bump_ptr{this->_arena.getStartPtr()},
      _capacity_left{capacity} {}

template <typename LocalParam, typename... ArgNParam>
inline LocalParam &AnyStack::emplace(ArgNParam &&...arg_n) {
  using Local = LocalParam;
  void *temp_bump_ptr = this->_bump_ptr;
  std::size_t temp_capacity_left = this->_capacity_left;
  void *aligned_ptr = std::align(alignof(Local), sizeof(Local), temp_bump_ptr,
                                 temp_capacity_left);
  if (aligned_ptr == nullptr) {
    llvm::report_bad_alloc_error("out of memory");
  }
  this->_bump_ptr =
      reinterpret_cast<std::byte *>(temp_bump_ptr) + sizeof(Local);
  this->_capacity_left = temp_capacity_left - sizeof(Local);
  // NOTE: there are no exceptions in requitec release builds and exceptions in
  // debug builds are meant to crash.
  Local *local_ptr = std::construct_at(reinterpret_cast<Local *>(aligned_ptr),
                                       std::forward<ArgNParam>(arg_n)...);
  return rq::dereferencePtr(local_ptr);
}

[[nodiscard]] inline rq::Checkpoint AnyStack::getCheckpoint() {
  return rq::Checkpoint{this->_bump_ptr};
}

inline void AnyStack::restoreCheckpoint(rq::Checkpoint checkpoint) {
  RQ_ASSERT(this->_arena.getIsInArena(checkpoint.getPositionPtr()),
            "checkpoint not in stack");
  RQ_ASSERT(reinterpret_cast<std::byte *>(checkpoint._position_ptr) <=
                reinterpret_cast<std::byte *>(this->_bump_ptr),
            "checkpoint is past current bump ptr");
  this->_capacity_left += static_cast<std::size_t>(
      reinterpret_cast<std::byte *>(this->_bump_ptr) -
      reinterpret_cast<std::byte *>(checkpoint._position_ptr));
  this->_bump_ptr = checkpoint._position_ptr;
}

} // namespace rq
