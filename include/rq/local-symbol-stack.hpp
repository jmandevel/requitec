#pragma once

#include <rq/arena.hpp>
#include <rq/iterators.hpp>
#include <rq/utility.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

namespace rq {

struct EagerScope;
struct NamedLocalReflection;
struct Local;

struct LocalReflection final {
  using Self = rq::LocalReflection;

  rq::Local *_local_ptr{nullptr};
  rq::LocalReflection *_prev_ptr{nullptr};
  rq::LocalReflection *_next_ptr{nullptr};
};

struct LocalScopeLifetime final {
  using Self = rq::LocalScopeLifetime;

  // the scope before this one to revert to after leaving scope
  rq::LocalScopeLifetime *_prev_ptr{nullptr};
  // this is the position to revert the bump ptr to after this scope ends
  std::byte *_checkpoint;
  rq::EagerScope *_scope_ptr{nullptr};
  rq::UniqueEager *_first_unique_eager_ptr{nullptr};
};

struct LocalSymbolStack final {
  using Self = rq::LocalSymbolStack;

  static constexpr std::size_t DEFAULT_CAPACITY = rq::Arena::DEFAULT_CAPACITY;

  rq::Arena _arena;
  std::byte *_bump_ptr;
  rq::LocalScopeLifetime *_top_lifetime_ptr;

  explicit inline LocalSymbolStack(
      std::size_t capacity = Self::DEFAULT_CAPACITY);
  template <typename LocalParam, typename... ArgNParam>
  inline LocalParam &emplace(ArgNParam &&...arg_n);
  inline template <typename ScopeParam, typename... ArgNParam>
  inline ScopeParam &enterScope(ArgNParam &&..arg_n);
  inline void enterFrame();
  inline void leaveScope();
};

} // namespace rq

#include <rq/detail/local-symbol-stack.hpp>