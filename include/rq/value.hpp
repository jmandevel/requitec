#pragma once

#include <rq/manual-lifetime.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <utility>
#include <variant>

namespace rq {

struct Entity;
struct QualifiedType;
struct TableMember;

enum class ValueKind {
  UNSET,
  AP_INT,
  AP_FLOAT,
  ENTITY,
  MULTI_HANDLE,
  PRE_REFLECTION,
  VALUE_ARRAY,
  VALUE_ARRAY_PTR,
  CONTIGUOUS_ARRAY,
  CONTIGUOUS_ARRAY_PTR
};

struct Value;
struct BaseValue;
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

using VariantValue =
    std::variant<rq::BaseValue, rq::UnsetValue, rq::ApIntValue,
                 rq::ApFloatValue, rq::EntityValue, rq::MultiHandleValue,
                 rq::PreReflectionValue, rq::ValueArrayValue,
                 rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                 rq::ContiguousArrayPtrValue>;

using ValueHandle = rq::Handle<rq::Value>;

using ValueMultiHandle = rq::MultiHandle<rq::Value>;

struct alignas(std::max_align_t) BaseValue {
  using Self = rq::BaseValue;

  rq::ValueKind _kind;

  explicit RQ_ALWAYS_INLINE BaseValue(rq::ValueKind kind) noexcept;
  BaseValue(const Self &) = delete;
  BaseValue(Self &&) = delete;
  ~BaseValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueKind getKind() const;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct UnsetValue final : public rq::BaseValue {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() noexcept;
  UnsetValue(const Self &) = delete;
  UnsetValue(Self &&) = delete;
  ~UnsetValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ApIntValue final : public rq::BaseValue {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue(llvm::APInt &&value);
  ApIntValue(const Self &) = delete;
  ApIntValue(Self &&) = delete;
  ~ApIntValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ApFloatValue final : public rq::BaseValue {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(llvm::APFloat value);
  ApFloatValue(const Self &) = delete;
  ApFloatValue(Self &&) = delete;
  ~ApFloatValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct EntityValue final : public rq::BaseValue {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE EntityValue();
  EntityValue(const Self &) = delete;
  EntityValue(Self &&) = delete;
  ~EntityValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct MultiHandleValue final : public rq::BaseValue {
  using Self = rq::MultiHandleValue;

  rq::ValueMultiHandle handle{};

  explicit RQ_ALWAYS_INLINE MultiHandleValue();
  MultiHandleValue(const Self &) = delete;
  MultiHandleValue(Self &&) = delete;
  ~MultiHandleValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct PreReflectionValue final : public rq::BaseValue {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue *_prev_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue();
  PreReflectionValue(const Self &) = delete;
  PreReflectionValue(Self &&) = delete;
  ~PreReflectionValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::TableMember *getSymbolPtr() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreReflectionValue *getNextPtr();
  RQ_ALWAYS_INLINE void link(rq::TableMember &symbol,
                             rq::PreReflectionValue *next_ptr);
  RQ_ALWAYS_INLINE void invalidate();

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ValueArrayValue final : public rq::BaseValue {
  using Self = rq::ValueArrayValue;

  rq::Value *start_ptr{nullptr};
  std::size_t count{0};

  explicit RQ_ALWAYS_INLINE ValueArrayValue();
  ValueArrayValue(const Self &) = delete;
  ValueArrayValue(Self &&) = delete;
  ~ValueArrayValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ValueArrayPtrValue final : public rq::BaseValue {
  using Self = rq::ValueArrayPtrValue;

  rq::ValueHandle handle{};
  std::size_t offset{0};

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue();
  ValueArrayPtrValue(const Self &) = delete;
  ValueArrayPtrValue(Self &&) = delete;
  ~ValueArrayPtrValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ContiguousArrayValue final : public rq::BaseValue {
  using Self = rq::ContiguousArrayValue;

  std::byte *ptr{nullptr};
  std::size_t size{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue();
  ContiguousArrayValue(const Self &) = delete;
  ContiguousArrayValue(Self &&) = delete;
  ~ContiguousArrayValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct ContiguousArrayPtrValue final : public rq::BaseValue {
  using Self = rq::ContiguousArrayPtrValue;

  rq::ValueHandle handle{};
  std::size_t offset{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue();
  ContiguousArrayPtrValue(const Self &) = delete;
  ContiguousArrayPtrValue(Self &&) = delete;
  ~ContiguousArrayPtrValue() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);
  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr);
};

struct Store final {
  using Self = rq::Store;

  rq::ValueMultiHandle _handle;
  rq::QualifiedType &_qtype;

  explicit RQ_ALWAYS_INLINE Store(rq::ValueMultiHandle handle,
                                  rq::QualifiedType &qtype);
  Store(const Self &) = default;
  Store(Self &&) = default;
  ~Store() = default;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ValueMultiHandle &getHandle() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueMultiHandle &getHandle();
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Value *
  getValuePtr(std::size_t slot_i) const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::Value *getValuePtr(std::size_t slot_i);
  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getQtype() const;
  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getQtype();
};

struct Value final {
  using Self = rq::Value;
  using Storage =
      rq::ManualLifetime<rq::UnsetValue, rq::ApIntValue, rq::ApFloatValue,
                         rq::EntityValue, rq::MultiHandleValue,
                         rq::PreReflectionValue, rq::ValueArrayValue,
                         rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                         rq::ContiguousArrayPtrValue>;

  // Use make...() and reset() to change the active payload.
  Storage _manual_value;

  RQ_ALWAYS_INLINE Value() noexcept;
  Value(const Self &) = delete;
  Value(Self &&) = delete;
  inline ~Value();
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueKind getKind() const;

  template <typename PayloadParam>
  [[nodiscard]] RQ_ALWAYS_INLINE PayloadParam &get();
  template <typename PayloadParam>
  [[nodiscard]] RQ_ALWAYS_INLINE const PayloadParam &get() const;

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ApIntValue &makeApInt(llvm::APInt &&value);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ApFloatValue &
  makeApFloat(llvm::APFloat &&value);
  [[nodiscard]] RQ_ALWAYS_INLINE rq::EntityValue &makeEntity();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::MultiHandleValue &makeMultiHandle();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreReflectionValue &makePreReflection();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueArrayValue &makeValueArray();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueArrayPtrValue &makeValueArrayPtr();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ContiguousArrayValue &
  makeContiguousArray();
  [[nodiscard]] RQ_ALWAYS_INLINE rq::ContiguousArrayPtrValue &
  makeContiguousArrayPtr();

  // Linked reflections must be invalidated by their owner before reset.
  inline void reset();

  template <typename PayloadParam, typename... ArgParams>
  RQ_ALWAYS_INLINE PayloadParam &_make(ArgParams &&...args);
  inline void _destroyActive();
};

} // namespace rq

#include <rq/detail/value.hpp>
