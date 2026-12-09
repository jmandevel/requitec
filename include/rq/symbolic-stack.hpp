#pragma once

#include <rq/arena.hpp>
#include <rq/iterators.hpp>
#include <rq/utility.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

namespace rq {

struct EagerLifetimeManager;

struct Gawker final {
  using Self = rq::Gawker;

  rq::EagerLifetimeManager *_eager_lifetime_manager_ptr{nullptr};
  rq::Gawker *_prev_ptr{nullptr};
  rq::Gawker *_next_ptr{nullptr};

  RQ_ALWAYS_INLINE void setEagerLifetimeManagerPtr(
      rq::EagerLifetimeManager *eager_lifetime_manager_ptr);
};

struct EagerLifetimeManager final {
  using Self = rq::EagerLifetimeManager;

  rq::EagerLifetimeManager *_next_ptr{nullptr};
  rq::Gawker *_first_gawker_ptr{nullptr};

  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Gawker>
  getGawkerSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Gawker>
  getGawkerSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Gawker>
  getConstGawkerSubrange() const;
};

struct Checkpoint final {
  using Self = rq::Checkpoint;

  std::size_t _position;
  rq::EagerLifetimeManager *_first_eager_lifetime_manager_ptr{nullptr};
};

struct SymbolicStack final {
  using Self = rq::SymbolicStack;

  const std::size_t _capacity;
  rq::Arena _arena;
  std::size_t _position{0};
  rq::EagerLifetimeManager *_first_eager_lifetime_manager_ptr{nullptr};

  explicit SymbolicStack(std::size_t capacity = 2ULL * 1024 * 1024 * 1024);
  template <typename ItemParam, typename... ArgNParam>
  ItemParam *emplace(ArgNParam &&...arg_n);
  [[nodiscard]] rq::Checkpoint getCheckpoint();
  void rewind(rq::Checkpoint checkpoint);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::EagerLifetimeManager>
  getEagerLifetimeManagerSubrange();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::EagerLifetimeManager>
  getEagerLifetimeManagerSubrange() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::EagerLifetimeManager>
  getConstEagerLifetimeManagerSubrange() const;
};

} // namespace rq

#include <rq/detail/symbolic-stack.hpp>
