#pragma once

#include <rq/arena.hpp>
#include <rq/manual-lifetime.hpp>
#include <rq/utility.hpp>

#include <cstddef>
#include <cstdint>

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

  std::uint64_t _generation{0};
  Slot *_first_ptr{nullptr};
  std::size_t _count{0};

  RQ_ALWAYS_INLINE MultiHandle() = default;
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &slot);
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &first, std::size_t count);
  RQ_ALWAYS_INLINE MultiHandle(Handle &handle);
  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const;
  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const;
  [[nodiscard]] RQ_ALWAYS_INLINE const Item *getItemPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE const Item *
  getItemPtr(std::size_t index) const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr(std::size_t index);
};

template <typename ItemParam> struct NextEmptySlot final {
  using Item = ItemParam;
  using Self = rq::NextEmptySlot<Item>;
  using Slot = rq::Slot<Item>;

  Slot *_next_empty_ptr{nullptr};

  NextEmptySlot();
  explicit inline NextEmptySlot(Slot *next_empty_ptr);

  [[nodiscard]] RQ_ALWAYS_INLINE const Slot *getNextEmptyPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE Slot *getNextEmptyPtr();
};

template <typename ItemParam> struct Slot final {
  using Item = ItemParam;
  using Self = rq::Slot<Item>;
  using NextEmptySlot = rq::NextEmptySlot<Item>;

  std::uint64_t _generation{0};
  rq::ManualLifetime<Item, NextEmptySlot> _item{};

  Slot() = default;
  explicit RQ_ALWAYS_INLINE Slot(std::uint64_t generation);
  explicit RQ_ALWAYS_INLINE Slot(std::uint64_t generation, Item &&item);
  [[nodiscard]] RQ_ALWAYS_INLINE const Item &getItem() const;
  [[nodiscard]] RQ_ALWAYS_INLINE Item &getItem();
};

template <typename ItemParam> struct MultiGenArena final {
  using Item = ItemParam;
  using Self = rq::MultiGenArena<Item>;
  using Slot = rq::Slot<Item>;
  using Handle = rq::Handle<Item>;
  using MultiHandle = rq::MultiHandle<Item>;

  rq::Arena _arena;
  Slot *_start_ptr{nullptr};
  Slot *_lub_ptr{0};

  explicit RQ_ALWAYS_INLINE
  MultiGenArena(std::size_t capacity = rq::Arena::DEFAULT_CAPACITY);

  RQ_ALWAYS_INLINE void releaseSlots(MultiHandle &slot);
  RQ_ALWAYS_INLINE MultiHandle acquireSlots(std::size_t count);
};

} // namespace rq

#include <rq/detail/multi-gen-arena.hpp>
