#pragma once

#include "rq/symbols.hpp"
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

struct PreValue;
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

struct ManualPreValue;

using VariantPreValue =
    std::variant<rq::PreValue, rq::UnsetValue, rq::ApIntValue, rq::ApFloatValue,
                 rq::EntityValue, rq::MultiHandleValue, rq::PreReflectionValue,
                 rq::ValueArrayValue, rq::ValueArrayPtrValue,
                 rq::ContiguousArrayValue, rq::ContiguousArrayPtrValue>;

using PreHandle = rq::Handle<rq::ManualPreValue>;

using PreMultiHandle = rq::MultiHandle<rq::ManualPreValue>;

struct alignas(std::max_align_t) PreValue {
  using Self = rq::PreValue;

  rq::PreValueKind _kind;

  explicit RQ_ALWAYS_INLINE PreValue(rq::PreValueKind kind) : _kind{kind} {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreValueKind getKind() const {
    return this->_kind;
  }
};

struct UnsetValue final : public rq::PreValue {
  using Self = rq::UnsetValue;

  explicit RQ_ALWAYS_INLINE UnsetValue() : PreValue{rq::PreValueKind::UNSET} {}
};

struct ApIntValue final : public rq::PreValue {
  using Self = rq::ApIntValue;

  llvm::APInt llvm_int;

  explicit RQ_ALWAYS_INLINE ApIntValue() : PreValue{rq::PreValueKind::AP_INT} {}
  explicit RQ_ALWAYS_INLINE ApIntValue(llvm::APInt value)
      : PreValue{rq::PreValueKind::AP_INT}, llvm_int(std::move(value)) {}
};

struct ApFloatValue final : public rq::PreValue {
  using Self = rq::ApFloatValue;

  llvm::APFloat llvm_float;

  explicit RQ_ALWAYS_INLINE ApFloatValue(llvm::APFloat value)
      : PreValue{rq::PreValueKind::AP_FLOAT}, llvm_float(std::move(value)) {}
};

struct EntityValue final : public rq::PreValue {
  using Self = rq::EntityValue;

  rq::Entity *entity_ptr;

  explicit RQ_ALWAYS_INLINE EntityValue()
      : PreValue{rq::PreValueKind::ENTITY} {}
};

struct MultiHandleValue final : public rq::PreValue {
  using Self = rq::MultiHandleValue;

  rq::PreMultiHandle handle;

  explicit RQ_ALWAYS_INLINE MultiHandleValue()
      : PreValue{rq::PreValueKind::MULTI_HANDLE} {}
};

struct PreReflectionValue final : public rq::PreValue {
  using Self = rq::PreReflectionValue;

  rq::TableMember *_symbol_ptr{nullptr};
  rq::PreReflectionValue *_prev_ptr{nullptr};
  rq::PreReflectionValue *_next_ptr{nullptr};

  explicit RQ_ALWAYS_INLINE PreReflectionValue()
      : PreValue{rq::PreValueKind::PRE_REFLECTION} {}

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

struct ValueArrayValue final : public rq::PreValue {
  using Self = rq::ValueArrayValue;

  rq::PreValue *start_ptr;
  std::size_t count;

  explicit RQ_ALWAYS_INLINE ValueArrayValue()
      : PreValue{rq::PreValueKind::VALUE_ARRAY} {}
};

struct ValueArrayPtrValue final : public rq::PreValue {
  using Self = rq::ValueArrayPtrValue;

  rq::PreHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ValueArrayPtrValue()
      : PreValue{rq::PreValueKind::VALUE_ARRAY_PTR} {}
};

struct ContiguousArrayValue final : public rq::PreValue {
  using Self = rq::ContiguousArrayValue;

  std::unique_ptr<std::byte[]> uptr;
  std::size_t size{0};

  explicit RQ_ALWAYS_INLINE ContiguousArrayValue()
      : PreValue{rq::PreValueKind::CONTIGUOUS_ARRAY} {}
  explicit RQ_ALWAYS_INLINE
  ContiguousArrayValue(std::unique_ptr<std::byte[]> start_ptr, std::size_t size)
      : PreValue{rq::PreValueKind::CONTIGUOUS_ARRAY},
        uptr(std::move(start_ptr)), size(size) {}
  ContiguousArrayValue(const Self &other)
      : PreValue{rq::PreValueKind::CONTIGUOUS_ARRAY},
        uptr(other.uptr ? std::make_unique<std::byte[]>(other.size + 1)
                        : nullptr),
        size(other.size) {
    if (this->size != 0) {
      std::memcpy(this->uptr.get(), other.uptr.get(), this->size);
    }
  }
  ContiguousArrayValue(Self &&) = default;
  RQ_ALWAYS_INLINE ~ContiguousArrayValue() noexcept = default;
};

struct ContiguousArrayPtrValue final : public rq::PreValue {
  using Self = rq::ContiguousArrayPtrValue;

  rq::PreHandle handle;
  std::size_t offset;

  explicit RQ_ALWAYS_INLINE ContiguousArrayPtrValue()
      : PreValue{rq::PreValueKind::CONTIGUOUS_ARRAY_PTR} {}
};

struct ManualPreValue final
    : public rq::ManualLifetime<
          rq::PreValue, rq::UnsetValue, rq::ApIntValue, rq::ApFloatValue,
          rq::EntityValue, rq::MultiHandleValue, rq::PreReflectionValue,
          rq::ValueArrayValue, rq::ValueArrayPtrValue, rq::ContiguousArrayValue,
          rq::ContiguousArrayPtrValue> {
  using Self = rq::ManualPreValue;

  ManualPreValue() = default;
  ManualPreValue(const Self &) = delete;
  inline ManualPreValue(Self &&source) { this->_moveFrom(source, false); }
  Self &operator=(const Self &) = delete;
  inline Self &operator=(Self &&source) {
    if (this != &source) {
      this->_moveFrom(source, true);
    }
    return *this;
  }
  inline void _moveFrom(Self &source, bool initialized) {
    using P = rq::PreValueKind;
    const P kind = source.get<rq::PreValue>().getKind();
    RQ_ASSERT(!initialized || this->get<rq::PreValue>().getKind() == kind,
              "pre-value destination kind mismatch");
    switch (kind) {
    case P::AP_INT: {
      auto &value = source.get<rq::ApIntValue>().llvm_int;
      if (initialized) {
        this->get<rq::ApIntValue>().llvm_int = std::move(value);
      } else {
        this->construct<rq::ApIntValue>(std::move(value));
      }
      break;
    }
    case P::AP_FLOAT: {
      auto &value = source.get<rq::ApFloatValue>().llvm_float;
      if (initialized) {
        this->get<rq::ApFloatValue>().llvm_float = std::move(value);
      } else {
        this->construct<rq::ApFloatValue>(std::move(value));
      }
      break;
    }
    case P::CONTIGUOUS_ARRAY: {
      auto &value = source.get<rq::ContiguousArrayValue>();
      const std::size_t size = std::exchange(value.size, 0);
      if (initialized) {
        auto &array = this->get<rq::ContiguousArrayValue>();
        array.uptr = std::move(value.uptr);
        array.size = size;
      } else {
        this->construct<rq::ContiguousArrayValue>(std::move(value.uptr), size);
      }
      break;
    }
    case P::ENTITY: {
      auto &value = source.get<rq::EntityValue>();
      rq::Entity *entity_ptr = std::exchange(value.entity_ptr, nullptr);
      this->construct<rq::EntityValue>().entity_ptr = entity_ptr;
      break;
    }
    default:
      RQ_TODO_IMPLEMENTATION();
    }
  }
};

struct Store final {
  using Self = rq::Store;

  rq::PreMultiHandle _handle;
  rq::QualifiedType &_qtype;

  explicit RQ_ALWAYS_INLINE Store(rq::PreMultiHandle handle,
                                  rq::QualifiedType &qtype)
      : _handle{handle}, _qtype{qtype} {}
  Store(const Self &) = default;
  Store(Self &&) = default;
  ~Store() = default;

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::PreMultiHandle &getHandle() const {
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::PreMultiHandle &getHandle() {
    return this->_handle;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &getQtype() const {
    return this->_qtype;
  }

  [[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &getQtype() {
    return this->_qtype;
  }
};

} // namespace rq
