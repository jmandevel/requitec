#pragma once

#include <rq/floats.hpp>
#include <rq/manual-lifetime.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>

#include <cstddef>

namespace rq {

struct Entity;
struct Local;

enum class ValueKind {
  UNSET,
  AP_INT,
  AP_FLOAT,
  ENTITY,
  MULTI_HANDLE,
  LOCAL_REFLECTION,
  VALUE_ARRAY,
  VALUE_ARRAY_PTR,
  CONTIGUOUS_ARRAY,
  CONTIGUOUS_ARRAY_PTR
};

struct Value;
struct UnsetValue;
struct ApIntValue;
struct ApFloatValue;
struct EntityValue;
struct MultiHandleValue;
struct LocalReflectionValue;
struct ValueArrayValue;
struct ValueArrayPtrValue;
struct ContiguousArrayValue;
struct ContiguousArrayPtrValue;

using ManualValue =
    rq::ManualLifetime<rq::Value, rq::UnsetValue, rq::ApIntValue,
                       rq::ApFloatValue, rq::EntityValue, rq::MultiHandleValue,
                       rq::LocalReflectionValue, rq::ValueArrayValue,
                       rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                       rq::ContiguousArrayPtrValue>;

struct alignas(std::max_align_t) Value {
  using Self = rq::Value;

  rq::ValueKind _kind;

  explicit RQ_ALWAYS_INLINE Value(rq::ValueKind kind) : _kind{kind} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueKind getKind() const {
    return this->_kind;
  }
};

struct UnsetValue final : public rq::Value {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() : Value{rq::ValueKind::UNSET} {}
};

struct ApIntValue final : public rq::Value {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue() : Value{rq::ValueKind::AP_INT} {}
};

struct ApFloatValue final : public rq::Value {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(rq::FloatSemantics semantics)
      : Value{rq::ValueKind::AP_FLOAT},
        llvm_float(rq::getLlvmFloatSemantics(semantics)) {}
};

struct EntityValue final : public rq::Value {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr;

  explicit RQ_ALWAYS_INLINE EntityValue() : Value{rq::ValueKind::ENTITY} {}
};

struct MultiHandleValue final : public rq::Value {
  using Self = rq::MultiHandleValue;

  rq::MultiHandle<rq::ManualValue> handle;

  explicit RQ_ALWAYS_INLINE MultiHandleValue()
      : Value{rq::ValueKind::MULTI_HANDLE} {}
};

struct LocalReflectionValue final : public rq::Value {
  using Self = rq::LocalReflectionValue;

  rq::Local *local_ptr{nullptr};
  rq::LocalReflectionValue *_prev_ptr{nullptr};
  rq::LocalReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE LocalReflectionValue()
      : Value{rq::ValueKind::LOCAL_REFLECTION} {}
};

struct ValueArrayValue final : public rq::Value {
  using Self = rq::ValueArrayValue;

  rq::ManualValue *start_ptr;
  std::size_t count;

  explicit RQ_ALWAYS_INLINE ValueArrayValue()
      : Value{rq::ValueKind::VALUE_ARRAY} {}
};

struct ValueArrayPtrValue final : public rq::Value {
  using Self = rq::ValueArrayPtrValue;

  rq::Handle<rq::ManualValue> handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue()
      : Value{rq::ValueKind::VALUE_ARRAY_PTR} {}
};

struct ContiguousArrayValue final : public rq::Value {
  using Self = rq::ContiguousArrayValue;

  std::byte *start_ptr;
  std::size_t size;

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue()
      : Value{rq::ValueKind::CONTIGUOUS_ARRAY} {}
};

struct ContiguousArrayPtrValue final : public rq::Value {
  using Self = rq::ContiguousArrayPtrValue;

  rq::Handle<rq::ManualValue> handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue()
      : Value{rq::ValueKind::CONTIGUOUS_ARRAY_PTR} {}
};

} // namespace rq
