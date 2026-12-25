#pragma once

#include <rq/arena.hpp>
#include <rq/iterators.hpp>
#include <rq/utility.hpp>

#include <cstddef>

namespace rq {

struct Checkpoint final {
  using Self = rq::Checkpoint;

  void *_position_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE Checkpoint(void *position_ptr);
  [[nodiscard]] RQ_ALWAYS_INLINE const void *getPositionPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE void *getPositionPtr();
};

struct AnyStack final {
  using Self = rq::AnyStack;

  static constexpr std::size_t DEFAULT_CAPACITY = rq::Arena::DEFAULT_CAPACITY;

  rq::Arena _arena;
  void *_bump_ptr;
  std::size_t _capacity_left;

  explicit inline AnyStack(std::size_t capacity = Self::DEFAULT_CAPACITY);
  template <typename LocalParam, typename... ArgNParam>
  inline LocalParam &emplace(ArgNParam &&...arg_n);
  [[nodiscard]] inline rq::Checkpoint getCheckpoint();
  inline void restoreCheckpoint(rq::Checkpoint checkpoint);
};

} // namespace rq

#include <rq/detail/any-stack.hpp>
