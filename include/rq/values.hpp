#pragma once

#include <rq/local-symbol-stack.hpp>
#include <rq/manual-lifetime.hpp>
#include <rq/multi-gen-arena.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>

#include <cstddef>

namespace rq {

struct Entity;

enum class ValueKind {
  UNSET,
  AP_INT,
  AP_FLOAT,
  ENTITY,
  SLOT,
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
struct MultiSlotValue;
struct LocalReflectionValue;
struct ValueArrayValue;
struct ValueArrayPtrValue;
struct ContiguousArrayValue;
struct ContiguousArrayPtrValue;

constexpr std::size_t VALUE_SIZE = (8 * 5);
constexpr std::size_t VALUE_ALIGNMENT = alignof(std::max_align_t);

using ManualValue =
    rq::ManualLifetime<rq::Value, rq::UnsetValue, rq::ApIntValue,
                       rq::ApFloatValue, rq::EntityValue, rq::MultiSlotValue,
                       rq::LocalReflectionValue, rq::ValueArrayValue,
                       rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                       rq::ContiguousArrayPtrValue>;

alignas(std::max_align_t) struct Value {
  using Self = rq::Value;

  rq::ValueKind _kind;
};

struct UnsetValue final : public rq::Value {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() : Value{rq::ValueKind::UNSET} {}
};

struct ApIntValue final : public rq::Value {
  using Self = rq::ApIntValue;

  llvm::APInt _llvm_int;
};

struct ApFloatValue final : public rq::Value {
  using Self = rq::ApFloatValue;

  llvm::APFloat _llvm_float;
};

struct EntityValue final : public rq::Value {
  rq::Entity *_entity_ptr;
};

struct MultiSlotValue final : public rq::Value {

  rq::MultiHandle<rq::ManualValue> _handle;
};

struct LocalReflectionValue final : public rq::Value {

  rq::LocalReflection _local_reflection;
};

struct ValueArrayValue final : public rq::Value {

  rq::ManualValue *_start_ptr;
  std::size_t count;
};

struct ValueArrayPtrValue final : public rq::Value {

  rq::Handle<rq::ManualValue> _handle;
  std::size_t _offset;
};

struct ContiguousArrayValue final : public rq::Value {

  std::byte *_start_ptr;
  std::size_t _size;
};

struct ContiguousArrayPtrValue final : public rq::Value {

  rq::Handle<rq::ManualValue> _handle;
  std::size_t _offset;
};

} // namespace rq