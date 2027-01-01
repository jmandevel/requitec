#pragma once

#include <rq/multi-gen-arena.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>

#include <cstddef>
#include <cstring>
#include <variant>

namespace rq {

struct Entity;
struct QualifiedType;
struct TableMember;

struct UnsetValue;
struct ApIntValue;
struct ApFloatValue;
struct EntityValue;
struct MultiHandleValue;
struct PreReflectionValue;
struct ValueArrayValue;
struct ValueArrayPtrValue;
struct ContiguousArrayValue;
struct ContiguousArrayPtrValue;

using Value =
    std::variant<rq::UnsetValue, rq::ApIntValue, rq::ApFloatValue,
                 rq::EntityValue, rq::MultiHandleValue, rq::PreReflectionValue,
                 rq::ValueArrayValue, rq::ValueArrayPtrValue,
                 rq::ContiguousArrayValue, rq::ContiguousArrayPtrValue>;

using ValueHandle = rq::Handle<rq::Value>;
using ValueMultiHandle = rq::MultiHandle<rq::Value>;

struct UnsetValue final {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() = default;
  UnsetValue(const Self &) = delete;
  UnsetValue(Self &&) = delete;
  ~UnsetValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct ApIntValue final {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue(llvm::APInt &&value);
  ApIntValue(const Self &) = delete;
  ApIntValue(Self &&) = delete;
  ~ApIntValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct ApFloatValue final {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(llvm::APFloat value);
  ApFloatValue(const Self &) = delete;
  ApFloatValue(Self &&) = delete;
  ~ApFloatValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct EntityValue final {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EntityValue();
  EntityValue(const Self &) = delete;
  EntityValue(Self &&) = delete;
  ~EntityValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct MultiHandleValue final {
  using Self = rq::MultiHandleValue;

  rq::MultiHandle<rq::Value> handle{};

  explicit RQ_ALWAYS_INLINE MultiHandleValue() = default;
  MultiHandleValue(const Self &) = delete;
  MultiHandleValue(Self &&) = delete;
  ~MultiHandleValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct PreReflectionValue final {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue **_link_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue() = default;
  PreReflectionValue(const Self &) = delete;
  PreReflectionValue(Self &&) = delete;
  RQ_ALWAYS_INLINE ~PreReflectionValue();
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::TableMember *getSymbolPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreReflectionValue *getNextPtr();
  RQ_ALWAYS_INLINE void link(rq::TableMember &symbol,
                             rq::PreReflectionValue *&head_ptr);
  RQ_ALWAYS_INLINE void invalidate();
};

struct ValueArrayValue final {
  using Self = rq::ValueArrayValue;

  rq::Value *start_ptr{nullptr};
  std::size_t count{0};

  explicit RQ_ALWAYS_INLINE ValueArrayValue() = default;
  ValueArrayValue(const Self &) = delete;
  ValueArrayValue(Self &&) = delete;
  ~ValueArrayValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct ValueArrayPtrValue final {
  using Self = rq::ValueArrayPtrValue;

  rq::Handle<rq::Value> handle{};
  std::size_t offset{0};

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue() = default;
  ValueArrayPtrValue(const Self &) = delete;
  ValueArrayPtrValue(Self &&) = delete;
  ~ValueArrayPtrValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct ContiguousArrayValue final {
  using Self = rq::ContiguousArrayValue;

  std::byte *ptr{nullptr};
  std::size_t size{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue() = default;
  ContiguousArrayValue(const Self &) = delete;
  ContiguousArrayValue(Self &&) = delete;
  ~ContiguousArrayValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct ContiguousArrayPtrValue final {
  using Self = rq::ContiguousArrayPtrValue;

  rq::Handle<rq::Value> handle{};
  std::size_t offset{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue() = default;
  ContiguousArrayPtrValue(const Self &) = delete;
  ContiguousArrayPtrValue(Self &&) = delete;
  ~ContiguousArrayPtrValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;
};

struct Store final {
  using Self = rq::Store;

  rq::MultiHandle<rq::Value> _handle;
  rq::QualifiedType &_qtype;

  explicit RQ_ALWAYS_INLINE Store(rq::MultiHandle<rq::Value> handle,
                                  rq::QualifiedType &qtype);
  Store(const Self &) = default;
  Store(Self &&) = default;
  ~Store() = default;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::MultiHandle<rq::Value> &
  getHandle() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::MultiHandle<rq::Value> &getHandle();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Value *
  getValuePtr(std::size_t slot_i) const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Value *getValuePtr(std::size_t slot_i);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getQtype() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getQtype();
};

} // namespace rq

#include <rq/detail/value.hpp>
