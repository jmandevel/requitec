#include <rq/context.hpp>
#include <rq/expressions.hpp>
#include <rq/generate.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallPtrSet.h>

namespace rq {

bool Generator::surveyModule(rq::Module &module) {
  if (module.getExpressionPtr() == nullptr) {
    return true;
  }
  rq::Context &context = this->getContext();
  rq::ForestFactory generated_forest;
  this->enterScope(module);
  const rq::Expression &first_loaded = module.getExpression();
  for (const rq::Expression &loaded : first_loaded.getInclusiveNextSubrange()) {
    rq::Expression &generated = context.copyExpression(loaded);
    rq::StatementInfo info = rq::StatementInfo::makeError();
    if (this->situateStatementBranch(module, rq::Situation::STATEMENT,
                                      generated)) {
      info = this->surveyGlobalStatement(module, generated);
    }
    context.discardExpressionForest(&generated);
    for (rq::Temporary &temporary : this->_temporaries) {
      this->destroyPreValue(temporary.handle, temporary.type);
    }
    this->_temporaries.clear();
    if (!info.getIsOk()) {
      context.discardExpressionForest(generated_forest.getFirstPtr());
      this->leaveScope(module);
      return false;
    }
    generated_forest.appendForest(info.getForest());
  }
  this->leaveScope(module);
  module.setGeneratedExpression(generated_forest.getFirstPtr());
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
  using K = rq::Keyword;
  using S = rq::SymbolKind;
  using QFF = rq::QualifierFuseFlags;
  if (!mods.getHasAll(rq::ModifierFuseFlags::PRE)) {
    RQ_TODO_IMPLEMENTATION();
  }
  rq::Context &context = this->getContext();
  rq::Expression &lvalue = expression.getBranch();
  rq::Expression &rvalue = lvalue.getNext();
  const bool is_binding = lvalue.getKeyword() == K::BINDING;
  rq::Name name;
  rq::PreEagerVariable *variable_ptr = nullptr;
  rq::QualifiedType *qtype_ptr = nullptr;
  if (is_binding) {
    rq::Expression &identifier = lvalue.getBranch();
    name = this->nameSymbol(identifier);
    if (!host.lookupList(name).getIsEmpty()) {
      RQ_UNHANDLED_ERROR("variable already declared in this scope");
    }
    rq::Expression &bound_type = identifier.getNext();
    if (!this->evaluateTree(host, bound_type, rq::DeductionInfo::makeConcept())) {
      return rq::StatementInfo::makeError();
    }
    if (!bound_type.getHasReflection()) {
      RQ_UNHANDLED_ERROR("binding requires a type");
    }
    rq::Entity &reflection = bound_type.getReflection();
    if (llvm::isa<rq::QualifiedType>(reflection)) {
      qtype_ptr = &llvm::cast<rq::QualifiedType>(reflection);
    } else {
      if (!llvm::isa<rq::Symbol>(reflection)) {
        RQ_UNHANDLED_ERROR("binding requires a type");
      }
      rq::Symbol &type = llvm::cast<rq::Symbol>(reflection);
      if (!type.getIsType() && type.getSymbolKind() != S::INFERENCE_TYPE) {
        RQ_UNHANDLED_ERROR("binding requires a type");
      }
      qtype_ptr = &context.acquireQualifiedType(type);
    }
  } else {
    if (!this->evaluateTree(host, lvalue, rq::DeductionInfo::makeConcept())) {
      return rq::StatementInfo::makeError();
    }
    if (!lvalue.getHasStorage() ||
        !llvm::isa<rq::PreEagerVariable>(lvalue.getStorage())) {
      RQ_UNHANDLED_ERROR("reassignment requires a prequite variable");
    }
    rq::PreEagerVariable &variable =
        llvm::cast<rq::PreEagerVariable>(lvalue.getStorage());
    rq::QualifiedType &qtype = rq::dereferencePtr(variable.getTypePtr());
    if (!rq::getHasAll(qtype.getFlags(), QFF::MUT)) {
      RQ_UNHANDLED_ERROR("reassignment requires a mut variable");
    }
    variable_ptr = &variable;
    qtype_ptr = &qtype;
  }

  rq::QualifiedType &bound_qtype = rq::dereferencePtr(qtype_ptr);
  rq::DeductionInfo deduced = this->deduceType(host, rvalue);
  if (!deduced.getIsOk()) {
    return rq::StatementInfo::makeError();
  }
  if (deduced.getIsConcept()) {
    RQ_UNHANDLED_ERROR("expected a value for the variable");
  }
  rq::Symbol &deduced_type = deduced.getQualifiedType().getType();
  const bool is_integer_literal =
      deduced_type.getSymbolKind() == S::INTEGER_LITERAL_TYPE;
  if (bound_qtype.getType().getSymbolKind() == S::INFERENCE_TYPE) {
    rq::Symbol *type_ptr = &deduced_type;
    if (is_integer_literal) {
      type_ptr = &context.acquireSIntType();
    }
    rq::Symbol &type = rq::dereferencePtr(type_ptr);
    qtype_ptr = &context.acquireQualifiedType(type, bound_qtype.getFlags(),
                                              bound_qtype.getMargin());
  } else if (bound_qtype.getType() != deduced_type &&
             !(is_integer_literal && bound_qtype.getType().getIsInteger())) {
    RQ_UNHANDLED_ERROR("value type does not match variable type");
  }
  rq::QualifiedType &qtype = rq::dereferencePtr(qtype_ptr);
  if (!this->evaluateTree(host, rvalue,
                          rq::DeductionInfo::makeQualifiedType(qtype))) {
    return rq::StatementInfo::makeError();
  }
  if (rvalue.getKeyword() != K::TEMPORARY_LITERAL) {
    RQ_UNHANDLED_ERROR("assignment requires a fully evaluated prequite value");
  }
  rq::Temporary &temporary = this->getTemporary(rvalue.getTemporaryI());
  if (is_binding) {
    rq::PreEagerVariable &variable =
        this->_pre_local_stack.emplace<rq::PreEagerVariable>();
    variable.setName(name);
    variable.setContainer(host);
    variable.setHost(host);
    variable.setModule(rq::dereferencePtr(host.getModulePtr()));
    variable.setModifierFuseFlags(mods.getFuseFlags());
    variable.setType(qtype);
    variable.setValueHandle(temporary.handle);
    temporary.handle = rq::PreMultiHandle{};
    host.addMember(context, name, variable);
  } else {
    rq::PreEagerVariable &variable = rq::dereferencePtr(variable_ptr);
    if (!qtype.getType().getIsInteger()) {
      RQ_TODO_IMPLEMENTATION();
    }
    const rq::PreMultiHandle handle = variable.getValueHandle();
    rq::ManualPreValue &destination = rq::dereferencePtr(handle.getItemPtr(0));
    rq::ManualPreValue &source =
        rq::dereferencePtr(temporary.handle.getItemPtr(0));
    destination.get<rq::ApIntValue>().llvm_int =
        std::move(source.get<rq::ApIntValue>().llvm_int);
  }
  return rq::StatementInfo::makeOk({});
}

} // namespace rq
