#pragma once

#include <rq/utility.hpp>

#include <cstddef>
#include <limits>
#include <memory>
#include <new>

namespace rq {

struct Arena final {
  using Self = rq::Arena;

  static constexpr std::size_t DEFAULT_CAPACITY = 2ULL * 1024 * 1024 * 1024;

  std::size_t _capacity{0};
  std::byte *_start_ptr{nullptr};

  explicit Arena(std::size_t capacity = Self::DEFAULT_CAPACITY);

  Arena(const Self &) = delete;
  Self &operator=(const Self &) = delete;
  ~Arena() noexcept;

  [[nodiscard]] RQ_ALWAYS_INLINE std::size_t getCapacity() const {
    return this->_capacity;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE std::byte *getStartPtr() {
    return this->_start_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE std::byte *getEndPtr() {
    return this->_start_ptr + this->_capacity;
  }

  void discardPages(std::byte *start_ptr, std::size_t size);
};

} // namespace rq
