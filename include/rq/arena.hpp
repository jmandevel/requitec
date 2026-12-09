#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <new>

#include <llvm/Support/ErrorHandling.h>

#if defined(__linux__) || defined(__APPLE__)
#include <sys/mman.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#error "platform not supported"
#endif

namespace rq {

struct Arena final {
  using Self = rq::Arena;

  void *_mapping{nullptr};
  std::size_t _mapping_bytes{0};
  std::byte *_data{nullptr};

  Arena(std::size_t data_bytes, std::size_t alignment) {
    if (!data_bytes) {
      return;
    }
    if (!alignment) {
      return;
    }
    if ((alignment & (alignment - 1)) != 0) {
      return;
    }
    const std::size_t padding = alignment - 1;
    if (data_bytes > (std::numeric_limits<std::size_t>::max)() - padding)
      return;
    this->_mapping_bytes = data_bytes + padding;
#if defined(__linux__) || defined(__APPLE__)
    this->_mapping =
        ::mmap(nullptr, this->_mapping_bytes, PROT_READ | PROT_WRITE,
               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (this->_mapping == MAP_FAILED) {
#elif defined(_WIN32)
    this->_mapping = ::VirtualAlloc(nullptr, this->_mapping_bytes,
                                    MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!this->_mapping) {
#endif
      llvm::report_bad_alloc_error("failed to allocate arena");
    }
    void *start = this->_mapping;
    std::size_t space = this->_mapping_bytes;
    std::align(alignment, data_bytes, start, space);
    this->_data = ::new (start) std::byte[data_bytes];
  }

  Arena(const Self &) = delete;
  Self &operator=(const Self &) = delete;

  ~Arena() {
    if (!this->_data) {
      return;
    }
#if defined(__linux__) || defined(__APPLE__)
    ::munmap(this->_mapping, this->_mapping_bytes);
#elif defined(_WIN32)
    ::VirtualFree(this->_mapping, 0, MEM_RELEASE);
#endif
  }

  [[nodiscard]] std::byte *getData() { return this->_data; }
};

} // namespace rq