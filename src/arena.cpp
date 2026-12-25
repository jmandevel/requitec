#include <rq/arena.hpp>

#include <llvm/Support/ErrorHandling.h>

#if defined(__linux__) || defined(__APPLE__)
#include <sys/mman.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#error "platform not supported"
#endif

namespace rq {

Arena::Arena(std::size_t capacity) {
  if (capacity == 0) {
    return;
  }
  if (capacity > std::numeric_limits<std::size_t>::max())
    return;
  this->_capacity = capacity;
#if defined(__linux__) || defined(__APPLE__)
  this->_start_ptr = ::mmap(nullptr, capacity, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (this->_start_ptr == MAP_FAILED) {
#elif defined(_WIN32)
  this->_start_ptr = ::VirtualAlloc(nullptr, capacity, MEM_RESERVE | MEM_COMMIT,
                                    PAGE_READWRITE);
  if (!this->_start_ptr) {
#endif
    llvm::report_bad_alloc_error("failed to allocate arena");
  }
}

Arena::~Arena() noexcept {
  if (this->_start_ptr == nullptr) {
    return;
  }
#if defined(__linux__) || defined(__APPLE__)
  ::munmap(this->_start_ptr, this->_capacity);
#elif defined(_WIN32)
  ::VirtualFree(this->_start_ptr, 0, MEM_RELEASE);
#endif
}

void Arena::discardPages(void *start_ptr, std::size_t size) {
  if (size == 0) {
    return;
  }
  RQ_ASSERT(start_ptr >= this->getStartPtr() && start_ptr <= this->getEndPtr(),
            "start out of range");
  RQ_ASSERT(size <= static_cast<std::size_t>(
                        reinterpret_cast<std::byte *>(this->getEndPtr()) -
                        reinterpret_cast<std::byte *>(start_ptr)),
            "end out of range");
#if defined(__linux__) || defined(__APPLE__)
  int result = madvise(start_ptr, size, MADV_DONTNEED);
  bool success = result == 0;
#elif defined(_WIN32)
  int result = ::DiscardVirtualMemory(start_ptr, size);
  bool success = result == ERROR_SUCCESS;
#endif
  RQ_ASSERT(success, "failed to discard memory pages");
}

} // namespace rq
