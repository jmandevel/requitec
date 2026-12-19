#pragma once

#include "rq/utility.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace rq {

template <typename AlternativeAParam, typename... AlternativeNParam>
struct ManualLifetime final {
  using AlternativeA = AlternativeAParam;
  using Self = ManualLifetime<AlternativeA, AlternativeNParam...>;

  using DefaultAlternative =
      std::conditional_t<sizeof...(AlternativeNParam) == 0, AlternativeA, void>;
  template <typename AlternativeParam>
  static constexpr bool allowed =
      std::is_same_v<AlternativeParam, AlternativeA> ||
      (std::is_same_v<AlternativeParam, AlternativeNParam> || ...);
  static constexpr std::size_t storage_size =
      std::max({sizeof(AlternativeA), sizeof(AlternativeNParam)...});

  alignas(AlternativeA) alignas(
      AlternativeNParam...) std::array<std::byte, storage_size> _storage;

  ManualLifetime() = default;
  template <typename AlternativeParam, typename... ArgNParam>
  explicit RQ_ALWAYS_INLINE
  ManualLifetime(std::in_place_type_t<AlternativeParam>, ArgNParam &&...arg_n) {
    this->construct<AlternativeParam>(std::forward<ArgNParam>(arg_n)...);
  }
  ManualLifetime(const Self &) = delete;
  ManualLifetime(Self &&) = delete;
  ~ManualLifetime() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  template <typename AlternativeParam = DefaultAlternative,
            typename... ArgNParam>
  [[nodiscard]] static RQ_ALWAYS_INLINE Self make(ArgNParam &&...arg_n) {
    return Self(std::in_place_type<AlternativeParam>,
                std::forward<ArgNParam>(arg_n)...);
  }

  template <typename AlternativeParam = DefaultAlternative>
  [[nodiscard]] constexpr AlternativeParam &get() noexcept {
    static_assert(allowed<AlternativeParam>, "not valid alternative");
    return *std::launder(
        reinterpret_cast<AlternativeParam *>(this->_storage.data()));
  }

  template <typename AlternativeParam = DefaultAlternative>
  [[nodiscard]] constexpr const AlternativeParam &get() const noexcept {
    static_assert(allowed<AlternativeParam>, "not valid alternative");
    return *std::launder(
        reinterpret_cast<const AlternativeParam *>(this->_storage.data()));
  }

  template <typename AlternativeParam = DefaultAlternative,
            typename... ArgNParam>
  constexpr AlternativeParam &construct(ArgNParam &&...arg_n) {
    static_assert(allowed<AlternativeParam>, "not valid alternative");
    return *std::construct_at(
        reinterpret_cast<AlternativeParam *>(this->_storage.data()),
        std::forward<ArgNParam>(arg_n)...);
  }

  template <typename AlternativeParam = DefaultAlternative>
  constexpr void destroy() {
    static_assert(allowed<AlternativeParam>, "not valid alternative");
    std::destroy_at(std::addressof(get<AlternativeParam>()));
  }
};

} // namespace rq
