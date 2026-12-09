#pragma once

namespace rq {

RQ_ALWAYS_INLINE void Gawker::setEagerLifetimeManagerPtr(
    rq::EagerLifetimeManager *eager_lifetime_manager_ptr) {
  this->_eager_lifetime_manager_ptr = eager_lifetime_manager_ptr;
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::Gawker>
EagerLifetimeManager::getGawkerSubrange() {
  return {rq::NextIterator<rq::Gawker>(this->_first_gawker_ptr),
          rq::NextIterator<rq::Gawker>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Gawker>
EagerLifetimeManager::getGawkerSubrange() const {
  return {rq::ConstNextIterator<rq::Gawker>(this->_first_gawker_ptr),
          rq::ConstNextIterator<rq::Gawker>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::Gawker>
EagerLifetimeManager::getConstGawkerSubrange() const {
  return this->getGawkerSubrange();
}

inline SymbolicStack::SymbolicStack(std::size_t capacity)
    : _capacity(capacity), _arena(capacity, alignof(std::max_align_t)) {}

[[nodiscard]] RQ_ALWAYS_INLINE rq::NextSubrange<rq::EagerLifetimeManager>
SymbolicStack::getEagerLifetimeManagerSubrange() {
  return {rq::NextIterator<rq::EagerLifetimeManager>(
              this->_first_eager_lifetime_manager_ptr),
          rq::NextIterator<rq::EagerLifetimeManager>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::EagerLifetimeManager>
SymbolicStack::getEagerLifetimeManagerSubrange() const {
  return {rq::ConstNextIterator<rq::EagerLifetimeManager>(
              this->_first_eager_lifetime_manager_ptr),
          rq::ConstNextIterator<rq::EagerLifetimeManager>()};
}

[[nodiscard]] RQ_ALWAYS_INLINE rq::ConstNextSubrange<rq::EagerLifetimeManager>
SymbolicStack::getConstEagerLifetimeManagerSubrange() const {
  return this->getEagerLifetimeManagerSubrange();
}

template <typename ItemParam, typename... ArgNParam>
inline ItemParam *SymbolicStack::emplace(ArgNParam &&...arg_n) {
  std::byte *data_ptr = this->_arena.getData();
  RQ_ASSERT(data_ptr != nullptr, "no arena data");
  void *item_ptr = data_ptr + this->_position;
  std::size_t space = this->_capacity - this->_position;
  void *aligned_ptr =
      std::align(alignof(ItemParam), sizeof(ItemParam), item_ptr, space);
  if (aligned_ptr == nullptr) {
    return nullptr;
  }
  const std::size_t end_position = this->_capacity - space + sizeof(ItemParam);
  this->_position = end_position;
  return std::construct_at(static_cast<ItemParam *>(aligned_ptr),
                           std::forward<ArgNParam>(arg_n)...);
}

[[nodiscard]] inline rq::Checkpoint SymbolicStack::getCheckpoint() {
  rq::Checkpoint checkpoint{this->_position,
                            this->_first_eager_lifetime_manager_ptr};
  this->_first_eager_lifetime_manager_ptr = nullptr;
  return checkpoint;
}

inline void SymbolicStack::rewind(rq::Checkpoint checkpoint) {
  RQ_ASSERT(checkpoint._position <= this->_position,
            "symbolic stack checkpoint out of range");
  for (rq::EagerLifetimeManager &eager_lifetime_manager :
       this->getEagerLifetimeManagerSubrange()) {
    for (rq::Gawker &gawker : eager_lifetime_manager.getGawkerSubrange()) {
      gawker.setEagerLifetimeManagerPtr(nullptr);
    }
  }
  this->_position = checkpoint._position;
  this->_first_eager_lifetime_manager_ptr =
      checkpoint._first_eager_lifetime_manager_ptr;
}

} // namespace rq
