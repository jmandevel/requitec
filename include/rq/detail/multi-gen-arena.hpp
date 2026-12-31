#pragma once

#include <limits>
#include <rq/multi-gen-arena.hpp>

#include <llvm/Support/ErrorHandling.h>

#include <memory>
#include <utility>

namespace rq {

template <typename ItemParam>
RQ_ALWAYS_INLINE Handle<ItemParam>::Handle(Slot &slot)
    : _generation{slot._generation}, _slot_ptr{&slot} {
  RQ_ASSERT(!slot.getIsEmpty(), "handle to empty slot");
}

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
                                                     std::size_t count)
    : _generation{first._generation}, _first_ptr{&first}, _count{count} {
  RQ_ASSERT(count != 0, "zero count");
  RQ_ASSERT(!first.getIsEmpty(), "handle to empty slot");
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
  return !this->getIsEmpty() &&
         this->_first_ptr->_generation != this->_generation;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE const ItemParam *
MultiHandle<ItemParam>::getItemPtr(std::size_t slot_i) const {
  using Item = ItemParam;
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
template <typename ValueParam>
  requires std::is_same_v<ValueParam, ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE
    typename MultiHandle<ItemParam>::template ItemSubrange<ValueParam>
    MultiHandle<ItemParam>::getItemSubrange() {
  using Iterator = ItemIterator<ValueParam>;
  if (this->getIsEmpty() || this->getWasRemoved()) {
    return {};
  }
  Slot *end = this->_first_ptr + this->_count;
  return ItemSubrange<ValueParam>(
      Iterator({this->_first_ptr, end, this->_generation}),
      Iterator({end, end, this->_generation}));
}

template <typename ItemParam>
template <typename ValueParam>
  requires std::is_same_v<ValueParam, ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE
    typename MultiHandle<ItemParam>::template ConstItemSubrange<ValueParam>
    MultiHandle<ItemParam>::getItemSubrange() const {
  using Iterator = ItemIterator<const ValueParam>;
  if (this->getIsEmpty() || this->getWasRemoved()) {
    return {};
  }
  const Slot *end = this->_first_ptr + this->_count;
  return ConstItemSubrange<ValueParam>(
      Iterator({this->_first_ptr, end, this->_generation}),
      Iterator({end, end, this->_generation}));
}

template <typename ItemParam>
template <typename... ArgNParam>
[[nodiscard]] RQ_ALWAYS_INLINE ItemParam &
MultiHandle<ItemParam>::constructItem(std::size_t slot_i,
                                      ArgNParam &&...arg_n) {
  RQ_ASSERT(slot_i < this->_count, "slot index out of range");
  Slot &slot = rq::dereferencePtrOffset(this->_first_ptr, slot_i);
  RQ_ASSERT(slot.getGeneration() == this->_generation, "stale handle");
  return slot.constructItem(std::forward<ArgNParam>(arg_n)...);
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::Handle<ItemParam>
MultiHandle<ItemParam>::getHandle(std::size_t slot_i) const {
  RQ_ASSERT(slot_i < this->_count, "slot index out of range");
  Handle result;
  result._generation = this->_generation;
  result._slot_ptr = this->_first_ptr + slot_i;
  return result;
}

template <typename ItemParam>
[[nodiscard]] RQ_ALWAYS_INLINE rq::MultiHandle<ItemParam>
MultiHandle<ItemParam>::getSpan(std::size_t start_i, std::size_t count) const {
  RQ_ASSERT(start_i <= this->_count, "span start out of range");
  RQ_ASSERT(count <= this->_count - start_i, "span count out of range");
  if (count == 0) {
    return {};
  }
  MultiHandle result = *this;
  result._first_ptr += start_i;
  result._count = count;
  return result;
}

template <typename ItemParam>
inline void AdjacentEmptySlot<ItemParam>::link(Slot **link_ptr, Slot *first_ptr,
                                               std::size_t count,
                                               Slot *next_ptr) {
  RQ_ASSERT(count != 0, "empty region has no slots");
  Self &first =
      first_ptr->_item.template construct<Self>(count, link_ptr, next_ptr);
  if (count > 1) {
    first_ptr[count - 1]._item.template construct<Self>(count);
  }
  *link_ptr = first_ptr;
  if (next_ptr != nullptr) {
    next_ptr->_item.template get<Self>()._link_ptr = &first._next_empty_ptr;
  }
}

template <typename ItemParam>
inline void AdjacentEmptySlot<ItemParam>::unlink() {
  RQ_ASSERT(this->_link_ptr != nullptr, "expected start of empty region");
  *this->_link_ptr = this->_next_empty_ptr;
  if (this->_next_empty_ptr != nullptr) {
    this->_next_empty_ptr->_item.template get<Self>()._link_ptr =
        this->_link_ptr;
  }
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
inline MultiGenArena<ItemParam>::MultiGenArena(std::size_t capacity)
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
inline void MultiGenArena<ItemParam>::releaseSlots(const MultiHandle &handle) {
  using Empty = rq::AdjacentEmptySlot<Item>;
  if (handle.getIsEmpty()) {
    return;
  }
  Slot *first_ptr = handle._first_ptr;
  std::size_t count = handle._count;
#if !defined(NDEBUG)
  if (count == 0 || handle._generation == 0) {
    RQ_UNHANDLED_ERROR("invalid slot handle");
  }
  const auto start = reinterpret_cast<std::uintptr_t>(this->_start_ptr);
  const auto end = reinterpret_cast<std::uintptr_t>(this->_lub_ptr);
  const auto address = reinterpret_cast<std::uintptr_t>(first_ptr);
  if (address < start || address >= end ||
      (address - start) % sizeof(Slot) != 0 ||
      count > (end - address) / sizeof(Slot)) {
    RQ_UNHANDLED_ERROR("slot range does not belong to this arena");
  }
  if ((first_ptr != this->_start_ptr &&
       first_ptr[-1]._generation == handle._generation) ||
      (first_ptr + count != this->_lub_ptr &&
       first_ptr[count]._generation == handle._generation)) {
    RQ_UNHANDLED_ERROR("cannot release a partial allocation");
  }
  for (std::size_t i = 0; i < count; ++i) {
    if (first_ptr[i]._generation != handle._generation) {
      RQ_UNHANDLED_ERROR("stale or inconsistent slot generation");
    }
  }
#endif
  Slot *after_ptr = first_ptr + count;
  for (Slot *slot = first_ptr; slot != after_ptr; ++slot) {
    slot->_generation = 0;
  }
  if (first_ptr != this->_start_ptr && first_ptr[-1].getIsEmpty()) {
    const std::size_t left_count =
        first_ptr[-1]._item.template get<Empty>()._count;
    first_ptr -= left_count;
    count += left_count;
    first_ptr->_item.template get<Empty>().unlink();
  }
  if (after_ptr == this->_lub_ptr) {
    this->_lub_ptr = first_ptr;
    return;
  }
  if (after_ptr->getIsEmpty()) {
    Empty &right = after_ptr->_item.template get<Empty>();
    count += right._count;
    right.unlink();
  }
  Empty::link(&this->_first_empty_ptr, first_ptr, count,
              this->_first_empty_ptr);
}

template <typename ItemParam>
inline rq::MultiHandle<ItemParam>
MultiGenArena<ItemParam>::acquireSlots(std::size_t count) {
  using Item = ItemParam;
  using Empty = rq::AdjacentEmptySlot<Item>;
  if (count == 0) {
    return rq::MultiHandle<Item>{};
  }
  RQ_ASSERT(this->_generation != std::numeric_limits<std::uint64_t>::max(),
            "generation overflow");
  const std::uint64_t generation = ++this->_generation;
  Slot *empty_ptr = this->_first_empty_ptr;
  while (empty_ptr != nullptr) {
    Empty &empty = empty_ptr->_item.template get<Empty>();
    if (empty._count < count) {
      empty_ptr = empty._next_empty_ptr;
      continue;
    }
    const std::size_t remaining = empty._count - count;
    Slot *first_ptr = empty_ptr + remaining;
    if (remaining == 0) {
      empty.unlink();
    } else {
      empty._count = remaining;
      if (remaining > 1) {
        first_ptr[-1]._item.template construct<Empty>(remaining);
      }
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
  if (count > space / sizeof(Slot)) [[unlikely]] {
    llvm::report_bad_alloc_error("arena stack overflow");
  }
  rq::Slot<Item> *first_ptr = this->_lub_ptr;
  for (std::size_t slot_i = 0; slot_i < count; slot_i++) {
    std::construct_at(first_ptr + slot_i, generation);
  }
  this->_lub_ptr = first_ptr + count;
  return rq::MultiHandle<Item>{*first_ptr, count};
}

} // namespace rq
