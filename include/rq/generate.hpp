#pragma once

#include <rq/utility.hpp>

namespace rq {

struct Context;

struct Generator final {
  using Self = rq::Generator;

  rq::Context &_context;

  explicit RQ_ALWAYS_INLINE Generator(rq::Context &context)
      : _context{context} {}
  Generator(const Self &) = delete;
  Generator(Self &&) = delete;
  ~Generator() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Context &getContext() const {
    return this->_context;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Context &getContext() {
    return this->_context;
  }

  [[nodiscard]] bool generateSourceModule();
};

} // namespace rq
