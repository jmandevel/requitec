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

}
