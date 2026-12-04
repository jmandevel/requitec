#pragma once

#include <rq/utility.hpp>

#include <llvm/ADT/DenseSet.h>
#include <llvm/ADT/FoldingSet.h>
#include <llvm/Support/Allocator.h>

#include <cstring>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace rq {

struct Top;

struct NodeListItem final : llvm::FoldingSetNode {
  using Self = rq::NodeListItem;

  void *const item_ptr;
  void *const next;

  NodeListItem(void *item_ptr, void *next) : item_ptr(item_ptr), next(next) {}
  NodeListItem(const Self &) = delete;
  NodeListItem(Self &&) = delete;
  ~NodeListItem() = default;
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  static inline void Profile(llvm::FoldingSetNodeID &inout_id,
                             const void *item_ptr, const void *next) {
    inout_id.AddPointer(item_ptr);
    inout_id.AddPointer(next);
  }
  RQ_ALWAYS_INLINE void Profile(llvm::FoldingSetNodeID &inout_id) const {
    Self::Profile(inout_id, this->item_ptr, this->next);
  }
};

struct BumpPtrAllocator {
  using Self = rq::BumpPtrAllocator;

  llvm::BumpPtrAllocator _llvm_arena{};
  llvm::DenseSet<llvm::StringRef> _unique_strings{};
  llvm::FoldingSet<rq::NodeListItem> _unique_node_list_items{};
  std::vector<std::pair<void *, void (*)(void *)>> _destructors{};

  BumpPtrAllocator() = default;
  BumpPtrAllocator(const Self &) = delete;
  BumpPtrAllocator(Self &&) = delete;
  ~BumpPtrAllocator() {
    for (auto it = this->_destructors.rbegin(); it != this->_destructors.rend();
         ++it) {
      it->second(it->first);
    }
  }
  Self &operator=(const Self &) = delete;
  Self &operator=(Self &&) = delete;

  template <typename TypeParam, typename... ArgNParam>
  inline TypeParam &allocateValue(ArgNParam &&...arg_n) {
    TypeParam *ptr = this->_llvm_arena.Allocate<TypeParam>(1);
    ptr = new (ptr) TypeParam(std::forward<ArgNParam>(arg_n)...);
    if constexpr (!std::is_trivially_destructible_v<TypeParam>) {
      this->_destructors.emplace_back(ptr, [](void *object_ptr) {
        rq::dereferencePtr(static_cast<TypeParam *>(object_ptr)).~TypeParam();
      });
    }
    return rq::dereferencePtr(ptr);
  }
  inline rq::NodeListItem &getNodeListItem(void *item_ptr, void *next) {
    llvm::FoldingSetNodeID id;
    rq::NodeListItem::Profile(id, item_ptr, next);
    void *insert_pos = nullptr;
    rq::NodeListItem *existing_ptr =
        this->_unique_node_list_items.FindNodeOrInsertPos(id, insert_pos);
    if (existing_ptr != nullptr) {
      return rq::dereferencePtr(existing_ptr);
    }
    rq::NodeListItem &node =
        this->allocateValue<rq::NodeListItem>(item_ptr, next);
    this->_unique_node_list_items.InsertNode(&node, insert_pos);
    return node;
  }
  template <typename TypeParam, typename... ArgNParam>
  inline std::span<TypeParam> allocateZeroedArray(unsigned count) {
    TypeParam *ptr = this->_llvm_arena.Allocate<TypeParam>(count);
    std::memset(static_cast<void *>(ptr), 0, sizeof(TypeParam) * count);
    return std::span<TypeParam>(ptr, count);
  }
  inline llvm::StringRef saveString(llvm::StringRef ref) {
    auto it = this->_unique_strings.find(ref);
    if (it != this->_unique_strings.end()) {
      return *it;
    }
    char *ptr = this->_llvm_arena.Allocate<char>(ref.size() + 1);
    if (!ref.empty()) {
      std::memcpy(ptr, ref.data(), ref.size());
    }
    ptr[ref.size()] = '\0';
    llvm::StringRef ret(ptr, ref.size());
    this->_unique_strings.insert(ret);
    return ret;
  }
};

template <typename TypeParam = void, typename SetParam, typename... ArgNParam>
[[nodiscard]] inline auto &acquire(rq::BumpPtrAllocator &allocator,
                                   llvm::FoldingSet<SetParam> &set,
                                   ArgNParam &&...arg_n) {
  using Type =
      std::conditional_t<std::is_void_v<TypeParam>, SetParam, TypeParam>;
  static_assert(std::is_base_of_v<SetParam, Type>);
  llvm::FoldingSetNodeID id;
  Type::Profile(id, arg_n...);
  void *insert_pos = nullptr;
  SetParam *existing_ptr = set.FindNodeOrInsertPos(id, insert_pos);
  if (existing_ptr != nullptr) {
    return *static_cast<Type *>(existing_ptr);
  }
  Type &node = allocator.allocateValue<Type>(std::forward<ArgNParam>(arg_n)...);
  set.InsertNode(&node, insert_pos);
  return node;
}

} // namespace rq
