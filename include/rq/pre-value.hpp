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
struct TableMember;

enum class PreValueKind {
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

struct PreValueBase;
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

using PreValue =
    rq::ManualLifetime<rq::PreValueBase, rq::UnsetValue, rq::ApIntValue,
                       rq::ApFloatValue, rq::EntityValue, rq::MultiHandleValue,
                       rq::PreReflectionValue, rq::ValueArrayValue,
                       rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                       rq::ContiguousArrayPtrValue>;

using PreHandle = rq::Handle<rq::PreValue>;

using PreMultiHandle = rq::MultiHandle<rq::PreValue>;

struct alignas(std::max_align_t) PreValueBase {
  using Self = rq::PreValue;

  rq::PreValueKind _kind;

  explicit RQ_ALWAYS_INLINE PreValueBase(rq::PreValueKind kind) : _kind{kind} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreValueKind getKind() const {
    return this->_kind;
  }
};

struct UnsetValue final : public rq::PreValueBase {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue()
      : PreValueBase{rq::PreValueKind::UNSET} {}
};

struct ApIntValue final : public rq::PreValueBase {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue()
      : PreValueBase{rq::PreValueKind::AP_INT} {}
};

struct ApFloatValue final : public rq::PreValueBase {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(rq::FloatSemantics semantics)
      : PreValueBase{rq::PreValueKind::AP_FLOAT},
        llvm_float(rq::getLlvmFloatSemantics(semantics)) {}
};

struct EntityValue final : public rq::PreValueBase {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr;

  explicit RQ_ALWAYS_INLINE EntityValue()
      : PreValueBase{rq::PreValueKind::ENTITY} {}
};

struct MultiHandleValue final : public rq::PreValueBase {
  using Self = rq::MultiHandleValue;

  rq::PreMultiHandle handle;

  explicit RQ_ALWAYS_INLINE MultiHandleValue()
      : PreValueBase{rq::PreValueKind::MULTI_HANDLE} {}
};

struct PreReflectionValue final : public rq::PreValueBase {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue *_prev_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue()
      : PreValueBase{rq::PreValueKind::PRE_REFLECTION} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::TableMember *getSymbolPtr() const {
    return this->_symbol_ptr;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreReflectionValue *getNextPtr() {
    return this->_next_ptr;
  }

  RQ_ALWAYS_INLINE void link(rq::TableMember &symbol,
                             rq::PreReflectionValue *next_ptr) {
    RQ_ASSERT(this->_symbol_ptr == nullptr, "reflection already linked");
    this->_symbol_ptr = &symbol;
    this->_next_ptr = next_ptr;
    if (next_ptr != nullptr) {
      rq::PreReflectionValue &next = rq::dereferencePtr(next_ptr);
      next._prev_ptr = this;
    }
  }

  RQ_ALWAYS_INLINE void invalidate() {
    this->_symbol_ptr = nullptr;
    this->_prev_ptr = nullptr;
    this->_next_ptr = nullptr;
  }
};

struct ValueArrayValue final : public rq::PreValueBase {
  using Self = rq::ValueArrayValue;

  rq::PreValue *start_ptr;
  std::size_t count;

  explicit RQ_ALWAYS_INLINE ValueArrayValue()
      : PreValueBase{rq::PreValueKind::VALUE_ARRAY} {}
};

struct ValueArrayPtrValue final : public rq::PreValueBase {
  using Self = rq::ValueArrayPtrValue;

  rq::PreHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue()
      : PreValueBase{rq::PreValueKind::VALUE_ARRAY_PTR} {}
};

struct ContiguousArrayValue final : public rq::PreValueBase {
  using Self = rq::ContiguousArrayValue;

  std::byte *start_ptr;
  std::size_t size;

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue()
      : PreValueBase{rq::PreValueKind::CONTIGUOUS_ARRAY} {}
};

struct ContiguousArrayPtrValue final : public rq::PreValueBase {
  using Self = rq::ContiguousArrayPtrValue;

  rq::PreHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue()
      : PreValueBase{rq::PreValueKind::CONTIGUOUS_ARRAY_PTR} {}
};

} // namespace rq
