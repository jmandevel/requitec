#pragma once

#include <limits>
#include <rq/multi-gen-arena.hpp>

#include <llvm/Support/ErrorHandling.h>

#include <memory>
#include <utility>

namespace rq {

template <typename ItemParam>
RQ_ALWAYS_INLINE Handle<ItemParam>::Handle(Slot &slot)
    : _generation{slot._generation},
      _slot_ptr{slot.getIsEmpty() ? nullptr : &slot} {}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool Handle<ItemParam>::getIsEmpty() const {
  return this->_slot_ptr == nullptr;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool Handle<ItemParam>::getWasRemoved() const {
  return !this->getIsEmpty() &&
         this->_slot_ptr->_generation != this->_generation;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE const ItemParam *
Handle<ItemParam>::getItemPtr() const {
  using Item = ItemParam;
  if (this->_slot_ptr == nullptr) {
    return nullptr;
  }
  const rq::Slot<Item> &slot = rq::dereferencePtr(this->_slot_ptr);
  if (slot._generation != this->_generation) {
    return nullptr;
  }
  return &slot.getItem();
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE ItemParam *Handle<ItemParam>::getItemPtr() {
  using Item = ItemParam;
  if (this->_slot_ptr == nullptr) {
    return nullptr;
  }
  rq::Slot<Item> &slot = rq::dereferencePtr(this->_slot_ptr);
  if (slot._generation != this->_generation) {
    return nullptr;
  }
  return &slot.getItem();
}

template <typename ItemParam>
RQ_ALWAYS_INLINE MultiHandle<ItemParam>::MultiHandle(rq::Slot<ItemParam> &slot)
    : MultiHandle(slot, 1) {}

template <typename ItemParam>
RQ_ALWAYS_INLINE MultiHandle<ItemParam>::MultiHandle(rq::Slot<ItemParam> &first,
                                                     std::size_t count) {
  if (count != 0 && !first.getIsEmpty()) {
    this->_generation = first._generation;
    this->_first_ptr = &first;
    this->_count = count;
  }
}

template <typename ItemParam>
RQ_ALWAYS_INLINE
MultiHandle<ItemParam>::MultiHandle(const rq::Handle<ItemParam> &handle)
    : _generation{handle._generation}, _first_ptr{handle._slot_ptr},
      _count{static_cast<std::size_t>(!handle.getIsEmpty())} {}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool MultiHandle<ItemParam>::getIsEmpty() const {
  return this->_first_ptr == nullptr;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool
MultiHandle<ItemParam>::getWasRemoved() const {
  // Whole-allocation release invalidates all slots of a generation together.
  return !this->getIsEmpty() &&
         this->_first_ptr->_generation != this->_generation;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE const ItemParam *
MultiHandle<ItemParam>::getItemPtr(std::size_t slot_i) const {
  using Item = ItemParam;
  if (this->_first_ptr == nullptr) {
    return nullptr;
  }
  if (slot_i >= this->_count) {
    return nullptr;
  }
  const rq::Slot<Item> &slot =
      rq::dereferencePtrOffset(this->_first_ptr, slot_i);
  if (slot._generation != this->_generation) {
    return nullptr;
  }
  return &slot.getItem();
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE ItemParam *
MultiHandle<ItemParam>::getItemPtr(std::size_t slot_i) {
  using Item = ItemParam;
  if (this->_first_ptr == nullptr) {
    return nullptr;
  }
  if (slot_i >= this->_count) {
    return nullptr;
  }
  rq::Slot<Item> &slot = rq::dereferencePtrOffset(this->_first_ptr, slot_i);
  if (slot._generation != this->_generation) {
    return nullptr;
  }
  return &slot.getItem();
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE std::size_t
MultiHandle<ItemParam>::getCount() const {
  return this->_count;
}

template <typename ItemParam>
template <typename... ArgNParam>
[[nodiscard]] RQ_ALWAYS_INLINE ItemParam *
MultiHandle<ItemParam>::constructItem(std::size_t slot_i,
                                      ArgNParam &&...arg_n) {
  if (this->getIsEmpty() || slot_i >= this->_count) {
    return nullptr;
  }
  Slot &slot = rq::dereferencePtrOffset(this->_first_ptr, slot_i);
  if (slot.getGeneration() != this->_generation) {
    return nullptr;
  }
  return &slot.constructItem(std::forward<ArgNParam>(arg_n)...);
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::Handle<ItemParam>
MultiHandle<ItemParam>::getHandle(std::size_t slot_i) const {
  if (slot_i >= this->_count) {
    return {};
  }
  Handle result;
  result._generation = this->_generation;
  result._slot_ptr = this->_first_ptr + slot_i;
  return result;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::MultiHandle<ItemParam>
MultiHandle<ItemParam>::getSpan(std::size_t start_i, std::size_t count) const {
  if (count == 0 || start_i > this->_count || count > this->_count - start_i) {
    return {};
  }
  MultiHandle result = *this;
  result._first_ptr += start_i;
  result._count = count;
  return result;
}

template <typename ItemParam>
inline AdjacentEmptySlot<ItemParam>::AdjacentEmptySlot(std::size_t count,
                                                       Slot *other_end_ptr,
                                                       Slot *next_empty_ptr,
                                                       bool is_end)
    : _count{count}, _next_empty_ptr{next_empty_ptr} {
  this->_other_end.setPtr(other_end_ptr);
  this->_other_end.addFlags(is_end);
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::Slot<ItemParam> *
AdjacentEmptySlot<ItemParam>::getOtherEndPtr() const {
  return static_cast<Slot *>(this->_other_end.getPtr());
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool
AdjacentEmptySlot<ItemParam>::getIsEnd() const {
  return this->_other_end.getFlags();
}

template <typename ItemParam>
RQ_ALWAYS_INLINE Slot<ItemParam>::Slot(std::uint64_t generation)
    : _generation{generation} {}

template <typename ItemParam>
RQ_ALWAYS_INLINE Slot<ItemParam>::Slot(std::uint64_t generation,
                                       ItemParam &&item)
  requires std::is_move_constructible_v<ItemParam>
    : _generation{generation} {
  this->constructItem(std::move(item));
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool Slot<ItemParam>::getIsEmpty() const {
  if (this->_generation != 0) {
    return false;
  }
  return true;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE const ItemParam &
Slot<ItemParam>::getItem() const {
  return this->_item.template get<ItemParam>();
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE ItemParam &Slot<ItemParam>::getItem() {
  return this->_item.template get<ItemParam>();
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE std::uint64_t
Slot<ItemParam>::getGeneration() const {
  return this->_generation;
}

template <typename ItemParam>
template <typename... ArgNParam>
RQ_ALWAYS_INLINE ItemParam &
Slot<ItemParam>::constructItem(ArgNParam &&...arg_n) {
  return this->_item.template construct<ItemParam>(
      std::forward<ArgNParam>(arg_n)...);
}

template <typename ItemParam>
RQ_ALWAYS_INLINE MultiGenArena<ItemParam>::MultiGenArena(std::size_t capacity)
    : _arena{capacity} {
  void *storage_ptr = this->_arena.getStartPtr();
  std::size_t space = this->_arena.getCapacity();
  if (space < sizeof(Slot)) {
    return;
  }
  void *start_ptr = std::align(alignof(Slot), sizeof(Slot), storage_ptr, space);
  this->_start_ptr = static_cast<Slot *>(start_ptr);
  this->_lub_ptr = this->_start_ptr;
}

template <typename ItemParam>
RQ_ALWAYS_INLINE void MultiGenArena<ItemParam>::releaseSlots(
    const rq::MultiHandle<ItemParam> &handle) {
  using Item = ItemParam;
  using Empty = rq::AdjacentEmptySlot<Item>;
  if (handle.getIsEmpty() || handle._count == 0 || handle._generation == 0) {
    return;
  }
  const auto start = reinterpret_cast<std::uintptr_t>(this->_start_ptr);
  const auto end = reinterpret_cast<std::uintptr_t>(this->_lub_ptr);
  const auto address = reinterpret_cast<std::uintptr_t>(handle._first_ptr);
  if (address < start || address >= end ||
      (address - start) % sizeof(Slot) != 0 ||
      handle._count > (end - address) / sizeof(Slot)) {
    return;
  }
  Slot *first_ptr = handle._first_ptr;
  std::size_t count = handle._count;
  Slot *after_ptr = first_ptr + count;
  if ((first_ptr != this->_start_ptr &&
       first_ptr[-1]._generation == handle._generation) ||
      (after_ptr != this->_lub_ptr &&
       after_ptr->_generation == handle._generation)) {
    return;
  }
  for (Slot *slot = first_ptr; slot != after_ptr; ++slot) {
    if (slot->_generation != handle._generation) {
      return;
    }
  }
  for (Slot *slot = first_ptr; slot != after_ptr; ++slot) {
    slot->_generation = 0;
  }
  Slot *last_ptr = after_ptr - 1;
  rq::Slot<Item> *left_first_ptr = nullptr;
  rq::Slot<Item> *right_first_ptr = nullptr;
  if (first_ptr != this->_start_ptr) {
    rq::Slot<Item> &before = rq::dereferencePtr(first_ptr - 1);
    if (before.getIsEmpty()) {
      Empty &before_adjacent = before._item.template get<Empty>();
      RQ_ASSERT(before_adjacent.getIsEnd() || before_adjacent._count == 1,
                "expected end of empty region");
      left_first_ptr = before_adjacent.getOtherEndPtr();
      first_ptr = left_first_ptr;
      count += before_adjacent._count;
    }
  }
  if (after_ptr != this->_lub_ptr) {
    rq::Slot<Item> &after = rq::dereferencePtr(after_ptr);
    if (after.getIsEmpty()) {
      Empty &after_adjacent = after._item.template get<Empty>();
      RQ_ASSERT(!after_adjacent.getIsEnd(), "expected start of empty region");
      right_first_ptr = after_ptr;
      last_ptr = after_adjacent.getOtherEndPtr();
      count += after_adjacent._count;
    }
  }
  rq::Slot<Item> **empty_link_ptr = &this->_first_empty_ptr;
  while (left_first_ptr != nullptr || right_first_ptr != nullptr) {
    rq::Slot<Item> *empty_ptr = *empty_link_ptr;
    Empty &empty = empty_ptr->_item.template get<Empty>();
    if (empty_ptr == left_first_ptr) {
      left_first_ptr = nullptr;
      *empty_link_ptr = empty._next_empty_ptr;
    } else if (empty_ptr == right_first_ptr) {
      right_first_ptr = nullptr;
      *empty_link_ptr = empty._next_empty_ptr;
    } else {
      empty_link_ptr = &empty._next_empty_ptr;
    }
  }
  first_ptr->_item.template construct<Empty>(count, last_ptr,
                                             this->_first_empty_ptr, false);
  if (last_ptr != first_ptr) {
    last_ptr->_item.template construct<Empty>(count, first_ptr, nullptr, true);
  }
  this->_first_empty_ptr = first_ptr;
}

template <typename ItemParam>
RQ_ALWAYS_INLINE rq::MultiHandle<ItemParam>
MultiGenArena<ItemParam>::acquireSlots(std::size_t count) {
  using Item = ItemParam;
  using Empty = rq::AdjacentEmptySlot<Item>;
  if (count == 0) {
    return rq::MultiHandle<Item>{};
  }
  RQ_ASSERT(this->_generation != std::numeric_limits<std::uint64_t>::max(),
            "generation overflow");
  const std::uint64_t generation = ++this->_generation;

  rq::Slot<Item> **empty_link_ptr = &this->_first_empty_ptr;
  while (*empty_link_ptr != nullptr) {
    rq::Slot<Item> *first_ptr = *empty_link_ptr;
    Empty &empty = first_ptr->_item.template get<Empty>();
    RQ_ASSERT(!empty.getIsEnd(), "expected start of empty region");
    if (empty._count < count) {
      empty_link_ptr = &empty._next_empty_ptr;
      continue;
    }
    rq::Slot<Item> *next_empty_ptr = empty._next_empty_ptr;
    std::size_t remaining_count = empty._count - count;
    if (remaining_count == 0) {
      *empty_link_ptr = next_empty_ptr;
    } else {
      rq::Slot<Item> *remaining_ptr = first_ptr + count;
      rq::Slot<Item> *last_ptr = empty.getOtherEndPtr();
      remaining_ptr->_item.template construct<Empty>(remaining_count, last_ptr,
                                                     next_empty_ptr, false);
      if (last_ptr != remaining_ptr) {
        last_ptr->_item.template construct<Empty>(remaining_count,
                                                  remaining_ptr, nullptr, true);
      }
      *empty_link_ptr = remaining_ptr;
    }
    for (std::size_t slot_i = 0; slot_i < count; slot_i++) {
      first_ptr[slot_i]._generation = generation;
    }
    return rq::MultiHandle<Item>{*first_ptr, count};
  }

  std::size_t space = 0;
  if (this->_lub_ptr != nullptr) {
    const std::byte *end_ptr =
        static_cast<const std::byte *>(this->_arena.getEndPtr());
    const std::byte *lub_ptr =
        reinterpret_cast<const std::byte *>(this->_lub_ptr);
    space = static_cast<std::size_t>(end_ptr - lub_ptr);
  }
  RQ_ASSERT(count > space / sizeof(Slot), "arena stack overflow");
  rq::Slot<Item> *first_ptr = this->_lub_ptr;
  for (std::size_t slot_i = 0; slot_i < count; slot_i++) {
    std::construct_at(first_ptr + slot_i, generation);
  }
  this->_lub_ptr = first_ptr + count;
  return rq::MultiHandle<Item>{*first_ptr, count};
}

} // namespace rq
