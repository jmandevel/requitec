#pragma once

#include <rq/utility.hpp>

#include <cstdint>
#include <utility>

namespace rq {

template <typename ItemParam> struct GenSlot final {
  using Item = ItemParam;
  using Self = rq::GenSlot<Item>;

  std::uint64_t _generation{0};
  Item _item{};

  GenSlot() = default;
  explicit inline GenSlot(std::uint64_t generation) : _generation{generation} {}
  inline GenSlot(std::uint64_t generation, Item &&item)
      : _generation{generation}, _item{std::move(item)} {}

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Item &getItem() const {
    return this->_item;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Item &getItem() { return this->_item; }
};

template <typename ItemParam> struct GenHandle final {
  using Item = ItemParam;
  using Self = rq::GenHandle<Item>;
  using Slot = rq::GenSlot<Item>;

  std::uint64_t _generation{0};
  Slot *_slot_ptr{nullptr};

  GenHandle() = default;
  explicit inline GenHandle(Slot &slot)
      : _generation{slot._generation}, _slot_ptr{&slot} {}

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsEmpty() const {
    if (this->_slot_ptr == nullptr) {
      return true;
    }
    return false;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getWasRemoved() const {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return true;
    }
    return false;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const Item *getItemPtr() {
    const Slot &slot = rq::dereferencePtr(this->_slot_ptr);
    if (slot._generation != this->_generation) {
      return nullptr;
    }
    return &slot._item;
  }
};
