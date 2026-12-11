#pragma once

#include <rq/utility.hpp>

#include <cstddef>

namespace rq {

struct Arena final {
  using Self = rq::Arena;

  static constexpr std::size_t DEFAULT_CAPACITY = 2ULL * 1024 * 1024 * 1024;

  std::size_t _capacity{0};
  void *_start_ptr{nullptr};

  explicit Arena(std::size_t capacity = Self::DEFAULT_CAPACITY);

  Arena(const Self &) = delete;
  Self &operator=(const Self &) = delete;
  ~Arena() noexcept;

  [[nodiscard]] RQ_ALWAYS_INLINE std::size_t getCapacity() const {
    return this->_capacity;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const void *getStartPtr() const {
    return this->_start_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE void *getStartPtr() {
    return this->_start_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const void *getEndPtr() const {
    return reinterpret_cast<std::byte *>(this->_start_ptr) + this->_capacity;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE void *getEndPtr() {
    return reinterpret_cast<std::byte *>(this->_start_ptr) + this->_capacity;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE bool getIsInArena(void *ptr) const {
    if (reinterpret_cast<std::byte *>(ptr) <
        reinterpret_cast<const std::byte *>(this->getStartPtr())) {
      return false;
    }
    if (reinterpret_cast<std::byte *>(ptr) >
        reinterpret_cast<const std::byte *>(this->getEndPtr())) {
      return false;
    }
    return true;
  }

  void discardPages(void *start_ptr, std::size_t size);
};

} // namespace rq
