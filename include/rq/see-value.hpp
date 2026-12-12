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

enum class SeeValueKind {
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

struct SeeValueBase;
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

using SeeValue =
    rq::ManualLifetime<rq::SeeValueBase, rq::UnsetValue, rq::ApIntValue,
                       rq::ApFloatValue, rq::EntityValue, rq::MultiHandleValue,
                       rq::PreReflectionValue, rq::ValueArrayValue,
                       rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                       rq::ContiguousArrayPtrValue>;

using SeeHandle = rq::Handle<rq::SeeValue>;

using SeeMultiHandle = rq::MultiHandle<rq::SeeValue>;

struct alignas(std::max_align_t) SeeValueBase {
  using Self = rq::SeeValue;

  rq::SeeValueKind _kind;

  explicit RQ_ALWAYS_INLINE SeeValueBase(rq::SeeValueKind kind) : _kind{kind} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::SeeValueKind getKind() const {
    return this->_kind;
  }
};

struct UnsetValue final : public rq::SeeValueBase {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue()
      : SeeValueBase{rq::SeeValueKind::UNSET} {}
};

struct ApIntValue final : public rq::SeeValueBase {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue()
      : SeeValueBase{rq::SeeValueKind::AP_INT} {}
};

struct ApFloatValue final : public rq::SeeValueBase {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(rq::FloatSemantics semantics)
      : SeeValueBase{rq::SeeValueKind::AP_FLOAT},
        llvm_float(rq::getLlvmFloatSemantics(semantics)) {}
};

struct EntityValue final : public rq::SeeValueBase {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr;

  explicit RQ_ALWAYS_INLINE EntityValue()
      : SeeValueBase{rq::SeeValueKind::ENTITY} {}
};

struct MultiHandleValue final : public rq::SeeValueBase {
  using Self = rq::MultiHandleValue;

  rq::SeeMultiHandle handle;

  explicit RQ_ALWAYS_INLINE MultiHandleValue()
      : SeeValueBase{rq::SeeValueKind::MULTI_HANDLE} {}
};

struct PreReflectionValue final : public rq::SeeValueBase {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue *_prev_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue()
      : SeeValueBase{rq::SeeValueKind::PRE_REFLECTION} {}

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

struct ValueArrayValue final : public rq::SeeValueBase {
  using Self = rq::ValueArrayValue;

  rq::SeeValue *start_ptr;
  std::size_t count;

  explicit RQ_ALWAYS_INLINE ValueArrayValue()
      : SeeValueBase{rq::SeeValueKind::VALUE_ARRAY} {}
};

struct ValueArrayPtrValue final : public rq::SeeValueBase {
  using Self = rq::ValueArrayPtrValue;

  rq::SeeHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue()
      : SeeValueBase{rq::SeeValueKind::VALUE_ARRAY_PTR} {}
};

struct ContiguousArrayValue final : public rq::SeeValueBase {
  using Self = rq::ContiguousArrayValue;

  std::byte *start_ptr;
  std::size_t size;

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue()
      : SeeValueBase{rq::SeeValueKind::CONTIGUOUS_ARRAY} {}
};

struct ContiguousArrayPtrValue final : public rq::SeeValueBase {
  using Self = rq::ContiguousArrayPtrValue;

  rq::SeeHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue()
      : SeeValueBase{rq::SeeValueKind::CONTIGUOUS_ARRAY_PTR} {}
};

} // namespace rq
