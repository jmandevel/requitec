#pragma once

#include <rq/value.hpp>

#include <utility>

namespace rq {

RQ_ALWAYS_INLINE ApIntValue::ApIntValue(llvm::APInt &&value)
    : llvm_int(std::move(value)) {}

RQ_ALWAYS_INLINE ApFloatValue::ApFloatValue(llvm::APFloat value)
    : llvm_float(std::move(value)) {}

RQ_ALWAYS_INLINE EntityValue::EntityValue() = default;

RQ_ALWAYS_INLINE PreReflectionValue::~PreReflectionValue() {
  this->invalidate();
}

RQ_ALWAYS_INLINE rq::TableMember *PreReflectionValue::getSymbolPtr() const {
  return this->_symbol_ptr;
}

RQ_ALWAYS_INLINE rq::PreReflectionValue *PreReflectionValue::getNextPtr() {
  return this->_next_ptr;
}

RQ_ALWAYS_INLINE void
PreReflectionValue::link(rq::TableMember &symbol,
                         rq::PreReflectionValue *&head_ptr) {
  RQ_ASSERT(this->_symbol_ptr == nullptr, "reflection already linked");
  this->_symbol_ptr = &symbol;
  this->_link_ptr = &head_ptr;
  this->_next_ptr = head_ptr;
  if (head_ptr != nullptr) {
    head_ptr->_link_ptr = &this->_next_ptr;
  }
  head_ptr = this;
}

RQ_ALWAYS_INLINE void PreReflectionValue::invalidate() {
  if (this->_link_ptr != nullptr) {
    *this->_link_ptr = this->_next_ptr;
    if (this->_next_ptr != nullptr) {
      this->_next_ptr->_link_ptr = this->_link_ptr;
    }
  }
  this->_symbol_ptr = nullptr;
  this->_link_ptr = nullptr;
  this->_next_ptr = nullptr;
}

RQ_ALWAYS_INLINE Store::Store(rq::MultiHandle<rq::Value> handle,
                              rq::QualifiedType &qtype)
    : _handle{handle}, _qtype{qtype} {}

RQ_ALWAYS_INLINE const rq::MultiHandle<rq::Value> &Store::getHandle() const {
  return this->_handle;
}

RQ_ALWAYS_INLINE rq::MultiHandle<rq::Value> &Store::getHandle() {
  return this->_handle;
}

RQ_ALWAYS_INLINE const rq::Value *Store::getValuePtr(std::size_t slot_i) const {
  return this->getHandle().getItemPtr(slot_i);
}

RQ_ALWAYS_INLINE rq::Value *Store::getValuePtr(std::size_t slot_i) {
  return this->getHandle().getItemPtr(slot_i);
}

RQ_ALWAYS_INLINE const rq::QualifiedType &Store::getQtype() const {
  return this->_qtype;
}

RQ_ALWAYS_INLINE rq::QualifiedType &Store::getQtype() { return this->_qtype; }

} // namespace rq
