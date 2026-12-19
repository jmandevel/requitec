#include "rq/symbols.hpp"
#include <rq/context.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallPtrSet.h>

namespace rq {

bool Generator::surveyModule(rq::Module &module) {
  rq::ForestFactory ffac{};
  for (rq::Expression &load_branch :
       module.getExpression().getInclusiveNextSubrange()) {
    if (!this->situateStatementBranch(module, rq::Situation::STATEMENT,
                                      load_branch)) {
      return false;
    }
    rq::StatementInfo info = this->surveyGlobalStatement(module, load_branch);
    if (!info.getIsOk()) {
      return false;
    }
    ffac.appendForest(info.getForest());
  }
  module.setGeneratedExpression(ffac.getFirstPtr());
  return true;
}

bool Generator::surveyModifiers(rq::SymbolTable &host,
                                rq::Expression &expression,
                                rq::ModifierFactory &mods) {
  using K = rq::Keyword;
  if (expression.getKeyword() != K::ASCRIBE_MODIFIER) {
    return true;
  }
  rq::Expression &subject = expression.getBranch();
  for (const rq::Expression &attribute : subject.getNextSubrange()) {
    const rq::Expression *modifier_ptr = &attribute;
    const rq::Expression *attachment_ptr = nullptr;
    if (attribute.getKeyword() == K::INSTANTIATE_MODIFIER_ATTACHMENT) {
      const rq::Expression &modifier = attribute.getBranch();
      modifier_ptr = &modifier;
      attachment_ptr = &modifier.getNext();
    }
    const rq::Expression &modifier = rq::dereferencePtr(modifier_ptr);
    K keyword = modifier.getKeyword();
    llvm::StringRef name;
    if (keyword == K::IDENTIFIER_LITERAL) {
      keyword = K::NONE;
      name = modifier.getLiteralText();
    }
    rq::PathComponent component(name, keyword, modifier);
    llvm::SmallPtrSet<rq::Entity *, 1> candidates;
    this->resolvePath(host, {component}, candidates);
    if (candidates.size() != 1) {
      RQ_UNHANDLED_ERROR("modifier name must resolve to one symbol");
    }
    rq::Entity &entity = rq::dereferencePtr(*candidates.begin());
    if (!llvm::isa<rq::Modifier>(entity)) {
      RQ_UNHANDLED_ERROR("expected a modifier");
    }
    const rq::Modifier &symbol = llvm::cast<rq::Modifier>(entity);
    const rq::ModifierKind kind = rq::getModifierKind(symbol.getSymbolKind());
    if (!mods.addFlag(kind, attribute, attachment_ptr, symbol)) {
      RQ_UNHANDLED_ERROR("duplicate modifier category");
    }
  }
  return this->surveyModifiers(host, subject, mods);
}

[[nodiscard]] rq::StatementInfo
Generator::surveyGlobalStatement(rq::SymbolTable &host,
                                 rq::Expression &expression) {
  using K = rq::Keyword;
  using M = rq::ModifierKind;
  using MFF = rq::ModifierFuseFlags;
  rq::ModifierFactory mods{};
  if (!this->surveyModifiers(host, expression, mods)) {
    return rq::StatementInfo::makeError();
  }
  rq::Expression &unascribed = expression.getUnascribed();
  switch (unascribed.getKeyword()) {
  case K::ASSIGN: {
    constexpr MFF disallowed =
        MFF::PARTIALLY_MUTABLE | MFF::PRIVATE | MFF::PUBLIC | MFF::INITS |
        MFF::ANCHOR | MFF::ALIAS | MFF::ENUMERATOR |
        MFF::LINKAGE_MODIFIER_MASK | MFF::SIDE_EFFECTS_MODIFIER_MASK |
        MFF::MANGLE_MODIFIER_MASK | MFF::PACK_MODIFIER_MASK |
        MFF::BRANCH_TREND_MODIFIER_MASK | MFF::MOVEABLE | MFF::COPYABLE |
        MFF::VARIADIC_MODIFIER_MASK | MFF::POLYADIC |
        MFF::OFFSET_MODIFIER_MASK | MFF::DEDUCTION_MODIFIER_MASK |
        MFF::REQUIRE | MFF::ENSURE;
    if (mods.getHasSome(disallowed)) {
      RQ_UNHANDLED_ERROR("modifier not allowed");
    }
    if (mods.getHasAll(MFF::CONSTRAINT) && mods.getHasNone(MFF::TEMPLATE)) {
      RQ_UNHANDLED_ERROR("constraint requires template");
    }
    if (mods.getHasLazyModifiers()) {
      mods.addDefault(M::POST);
    } else {
      mods.addDefault(M::PRE);
    }
    mods.addDefault(M::RESIDENT);
    mods.addDefault(M::TRANSPARENT);
    mods.addDefault(M::INTERNAL);
    mods.addDefault(M::SUPPORTED);
    mods.addDefault(M::PRESET);
    const bool is_pre = mods.getHasAll(MFF::PRE);
    if (is_pre) {
      constexpr MFF incompatible_with_pre =
          MFF::LAZY | MFF::TENURE_MODIFIER_MASK |
          MFF::LAZY_DECLARATION_KIND_MODIFIER_MASK;
      if (mods.getHasSome(incompatible_with_pre)) {
        RQ_UNHANDLED_ERROR("pre assignments cannot be lazy or have tenure or a "
                           "lazy declaration kind");
      }
      mods.addDefault(M::EAGER);
    } else {
      if (mods.getHasAll(MFF::EAGER)) {
        RQ_UNHANDLED_ERROR("non-pre global assignments must be lazy");
      }
      mods.addDefault(M::LAZY);
    }
    if (mods.getHasAll(MFF::POST) &&
        mods.getHasNone(MFF::LAZY_DECLARATION_KIND_MODIFIER_MASK)) {
      RQ_UNHANDLED_ERROR(
          "global post assignments require template or overload");
    }
    M required_mutability = M::NO_MODIFIER;
    if (is_pre || mods.getHasSome(MFF::COMTIME | MFF::ANYTIME)) {
      required_mutability = M::CONSTANT;
    } else if (mods.getHasAll(MFF::RUNTIME)) {
      required_mutability = M::MUTABLE;
    }
    if (required_mutability != M::NO_MODIFIER) {
      mods.addDefault(required_mutability);
      const MFF mutability = mods.getFuseFlags() & MFF::MUTATE_MODIFIER_MASK;
      if (mutability != rq::getFuseFlags(required_mutability)) {
        RQ_UNHANDLED_ERROR("invalid mutability for global assignment");
      }
    }
    return this->surveyAssign(host, unascribed, mods);
  }
  default:
    RQ_TODO_IMPLEMENTATION();
  }
}

[[nodiscard]] rq::StatementInfo
Generator::surveyAssign(rq::SymbolTable &host, rq::Expression &expression,
                        rq::ModifierFactory &mods) {
  std::ignore = mods; // ignoring for now, just assuming its pre
  rq::Expression &load_lvalue_ex = expression.getBranch();
  rq::Expression &gen_lvalue_ex =
      this->getContext().copyExpression(load_lvalue_ex);
}

} // namespace rq
