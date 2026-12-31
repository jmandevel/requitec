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

using Value =
    rq::ManualLifetime<rq::BaseValue, rq::UnsetValue, rq::ApIntValue,
                       rq::ApFloatValue, rq::EntityValue, rq::MultiHandleValue,
                       rq::PreReflectionValue, rq::ValueArrayValue,
                       rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
                       rq::ContiguousArrayPtrValue>;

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

  explicit RQ_ALWAYS_INLINE BaseValue(rq::ValueKind kind) : _kind{kind} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueKind getKind() const {
    return this->_kind;
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr) {
    std::ignore = value_ptr;
    return true;
  }

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    std::ignore = base_ptr;
    return true;
  }
};

struct UnsetValue final : public rq::BaseValue {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() : BaseValue{rq::ValueKind::UNSET} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::UNSET;
  }
};

struct ApIntValue final : public rq::BaseValue {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue() : BaseValue{rq::ValueKind::AP_INT} {}
  explicit RQ_ALWAYS_INLINE ApIntValue(llvm::APInt value)
      : BaseValue{rq::ValueKind::AP_INT}, llvm_int(std::move(value)) {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::AP_INT;
  }
};

struct ApFloatValue final : public rq::BaseValue {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(llvm::APFloat value)
      : BaseValue{rq::ValueKind::AP_FLOAT}, llvm_float(std::move(value)) {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::AP_FLOAT;
  }
};

struct EntityValue final : public rq::BaseValue {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr;

  explicit RQ_ALWAYS_INLINE EntityValue() : BaseValue{rq::ValueKind::ENTITY} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::ENTITY;
  }
};

struct MultiHandleValue final : public rq::BaseValue {
  using Self = rq::MultiHandleValue;

  rq::ValueMultiHandle handle;

  explicit RQ_ALWAYS_INLINE MultiHandleValue()
      : BaseValue{rq::ValueKind::MULTI_HANDLE} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::MULTI_HANDLE;
  }
};

struct PreReflectionValue final : public rq::BaseValue {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue *_prev_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue()
      : BaseValue{rq::ValueKind::PRE_REFLECTION} {}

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

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::PRE_REFLECTION;
  }
};

struct ValueArrayValue final : public rq::BaseValue {
  using Self = rq::ValueArrayValue;

  rq::Value *start_ptr;
  std::size_t count;

  explicit RQ_ALWAYS_INLINE ValueArrayValue()
      : BaseValue{rq::ValueKind::VALUE_ARRAY} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::VALUE_ARRAY;
  }
};

struct ValueArrayPtrValue final : public rq::BaseValue {
  using Self = rq::ValueArrayPtrValue;

  rq::ValueHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue()
      : BaseValue{rq::ValueKind::VALUE_ARRAY_PTR} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::VALUE_ARRAY_PTR;
  }
};

struct ContiguousArrayValue final : public rq::BaseValue {
  using Self = rq::ContiguousArrayValue;

  std::unique_ptr<std::byte[]> uptr;
  std::size_t size{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue()
      : BaseValue{rq::ValueKind::CONTIGUOUS_ARRAY} {}
  explicit RQ_ALWAYS_INLINE
  ContiguousArrayValue(std::unique_ptr<std::byte[]> start_ptr, std::size_t size)
      : BaseValue{rq::ValueKind::CONTIGUOUS_ARRAY}, uptr(std::move(start_ptr)),
        size(size) {}
  ContiguousArrayValue(const Self &other)
      : BaseValue{rq::ValueKind::CONTIGUOUS_ARRAY},
        uptr(other.uptr ? std::make_unique<std::byte[]>(other.size + 1)
                        : nullptr),
        size(other.size) {
    if (this->size != 0) {
      std::memcpy(this->uptr.get(), other.uptr.get(), this->size);
    }
  }
  ContiguousArrayValue(Self &&) = default;
  RQ_ALWAYS_INLINE ~ContiguousArrayValue() noexcept = default;

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::CONTIGUOUS_ARRAY;
  }
};

struct ContiguousArrayPtrValue final : public rq::BaseValue {
  using Self = rq::ContiguousArrayPtrValue;

  rq::ValueHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue()
      : BaseValue{rq::ValueKind::CONTIGUOUS_ARRAY_PTR} {}

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::Value *value_ptr);

  [[nodiscard]] static RQ_ALWAYS_INLINE bool
  classof(const rq::BaseValue *base_ptr) {
    const rq::BaseValue &base = rq::dereferencePtr(base_ptr);
    return base.getKind() == rq::ValueKind::CONTIGUOUS_ARRAY_PTR;
  }
};

struct Store final {
  using Self = rq::Store;

  rq::ValueMultiHandle _handle;
  rq::QualifiedType &_qtype;

  explicit RQ_ALWAYS_INLINE Store(rq::ValueMultiHandle handle,
                                  rq::QualifiedType &qtype)
      : _handle{handle}, _qtype{qtype} {}
  Store(const Self &) = default;
  Store(Self &&) = default;
  ~Store() = default;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::ValueMultiHandle &getHandle() const {
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::ValueMultiHandle &getHandle() {
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::Value *
  getValuePtr(std::size_t slot_i) const {
    return this->getHandle().getItemPtr(slot_i);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Value *
  getValuePtr(std::size_t slot_i) {
    return this->getHandle().getItemPtr(slot_i);
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getQtype() const {
    return this->_qtype;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getQtype() {
    return this->_qtype;
  }
};

// Form the Value storage only after all alternatives are complete.
RQ_ALWAYS_INLINE bool UnsetValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::UNSET;
}

RQ_ALWAYS_INLINE bool ApIntValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::AP_INT;
}

RQ_ALWAYS_INLINE bool ApFloatValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::AP_FLOAT;
}

RQ_ALWAYS_INLINE bool EntityValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::ENTITY;
}

RQ_ALWAYS_INLINE bool MultiHandleValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::MULTI_HANDLE;
}

RQ_ALWAYS_INLINE bool PreReflectionValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::PRE_REFLECTION;
}

RQ_ALWAYS_INLINE bool ValueArrayValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::VALUE_ARRAY;
}

RQ_ALWAYS_INLINE bool ValueArrayPtrValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::VALUE_ARRAY_PTR;
}

RQ_ALWAYS_INLINE bool ContiguousArrayValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::CONTIGUOUS_ARRAY;
}

RQ_ALWAYS_INLINE bool ContiguousArrayPtrValue::classof(const rq::Value *value_ptr) {
  const rq::Value &value = rq::dereferencePtr(value_ptr);
  const rq::BaseValue &base = value.template get<rq::BaseValue>();
  return base.getKind() == rq::ValueKind::CONTIGUOUS_ARRAY_PTR;
}

} // namespace rq
