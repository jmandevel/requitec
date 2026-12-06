#pragma once

namespace rq {

RQ_ALWAYS_INLINE Value::Value(rq::ValueKind kind, rq::QualifiedType &type)
    : Entity(rq::getId(kind)), _type_ptr(&type) {}

[[nodiscard]] RQ_ALWAYS_INLINE const rq::QualifiedType &Value::getType() const {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::QualifiedType &Value::getType() {
  return rq::dereferencePtr(this->_type_ptr);
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Value::classof(const rq::Entity *entity_ptr) {
  return rq::getIsValueKind(entity_ptr->getId());
}

RQ_ALWAYS_INLINE Int::Int(rq::ValueKind kind, rq::QualifiedType &type,
                          const llvm::APInt &value)
    : Value(kind, type), _int(value) {}

[[nodiscard]] RQ_ALWAYS_INLINE const llvm::APInt &Int::getInt() const {
  return this->_int;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool Int::classof(const rq::Entity *entity_ptr) {
  return ConstantInt::classof(entity_ptr) || MutableInt::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantInt::ConstantInt(rq::QualifiedType &type,
                                          const llvm::APInt &value)
    : Int(rq::ValueKind::CONSTANT_INT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantInt::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::CONSTANT_INT);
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

RQ_ALWAYS_INLINE MutableInt::MutableInt(rq::QualifiedType &type,
                                        const llvm::APInt &value)
    : Int(rq::ValueKind::MUTABLE_INT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::APInt &MutableInt::getInt() {
  return this->_int;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
MutableInt::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::MUTABLE_INT);
}

RQ_ALWAYS_INLINE Float::Float(rq::ValueKind kind, rq::QualifiedType &type,
                              const llvm::APFloat &value)
    : Value(kind, type), _float(value) {}

[[nodiscard]] RQ_ALWAYS_INLINE const llvm::APFloat &Float::getFloat() const {
  return this->_float;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
Float::classof(const rq::Entity *entity_ptr) {
  return ConstantFloat::classof(entity_ptr) ||
         MutableFloat::classof(entity_ptr);
}

RQ_ALWAYS_INLINE ConstantFloat::ConstantFloat(rq::QualifiedType &type,
                                              const llvm::APFloat &value)
    : Float(rq::ValueKind::CONSTANT_FLOAT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantFloat::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::CONSTANT_FLOAT);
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

RQ_ALWAYS_INLINE MutableFloat::MutableFloat(rq::QualifiedType &type,
                                            const llvm::APFloat &value)
    : Float(rq::ValueKind::MUTABLE_FLOAT, type, value) {}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::APFloat &MutableFloat::getFloat() {
  return this->_float;
}

[[nodiscard]] RQ_ALWAYS_INLINE bool
MutableFloat::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::MUTABLE_FLOAT);
}

RQ_ALWAYS_INLINE ArrayValue::ArrayValue(rq::ValueKind kind,
                                        rq::QualifiedType &type)
    : Value(kind, type) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ArrayValue::classof(const rq::Entity *entity_ptr) {
  return ConstantArrayValue::classof(entity_ptr) ||
         MutableArrayValue::classof(entity_ptr);
}

RQ_ALWAYS_INLINE
MutableArrayValue::MutableArrayValue(rq::QualifiedType &type)
    : ArrayValue(rq::ValueKind::MUTABLE_ARRAY, type) {}

[[nodiscard]] RQ_ALWAYS_INLINE llvm::ArrayRef<rq::Entity *>
MutableArrayValue::getDataArray() const {
  return {this->_data.data(), this->_data.size()};
}

[[nodiscard]] RQ_ALWAYS_INLINE std::vector<rq::Entity *> &
MutableArrayValue::getDataArray() {
  return this->_data;
}
[[nodiscard]] RQ_ALWAYS_INLINE bool
MutableArrayValue::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::MUTABLE_ARRAY);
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
    : ArrayValue(rq::ValueKind::CONSTANT_ARRAY, type), _first_ptr(first_ptr) {}

[[nodiscard]] RQ_ALWAYS_INLINE bool
ConstantArrayValue::classof(const rq::Entity *entity_ptr) {
  return entity_ptr->getId() == rq::getId(rq::ValueKind::CONSTANT_ARRAY);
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
