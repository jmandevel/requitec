#pragma once

#include <rq/constants.hpp>

namespace rq {

RQ_ALWAYS_INLINE Constant::Constant(rq::ConstantKind kind,
                                    rq::QualifiedType &type)
    : Entity(rq::getId(kind)), _type_ptr(&type) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &
Constant::getType() const {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &Constant::getType() {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Constant::classof(const rq::Entity *entity_ptr) {
  return rq::getIsConstantKind(entity_ptr->getId());
}

RQ_ALWAYS_INLINE Int::Int(rq::ConstantKind kind, rq::QualifiedType &type,
                          const llvm::APInt &value)
    : Constant(kind, type), _int(value) {}

[[nodiscard]] RQ_ALWAYS_INLINE const llvm::APInt &Int::getInt() const {
  return this->_int;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Int::classof(const rq::Entity *entity_ptr) {
  return ConstantInt::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantInt::ConstantInt(rq::QualifiedType &type,
                                          const llvm::APInt &value)
    : Int(rq::ConstantKind::INT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantInt::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ConstantKind::INT);
}

inline void ConstantInt::Profile(llvm::FoldingSetNodeID &id,
                                 const rq::QualifiedType &type,
                                 const llvm::APInt &value) {
  id.AddPointer(&type);
  value.Profile(id);
}

RQ_ALWAYS_INLINE void ConstantInt::Profile(llvm::FoldingSetNodeID &id) const {
  Self::Profile(id, this->getType(), this->getInt());
}

RQ_ALWAYS_INLINE Float::Float(rq::ConstantKind kind, rq::QualifiedType &type,
                              const llvm::APFloat &value)
    : Constant(kind, type), _float(value) {}

[[nodiscard]] RQ_ALWAYS_INLINE const llvm::APFloat &Float::getFloat() const {
  return this->_float;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Float::classof(const rq::Entity *entity_ptr) {
  return ConstantFloat::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantFloat::ConstantFloat(rq::QualifiedType &type,
                                              const llvm::APFloat &value)
    : Float(rq::ConstantKind::FLOAT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantFloat::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ConstantKind::FLOAT);
}

inline void ConstantFloat::Profile(llvm::FoldingSetNodeID &id,
                                   const rq::QualifiedType &type,
                                   const llvm::APFloat &value) {
  id.AddPointer(&type);
  id.AddPointer(&value.getSemantics());
  value.Profile(id);
}

RQ_ALWAYS_INLINE void ConstantFloat::Profile(llvm::FoldingSetNodeID &id) const {
  Self::Profile(id, this->getType(), this->getFloat());
}

RQ_ALWAYS_INLINE String::String(rq::QualifiedType &type)
    : Constant(rq::ConstantKind::STRING, type) {}

RQ_ALWAYS_INLINE bool String::classof(const rq::Entity *entity_ptr) {
  return ConstantString::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantString::ConstantString(rq::QualifiedType &type,
                                                llvm::StringRef value)
    : String(type), _text(value) {}

RQ_ALWAYS_INLINE llvm::StringRef ConstantString::getText() const {
  return this->_text;
}

RQ_ALWAYS_INLINE bool ConstantString::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::ConstantKind::STRING);
}

inline void ConstantString::Profile(llvm::FoldingSetNodeID &id,
                                    const rq::QualifiedType &type,
                                    llvm::StringRef value) {
  id.AddPointer(&type);
  id.AddString(value);
}

RQ_ALWAYS_INLINE void ConstantString::Profile(llvm::FoldingSetNodeID &id) {
  Self::Profile(id, this->getType(), this->getText());
}

RQ_ALWAYS_INLINE Bool::Bool(rq::QualifiedType &type, bool value)
    : Constant(rq::ConstantKind::BOOL, type), _value(value) {}

RQ_ALWAYS_INLINE bool Bool::getBool() const { return this->_value; }

RQ_ALWAYS_INLINE bool Bool::classof(const rq::Entity *entity_ptr) {
  return ConstantBool::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantBool::ConstantBool(rq::QualifiedType &type, bool value)
    : Bool(type, value) {}

RQ_ALWAYS_INLINE bool ConstantBool::classof(const rq::Entity *entity_ptr) {
  const rq::Entity &entity = rq::dereferencePtr(entity_ptr);
  return entity.getId() == rq::getId(rq::ConstantKind::BOOL);
}

inline void ConstantBool::Profile(llvm::FoldingSetNodeID &id,
                                  const rq::QualifiedType &type, bool value) {
  id.AddPointer(&type);
  id.AddBoolean(value);
}

RQ_ALWAYS_INLINE void ConstantBool::Profile(llvm::FoldingSetNodeID &id) const {
  Self::Profile(id, this->getType(), this->getBool());
}

RQ_ALWAYS_INLINE ArrayValue::ArrayValue(rq::ConstantKind kind,
                                        rq::QualifiedType &type)
    : Constant(kind, type) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ArrayValue::classof(const rq::Entity *entity_ptr) {
  return ConstantArrayValue::classof(entity_ptr);
}

RQ_ALWAYS_INLINE
ConstantArrayElement::ConstantArrayElement(rq::Entity &entity,
                                           rq::ConstantArrayElement *next_ptr)
    : _element_ptr(&entity), _next_ptr(next_ptr) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::Entity &
ConstantArrayElement::getElement() const {
  return rq::dereferencePtr(this->_element_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::Entity &ConstantArrayElement::getElement() {
  return rq::dereferencePtr(this->_element_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::ConstantArrayElement &
ConstantArrayElement::getNext() const {
  return rq::dereferencePtr(this->_next_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstantArrayElement &
ConstantArrayElement::getNext() {
  return rq::dereferencePtr(this->_next_ptr);
}

inline void
ConstantArrayElement::Profile(llvm::FoldingSetNodeID &id,
                              const rq::Entity &entity,
                              const rq::ConstantArrayElement *next_ptr) {
  id.AddPointer(&entity);
  id.AddPointer(next_ptr);
}

RQ_ALWAYS_INLINE void
ConstantArrayElement::Profile(llvm::FoldingSetNodeID &id) const {
  Self::Profile(id, this->getElement(), this->_next_ptr);
}

RQ_ALWAYS_INLINE
ConstantArrayValue::ConstantArrayValue(rq::QualifiedType &type,
                                       rq::ConstantArrayElement *first_ptr)
    : ArrayValue(rq::ConstantKind::ARRAY, type), _first_ptr(first_ptr) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantArrayValue::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ConstantKind::ARRAY);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::ConstantArrayElement>
ConstantArrayValue::getElementSubrange() {
  return {rq::NextIterator<rq::ConstantArrayElement>(this->_first_ptr),
          rq::NextIterator<rq::ConstantArrayElement>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::ConstantArrayElement>
ConstantArrayValue::getElementSubrange() const {
  return {rq::ConstNextIterator<rq::ConstantArrayElement>(this->_first_ptr),
          rq::ConstNextIterator<rq::ConstantArrayElement>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::ConstantArrayElement>
ConstantArrayValue::getConstElementSubrange() const {
  return this->getElementSubrange();
}

inline void
ConstantArrayValue::Profile(llvm::FoldingSetNodeID &id,
                            const rq::QualifiedType &type,
                            const rq::ConstantArrayElement *first_ptr) {
  id.AddPointer(&type);
  id.AddPointer(first_ptr);
}

RQ_ALWAYS_INLINE void
ConstantArrayValue::Profile(llvm::FoldingSetNodeID &id) const {
  Self::Profile(id, this->getType(), this->_first_ptr);
}

} // namespace rq
