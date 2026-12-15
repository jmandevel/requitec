#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

namespace rq {

void Generator::enterScope(rq::SymbolTable &scope) {
  rq::Checkpoint checkpoint = this->_pre_local_stack.getCheckpoint();
  this->_pre_scopes.push_back({scope, checkpoint});
}

void Generator::leaveScope(rq::SymbolTable &scope) {
  RQ_ASSERT(!this->_pre_scopes.empty(), "missing prescopes");
  llvm::SmallVector<rq::Name, 4> empty_names;
  llvm::SmallVector<rq::TableMember *, 4> remaining;
  rq::SymbolTable::MemberMap &member_map = scope.getMemberMap();
  for (auto &entry : member_map) {
    rq::NodeList<rq::TableMember> &members = entry.getSecond();
    bool removed_pre = false;
    remaining.clear();
    for (rq::TableMember &member : members) {
      if (!llvm::isa<rq::PreEagerVariable>(member)) {
        remaining.push_back(&member);
        continue;
      }
      rq::PreEagerVariable &pre = llvm::cast<rq::PreEagerVariable>(member);
      pre.invalidateReflections();
      if (pre.getTypePtr() == nullptr) {
        continue;
      }
      rq::QualifiedType &type = rq::dereferencePtr(pre.getTypePtr());
      this->destroyPreValue(pre.getValueHandle(), type);
      removed_pre = true;
    }
    if (!removed_pre) {
      continue;
    }
    if (remaining.empty()) {
      empty_names.push_back(entry.getFirst());
      continue;
    }
    rq::NodeList<rq::TableMember> retained;
    for (rq::TableMember *member_ptr : llvm::reverse(remaining)) {
      rq::TableMember &member = rq::dereferencePtr(member_ptr);
      retained.insertFront(this->getContext(), member);
    }
    members = std::move(retained);
  }
  for (const rq::Name &name : empty_names) {
    member_map.erase(name);
  }
  rq::PreScope pre_scope = this->_pre_scopes.back();
  this->_pre_local_stack.restoreCheckpoint(pre_scope.checkpoint);
  this->_pre_scopes.pop_back();
}

void Generator::destroyPreValue(rq::PreMultiHandle handle,
                                rq::QualifiedType &type) {
  std::ignore = handle;
  std::ignore = type;
  RQ_TODO_IMPLEMENTATION();
}

} // namespace rq
