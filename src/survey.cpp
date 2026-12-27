#include <rq/context.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallPtrSet.h>

namespace rq {

bool Generator::surveyModule(rq::Module &module) {
  rq::Expression *first_ptr = module.getExpressionPtr();
  if (first_ptr == nullptr) {
    return true;
  }
  rq::Expression &first = rq::dereferencePtr(first_ptr);
  rq::ForestFactory ffac{};
  for (rq::Expression &load_branch : first.getInclusiveNextSubrange()) {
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
    if (kind == rq::ModifierKind::STARTUP) {
      const rq::Expression &global = subject.getUnascribed();
      if (!host.getIsModule() || global.getKeyword() != K::ASSIGN ||
          global.getBranch().getUnascribed().getKeyword() != K::BINDING) {
        RQ_UNHANDLED_ERROR("startup requires a global variable initializer");
        return false;
      }
      if (attachment_ptr != nullptr) {
        RQ_UNHANDLED_ERROR("startup does not accept an attachment");
        return false;
      }
    }
    if (symbol.getIsInherentModifier()) {
      if (subject.getUnascribed().getKeyword() != K::PROC) {
        RQ_UNHANDLED_ERROR(
            "inherent modifiers require a procedure declaration");
        return false;
      }
      if (attachment_ptr != nullptr) {
        RQ_UNHANDLED_ERROR("inherent modifiers do not accept attachments");
        return false;
      }
    }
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
  using MC = rq::ModifierCategory;
  rq::ModifierFactory mods{};
  if (!this->surveyModifiers(host, expression, mods)) {
    return rq::StatementInfo::makeError();
  }
  rq::Expression &unascribed = expression.getUnascribed();
  switch (unascribed.getKeyword()) {
  case K::ASSIGN: {
    if (mods.getHasModifierCategory(MC::TENURE) ||
        mods.getHasModifier(M::CONCEPT) || mods.getHasModifier(M::ALIAS) ||
        mods.getHasModifier(M::STARTUP)) {
      mods.addDefault(M::LAZY);
    } else {
      mods.addDefault(M::EAGER);
      mods.addDefault(M::PRE);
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
  std::ignore = host;
  std::ignore = expression;
  std::ignore = mods;
  RQ_TODO_IMPLEMENTATION();
}

} // namespace rq
