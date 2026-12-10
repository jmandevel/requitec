#pragma once

#include <rq/utility.hpp>

#include <cstdint>
#include <utility>

namespace rq {

template <typename ItemParam> struct Slot final {
  using Item = ItemParam;
  using Self = rq::Slot<Item>;

  std::uint64_t _generation{0};
  Item _item{};

  Slot() = default;
  explicit inline Slot(std::uint64_t generation) : _generation{generation} {}
  inline Slot(std::uint64_t generation, Item &&item)
      : _generation{generation}, _item{std::move(item)} {}

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Item &getItem() const {
    return this->_item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Item &getItem() { return this->_item; }
};

template <typename ItemParam> struct Handle final {
  using Item = ItemParam;
  using Self = rq::Handle<Item>;
  using Slot = rq::Slot<Item>;

  std::uint64_t _generation{0};
  Slot *_slot_ptr{nullptr};

  Handle() = default;
  explicit RQ_ALWAYS_INLINE Handle(Slot &slot)
      : _generation{slot._generation}, _slot_ptr{&slot} {}

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const {
    if (this->_slot_ptr != nullptr) {
      return false;
    }
    return false;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation == this->_generation) {
      return false;
    }
    return true;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const Item *getItemPtr() const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr() {
    Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }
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
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &slot)
      : _generation{slot._generation}, _first_ptr{&slot}, _count{1} {}
  explicit RQ_ALWAYS_INLINE MultiHandle(Slot &first, std::size_t count)
      : _generation{first._generation}, _first_ptr{&first}, _count{count} {}
  RQ_ALWAYS_INLINE MultiHandle(Handle& handle) : _generation{handle._generation}, _first_ptr{handle._slot_ptr}, _count{1} {}


  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const {
    if (this->_first_ptr != nullptr) {
      return false;
    }
    return true;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation == this->_generation) {
      return false;
    }
    return true;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const Item *getItemPtr() const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE Item *getItemPtr() {
    Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const Item *
  getItemPtr(std::size_t index) const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (index >= this->_count) {
      return nullptr;
    }
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE Item *
  getItemPtr(std::size_t index) {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (index >= this->_count) {
      return nullptr;
    }
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }
};

template<typename ItemParam>
struct MultiGenArena final {
	using Item = ItemParam;
	using Self = rq::MultiGenArena<Item>;
	using Slot = rq::Slot<Item>;
	using Handle = rq::Handle<Item>;
	using MultiHandle = rq::MultiHandle<Item>;

	rq::Arena _arena;
  Slot* _start_ptr{nullptr};
  Slot* _lub_ptr{0};

	explicit RQ_ALWAYS_INLINE MultiGenArena(std::size_t capacity = rq::Arena::DEFAULT_CAPACITY) 
		: _arena(capacity) {
      // TODO use std::align to determine start ptr
      // TODO set lub_ptr to start_ptr
    }

  void RQ_ALWAYS_INLINE void releaseSlots(MultiSlot& slot);
  void RQ_ALWAYS_INLINE MultiSlot& acquireSlots(std::size_t count);
};
} // namespace rq
