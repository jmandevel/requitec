#pragma once

#include <rq/multi-gen-arena.hpp>

#include <llvm/Support/ErrorHandling.h>

#include <memory>
#include <utility>

namespace rq {

template <typename ItemParam>
RQ_ALWAYS_INLINE Handle<ItemParam>::Handle(Slot &slot)
    : _slot_ptr{&slot}, _generation{slot._generation} {}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool Handle<ItemParam>::getIsEmpty() const {
  if (this->_slot_ptr == nullptr) {
    return true;
  }
  return false;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool Handle<ItemParam>::getWasRemoved() const {
  using Item = ItemParam;
  const rq::Slot<Item> &slot = rq::dereferencePtr(this->_slot_ptr);
  if (slot._generation == this->_generation) {
    return false;
  }
  return true;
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
    : _generation{slot._generation}, _first_ptr{&slot}, _count{1} {}

template <typename ItemParam>
RQ_ALWAYS_INLINE MultiHandle<ItemParam>::MultiHandle(rq::Slot<ItemParam> &first,
                                                     std::size_t count)
    : _generation{first._generation}, _first_ptr{&first}, _count{count} {
  RQ_ASSERT(count != 0, "zero count");
}

template <typename ItemParam>
RQ_ALWAYS_INLINE
MultiHandle<ItemParam>::MultiHandle(rq::Handle<ItemParam> &handle)
    : _generation{handle._generation}, _first_ptr{handle._slot_ptr}, _count{1} {

}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool MultiHandle<ItemParam>::getIsEmpty() const {
  if (this->_first_ptr != nullptr) {
    return false;
  }
  return true;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool
MultiHandle<ItemParam>::getWasRemoved() const {
  using Item = ItemParam;
  const rq::Slot<Item> &slot = rq::dereferencePtr(this->_first_ptr);
  if (slot._generation == this->_generation) {
    return false;
  }
  return true;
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
MultiHandle<ItemParam>::getHandle(std::size_t slot_i) {
  RQ_ASSERT(slot_i < this->_count, "out of range");
  return {this->_generation, this->_first_ptr + slot_i};
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::MultiHandle<ItemParam>
MultiHandle<ItemParam>::getSpan(std::size_t start_i, std::size_t count) {
  RQ_ASSERT(start_i < this->_count, "out of range");
  RQ_ASSERT(start_i + count < this->_count, "out of range");
  return {this->_generation, this->_first_ptr + start_i, count};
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
    : _generation{generation} {
  item.template emplace<ItemParam>(std::move(item));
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
  if (handle.getIsEmpty()) {
    return;
  }
  for (std::size_t slot_i = 0; slot_i < handle._count; slot_i++) {
    rq::Slot<Item> &slot = handle._first_ptr[slot_i];
    if (slot._generation != handle._generation) {
      RQ_ASSERT(slot_i == 0, "inconsistent generation");
      return;
    }
    slot._generation = 0;
  }
  rq::Slot<Item> *first_ptr = handle._first_ptr;
  rq::Slot<Item> *last_ptr = first_ptr + handle._count - 1;
  std::size_t count = handle._count;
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
  rq::Slot<Item> *after_ptr = last_ptr + 1;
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
  this->_generation++;
  RQ_ASSERT(this->_generation != 0, "generation overflow");
  std::uint64_t generation = this->_generation;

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
  if (count > space / sizeof(Slot)) {
    llvm::report_bad_alloc_error("multi-gen arena overflow");
  }
  rq::Slot<Item> *first_ptr = this->_lub_ptr;
  for (std::size_t slot_i = 0; slot_i < count; slot_i++) {
    std::construct_at(first_ptr + slot_i, generation);
  }
  this->_lub_ptr = first_ptr + count;
  return rq::MultiHandle<Item>{*first_ptr, count};
}

} // namespace rq
