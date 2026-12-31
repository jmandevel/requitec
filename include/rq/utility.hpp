#pragma once

#include <llvm/ADT/PointerIntPair.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/ErrorHandling.h>

#include <cstdint>
#include <format>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>

namespace rq {

struct AssertException final : public std::logic_error {
  AssertException(
      std::string_view snippet, std::string_view reason,
      std::source_location source_location = std::source_location::current())
      : std::logic_error(std::format("{} in \"{}\" at: {}:{}\n\t\"{}\"", reason,
                                     source_location.function_name(),
                                     source_location.file_name(),
                                     source_location.line(), snippet)) {}

  using std::logic_error::what;
};

#if defined(_MSC_VER) && defined(NDEBUG)
#define RQ_ALWAYS_INLINE inline __forceinline
#elif (defined(__GNUC__) || defined(__clang__)) && defined(NDEBUG)
#define RQ_ALWAYS_INLINE inline __attribute__((always_inline))
#else
#define RQ_ALWAYS_INLINE inline
#endif

#if !defined(NDEBUG)
#if defined(__clang__)
#define RQ_ASSERT_DIAGNOSTIC_PUSH                                              \
  _Pragma("clang diagnostic push")                                             \
      _Pragma("clang diagnostic ignored \"-Wexceptions\"")
#define RQ_ASSERT_DIAGNOSTIC_POP _Pragma("clang diagnostic pop")
#else
#define RQ_ASSERT_DIAGNOSTIC_PUSH
#define RQ_ASSERT_DIAGNOSTIC_POP
#endif
#define RQ_ASSERT(condition, reason)                                           \
  if (!(condition)) {                                                          \
    RQ_ASSERT_DIAGNOSTIC_PUSH                                                  \
    throw rq::AssertException(#condition, reason);                             \
    RQ_ASSERT_DIAGNOSTIC_POP                                                   \
  }
#define RQ_ASSERT_LOCATION(condition, reason, location)                        \
  if (!(condition)) {                                                          \
    throw rq::AssertException(#condition, reason, location);                   \
  }
#else
#define RQ_ASSERT(condition, reason)                                           \
  ((void)sizeof(condition), (void)sizeof(reason))
#define RQ_ASSERT_LOCATION(condition, reason, location)                        \
  ((void)sizeof(condition), (void)sizeof(reason), (void)sizeof(location))
#endif

#if !defined(NDEBUG)
#define RQ_UNREACHABLE()                                                       \
  throw rq::AssertException("RQ_UNREACHABLE()", "unreachable code detected");
#else
#define RQ_UNREACHABLE() llvm_unreachable("unreachable code detected")
#endif

#if !defined(NDEBUG)
#define RQ_UNHANDLED_ERROR(reason)                                             \
  throw rq::AssertException("RQ_UNHANDLED_ERROR(\"" #reason "\")", #reason);
#else
#define RQ_UNHANDLED_ERROR(reason) llvm_unreachable(reason)
#endif

#if !defined(NDEBUG)
#define RQ_TODO_IMPLEMENTATION()                                               \
  throw rq::AssertException("RQ_TODO_IMPLEMENTATION()", "not implemented "     \
                                                        "yet");
#else
#define RQ_TODO_IMPLEMENTATION() llvm_unreachable("not implemented yet")
#endif

struct IgnoreNullptr final {
  template <typename TypeParam>
    requires(std::is_pointer_v<TypeParam> || std::is_null_pointer_v<TypeParam>)
  constexpr RQ_ALWAYS_INLINE const IgnoreNullptr &
  operator=(TypeParam ptr) const {
    RQ_ASSERT(ptr == nullptr, "expected nullptr");
    return *this;
  }
};

inline constexpr rq::IgnoreNullptr ignore_nullptr{};

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE TypeParam &dereferencePtr(
    TypeParam *ptr,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(ptr != nullptr, "nullptr dereference", source_location);
  return *ptr;
}

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE const TypeParam &dereferencePtr(
    const TypeParam *ptr,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(ptr != nullptr, "nullptr dereference", source_location);
  return *ptr;
}

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE TypeParam &dereferencePtrOffset(
    TypeParam *ptr, std::size_t offset,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(ptr != nullptr, "nullptr dereference", source_location);
  return ptr[offset];
}

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE const TypeParam &dereferencePtr(
    const TypeParam *ptr, std::size_t offset,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(ptr != nullptr, "nullptr dereference", source_location);
  return ptr[offset];
}

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE TypeParam &dereferenceUptr(
    std::unique_ptr<TypeParam> &uptr,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(uptr != nullptr, "nullptr dereference", source_location);
  return *uptr;
}

template <typename TypeParam>
[[nodiscard]] RQ_ALWAYS_INLINE const TypeParam &dereferenceUptr(
    const std::unique_ptr<TypeParam> &uptr,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(uptr != nullptr, "nullptr dereference", source_location);
  return *uptr;
}

template <typename DestParam, typename SrcParam>
RQ_ALWAYS_INLINE void assignSingleValue(
    DestParam *&dest_ptr, SrcParam *src_ptr,
    std::source_location source_location = std::source_location::current()) {
  RQ_ASSERT_LOCATION(dest_ptr == nullptr, "single value reassignment",
                     source_location);
  dest_ptr = src_ptr;
}

template <typename DestParam, typename SrcParam>
RQ_ALWAYS_INLINE DestParam &replaceValue(
    DestParam *&dest_ptr, SrcParam *src_ptr,
    std::source_location source_location = std::source_location::current()) {
  DestParam &old = rq::dereferencePtr(dest_ptr, source_location);
  dest_ptr = src_ptr;
  return old;
}

template <typename DestParam, typename SrcParam>
RQ_ALWAYS_INLINE DestParam *replaceValuePtr(DestParam *&dest_ptr,
                                            SrcParam *src_ptr) {
  DestParam *old_ptr = dest_ptr;
  dest_ptr = src_ptr;
  return old_ptr;
}

template <typename TypeParam>
RQ_ALWAYS_INLINE TypeParam &popValue(
    TypeParam *&src_ptr,
    std::source_location source_location = std::source_location::current()) {
  TypeParam *temp_ptr = src_ptr;
  src_ptr = nullptr;
  return rq::dereferencePtr(temp_ptr, source_location);
}

template <typename TypeParam>
RQ_ALWAYS_INLINE TypeParam *popValuePtr(TypeParam *&src_ptr) {
  TypeParam *temp_ptr = src_ptr;
  src_ptr = nullptr;
  return temp_ptr;
}

template <typename FlagsParam> struct is_flags final : std::false_type {};

template <typename FlagsParam>
constexpr bool is_flags_v = rq::is_flags<FlagsParam>::value;

template <typename FlagsParam>
concept flags = rq::is_flags<FlagsParam>::value;

#define RQ_DEFINE_FLAGS(FLAGS)                                                 \
  template <> struct is_flags<typename FLAGS> final : std::true_type {}

template <typename FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr std::underlying_type_t<FlagsParam>
getUnderlyingValue(FlagsParam flags) {
  return static_cast<std::underlying_type_t<FlagsParam>>(flags);
}

[[nodiscard]] RQ_ALWAYS_INLINE constexpr std::uint64_t
getBit(std::uint64_t bit_i) {
  return (static_cast<std::uint64_t>(1) << bit_i);
}

[[nodiscard]] RQ_ALWAYS_INLINE constexpr std::uint64_t
getBits(unsigned bit_i, std::uint64_t value) {
  RQ_ASSERT(bit_i < 64 && value <= (UINT64_MAX >> bit_i), "bits out of range");
  return value << bit_i;
}

[[nodiscard]] RQ_ALWAYS_INLINE constexpr std::uint64_t
getBitMask(unsigned bit_i, unsigned count) {
  RQ_ASSERT(bit_i < 64 && count <= 64 - bit_i, "bit mask out of range");
  if (count == 64) {
    return UINT64_MAX;
  }
  return rq::getBits(bit_i, rq::getBit(count) - 1);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator|(FlagsParam lhs,
                                                              FlagsParam rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) |
                                 rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator|(FlagsParam lhs, std::underlying_type_t<FlagsParam> rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) | rhs);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator|(std::underlying_type_t<FlagsParam> lhs, FlagsParam rhs) {
  return static_cast<FlagsParam>(lhs | rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator&(FlagsParam lhs,
                                                              FlagsParam rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) &
                                 rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator&(FlagsParam lhs, std::underlying_type_t<FlagsParam> rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) & rhs);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator&(std::underlying_type_t<FlagsParam> lhs, FlagsParam rhs) {
  return static_cast<FlagsParam>(lhs & rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator^(FlagsParam lhs,
                                                              FlagsParam rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) ^
                                 rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator^(FlagsParam lhs, std::underlying_type_t<FlagsParam> rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) ^ rhs);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator^(std::underlying_type_t<FlagsParam> lhs, FlagsParam rhs) {
  return static_cast<FlagsParam>(lhs ^ rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
RQ_ALWAYS_INLINE constexpr FlagsParam &operator|=(FlagsParam &lhs,
                                                  FlagsParam rhs) {
  lhs = static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) |
                                rq::getUnderlyingValue(rhs));
  return lhs;
}

template <rq::flags FlagsParam>
RQ_ALWAYS_INLINE constexpr FlagsParam &operator&=(FlagsParam &lhs,
                                                  FlagsParam rhs) {
  lhs = static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) &
                                rq::getUnderlyingValue(rhs));
  return lhs;
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator<<(FlagsParam lhs,
                                                               FlagsParam rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs)
                                 << rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator<<(FlagsParam lhs, std::underlying_type_t<FlagsParam> rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) << rhs);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator<<(std::underlying_type_t<FlagsParam> lhs, FlagsParam rhs) {
  return static_cast<FlagsParam>(lhs << rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator>>(FlagsParam lhs,
                                                               FlagsParam rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) >>
                                 rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator>>(FlagsParam lhs, std::underlying_type_t<FlagsParam> rhs) {
  return static_cast<FlagsParam>(rq::getUnderlyingValue(lhs) >> rhs);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
operator>>(std::underlying_type_t<FlagsParam> lhs, FlagsParam rhs) {
  return static_cast<FlagsParam>(lhs >> rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam operator~(FlagsParam rhs) {
  return static_cast<FlagsParam>(~rq::getUnderlyingValue(rhs));
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool getHasAll(FlagsParam flags,
                                                        FlagsParam has) {
  return (flags & has) == has;
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool
getHasAllAndNone(FlagsParam flags, FlagsParam has, FlagsParam not_has) {
  return rq::getHasAll(flags, has) && (flags & not_has) == FlagsParam{};
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool getHasSome(FlagsParam flags,
                                                         FlagsParam has) {
  return (flags & has) != static_cast<FlagsParam>(0);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool getHasNone(FlagsParam flags,
                                                         FlagsParam has) {
  return (flags & has) == static_cast<FlagsParam>(0);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool getHasOnly(FlagsParam flags,
                                                         FlagsParam has) {
  return (flags & ~has) == static_cast<FlagsParam>(0);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr std::underlying_type_t<FlagsParam>
getMaskValue(FlagsParam flags, FlagsParam mask) {
  return rq::getUnderlyingValue(flags & mask);
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr bool
getMatches(FlagsParam flags, FlagsParam mask, FlagsParam value) {
  return (flags & mask) == value;
}

template <rq::flags FlagsParam>
[[nodiscard]] RQ_ALWAYS_INLINE constexpr FlagsParam
replaceFlags(FlagsParam flags, FlagsParam mask, FlagsParam value) {
  return (flags & ~mask) | (value & mask);
}

template <rq::flags FlagsParam>
RQ_ALWAYS_INLINE constexpr void setMasked(FlagsParam &flags, FlagsParam mask,
                                          FlagsParam value) {
  flags = rq::replaceFlags(flags, mask, value);
}

template <rq::flags FlagsParam>
RQ_ALWAYS_INLINE constexpr void clearMasked(FlagsParam &flags,
                                            FlagsParam mask) {
  flags &= ~mask;
}

enum class Error : std::uint_fast32_t { OK };

struct ErrorCategory final : public std::error_category {
  [[nodiscard]] RQ_ALWAYS_INLINE const char *name() const noexcept override {
    return "requitec";
  }

  [[nodiscard]] inline std::string message(int ec) const override {
    switch (static_cast<rq::Error>(ec)) {
    case rq::Error::OK:
      return "ok";
    }
    return "unrecognized error";
  }
};

[[nodiscard]] inline rq::ErrorCategory &getErrorCategory() {
  static rq::ErrorCategory instance;
  return instance;
}

[[nodiscard]] inline std::error_code getErrorCode(rq::Error error) {
  return std::error_code{static_cast<int>(error), rq::getErrorCategory()};
}

template <typename IntParam>
[[nodiscard]] RQ_ALWAYS_INLINE bool getIsPowerOfTwo(IntParam value) {
  static_assert(std::integral<IntParam>, "must be integer type");
  if ((value & (value - 1)) != 0) {
    return false;
  }
  return true;
}

template <typename TypeParam, unsigned FLAG_BITS_PARAM, typename FlagsParam>
struct PtrWithFlags {
  using Type = TypeParam;
  static constexpr unsigned FLAG_BITS = FLAG_BITS_PARAM;
  using Flags = FlagsParam;
  using Self = rq::PtrWithFlags<Type, FLAG_BITS, Flags>;

#if defined(NDEBUG)
  llvm::PointerIntPair<Type *, FLAG_BITS, Flags> _ptr_int_pair{};
#else
  Type *_ptr{nullptr};
  Flags _flags{};
#endif

  PtrWithFlags() = default;
  [[nodiscard]] RQ_ALWAYS_INLINE Type *getPtr() const {
#if defined(NDEBUG)
    return this->_ptr_int_pair.getPointer();
#else
    return this->_ptr;
#endif
  }
  [[nodiscard]] RQ_ALWAYS_INLINE Flags getFlags() const {
#if defined(NDEBUG)
    return this->_ptr_int_pair.getInt();
#else
    return this->_flags;
#endif
  }
  RQ_ALWAYS_INLINE void setPtr(Type *ptr) {
#if defined(NDEBUG)
    this->_ptr_int_pair.setPointer(ptr);
#else
    this->_ptr = ptr;
#endif
  }
  RQ_ALWAYS_INLINE void addFlags(Flags flags) {
#if defined(NDEBUG)
    this->_ptr_int_pair.setInt(this->_ptr_int_pair.getInt() | flags);
#else
    this->_flags |= flags;
#endif
  }
};

} // namespace rq
