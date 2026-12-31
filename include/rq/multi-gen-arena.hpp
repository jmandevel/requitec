#pragma once

#include <rq/arena.hpp>
#include <rq/iterators.hpp>
#include <rq/manual-lifetime.hpp>
#include <rq/utility.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace rq {

template <typename ItemParam> struct Slot;

template <typename ItemParam> struct Handle final {
  using Item = ItemParam;
  using Self = rq::Handle<Item>;
  using Slot = rq::Slot<Item>;

  std::uint64_t _generation{0};
  Slot *_slot_ptr{nullptr};

  Handle() = default;
  explicit RQ_ALWAYS_INLINE Handle(Slot &slot);
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const Item *getItemPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr();
};

template <typename ItemParam> struct MultiHandle final {
  using Item = ItemParam;
  using Self = rq::MultiHandle<Item>;
  using Slot = rq::Slot<Item>;
  using Handle = rq::Handle<Item>;

  template <typename ValueParam> struct ItemIteratorPolicy final {
    using SlotPtr =
        std::conditional_t<std::is_const_v<ValueParam>, const Slot *, Slot *>;
    struct State final {
      SlotPtr current{nullptr};
      SlotPtr end{nullptr};
      std::uint64_t generation{0};

      bool operator==(const State &) const = default;
    };

    RQ_ALWAYS_INLINE void next(State &state) const { ++state.current; }
    [[nodiscard]] RQ_ALWAYS_INLINE bool getIsDone(const State &state) const {
      return state.current == state.end;
    }
    [[nodiscard]] RQ_ALWAYS_INLINE ValueParam &value(const State &state) const {
      RQ_ASSERT(!this->getIsDone(state), "iterator at end");
      RQ_ASSERT(state.current->getGeneration() == state.generation,
                "stale handle");
      return state.current->getItem();
    }
  };

  template <typename ValueParam>
  using ItemIterator =
      rq::Iterator<typename ItemIteratorPolicy<ValueParam>::State,
                   ItemIteratorPolicy<ValueParam>, ValueParam>;
  // Form the subrange only when requested; handles can refer to incomplete
  // items.
  template <typename ValueParam = Item>
  using ItemSubrange = rq::Subrange<ItemIterator<ValueParam>>;
  template <typename ValueParam = Item>
  using ConstItemSubrange = rq::Subrange<ItemIterator<const ValueParam>>;

  std::uint64_t _generation{0};
  Slot *_first_ptr{nullptr};
  std::size_t _count{0};

  RQ_ALWAYS_INLINE MultiHandle() = default;
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &slot);
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &first, std::size_t count);
  RQ_ALWAYS_INLINE MultiHandle(const Handle &handle);
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const Item *
  getItemPtr(std::size_t slot_i) const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr(std::size_t slot_i);
  [[nodiscard]] RQ_ALWAYS_INLINE std::size_t getCount() const;
  template <typename ValueParam = Item>
    requires std::is_same_v<ValueParam, Item>
  [[nodiscard]] RQ_ALWAYS_INLINE ItemSubrange<ValueParam> getItemSubrange();
  template <typename ValueParam = Item>
    requires std::is_same_v<ValueParam, Item>
  [[nodiscard]] RQ_ALWAYS_INLINE ConstItemSubrange<ValueParam>
  getItemSubrange() const;
  template <typename... ArgNParam>
  [[nodiscard]] RQ_ALWAYS_INLINE Item &constructItem(std::size_t slot_i,
                                                     ArgNParam &&...arg_n);
  [[nodiscard]] RQ_ALWAYS_INLINE Handle getHandle(std::size_t slot_i) const;
  [[nodiscard]] RQ_ALWAYS_INLINE MultiHandle getSpan(std::size_t start_i,
                                                     std::size_t count) const;
};

template <typename ItemParam> struct AdjacentEmptySlot final {
  using Item = ItemParam;
  using Self = rq::AdjacentEmptySlot<Item>;
  using Slot = rq::Slot<Item>;

  std::size_t _count{0};
  Slot **_link_ptr{nullptr};
  Slot *_next_empty_ptr{nullptr};

  AdjacentEmptySlot() = default;
  explicit inline AdjacentEmptySlot(std::size_t count,
                                    Slot **link_ptr = nullptr,
                                    Slot *next_empty_ptr = nullptr)
      : _count{count}, _link_ptr{link_ptr}, _next_empty_ptr{next_empty_ptr} {}

  static inline void link(Slot **link_ptr, Slot *first_ptr, std::size_t count,
                          Slot *next_ptr);
  inline void unlink();
};

template <typename ItemParam> struct Slot final {
  using Item = ItemParam;
  using Self = rq::Slot<Item>;
  using AdjacentEmptySlot = rq::AdjacentEmptySlot<Item>;

  std::uint64_t _generation{0};
  rq::ManualLifetime<Item, AdjacentEmptySlot> _item;

  Slot() = default;
  explicit RQ_ALWAYS_INLINE Slot(std::uint64_t generation);
  explicit RQ_ALWAYS_INLINE Slot(std::uint64_t generation, Item &&item)
    requires std::is_move_constructible_v<ItemParam>;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const Item &getItem() const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item &getItem();
  [[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t getGeneration() const;
  template <typename... ArgNParam>
  RQ_ALWAYS_INLINE Item &constructItem(ArgNParam &&...arg_n);
};

template <typename ItemParam> struct MultiGenArena final {
  using Item = ItemParam;
  using Self = rq::MultiGenArena<Item>;
  using Slot = rq::Slot<Item>;
  using Handle = rq::Handle<Item>;
  using MultiHandle = rq::MultiHandle<Item>;

  rq::Arena _arena;
  Slot *_first_empty_ptr{nullptr};
  Slot *_start_ptr{nullptr};
  Slot *_lub_ptr{nullptr};
  std::uint64_t _generation{0};

  explicit inline MultiGenArena(
      std::size_t capacity = rq::Arena::DEFAULT_CAPACITY);

  inline void releaseSlots(const MultiHandle &handle);
  inline MultiHandle acquireSlots(std::size_t count);
};

} // namespace rq

#include <rq/detail/multi-gen-arena.hpp>
