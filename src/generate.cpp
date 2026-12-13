#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/literals.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APSInt.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/ADT/SmallVector.h>

#include <cstddef>
#include <memory>

namespace rq {

bool Generator::generateSourceModule() {
  rq::Module &module = this->getContext().getSourceModule();
  this->enterScope(module);
  this->surveyModule(module);
  return this->getIsOk();
}

void Generator::surveyModule(rq::Module &module) {
  rq::ForestFactory output;
  const rq::Expression *first_ex4_ptr = module.getExpressionPtr();
  if (first_ex4_ptr != nullptr) {
    const rq::Expression &first_ex4 = rq::dereferencePtr(first_ex4_ptr);
    for (const rq::Expression &ex4 : first_ex4.getInclusiveNextSubrange()) {
      rq::OutAst result = this->surveyGlobalStatement(module, ex4);
      if (!result.getIsOk()) {
        this->setNotOk();
        continue;
      }
      output.appendForest(result.getForest());
    }
  }
  module.setGeneratedExpression(output.getFirstPtr());
}

void Generator::enterScope(rq::SymbolTable &scope) {
  this->_pre_scopes.push_back(
      PreScope{&scope, this->_pre_local_stack.getCheckpoint()});
}

void Generator::leaveScope(rq::SymbolTable &scope) {
  if (this->_pre_scopes.empty() ||
      this->_pre_scopes.back()._scope_ptr != &scope) {
    RQ_UNHANDLED_ERROR("scopes must be left in reverse entry order");
  }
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
      const rq::SeeMultiHandle handle = pre.takeValueHandle();
      this->destroyOwnedInteger(handle);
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
  this->_pre_local_stack.restoreCheckpoint(
      this->_pre_scopes.back()._checkpoint);
  this->_pre_scopes.pop_back();
}

void Generator::discardTemporary(rq::RValue &value) {
  if (value.getIsTemp()) {
    this->destroyOwnedInteger(value.takeTemporaryHandle());
  }
}

void Generator::destroyOwnedInteger(rq::SeeMultiHandle handle) {
  rq::SeeValue *item_ptr = handle.getItemPtr(0);
  if (item_ptr == nullptr) {
    return;
  }
  RQ_ASSERT(handle.getCount() == 1, "integer value must occupy one slot");
  rq::SeeValue &item = rq::dereferencePtr(item_ptr);
  item.destroy<rq::ApIntValue>();
  std::destroy_at(&item);
  this->_see_value_arena.releaseSlots(handle);
}

rq::OutAst Generator::surveyGlobalStatement(rq::SymbolTable &scope,
                                            const rq::Expression &ex4) {
  using K = rq::Keyword;
  rq::ModifierFactory mods;
  rq::Modifiers result = this->surveyModifiers(scope, ex4, mods);
  if (result.getHasError()) {
    return rq::OutAst::makeError();
  }
  const rq::Expression &statement_ex4 = result.getUnascribedEx4();
  switch (statement_ex4.getKeyword()) {
  case K::ASSIGN:
    return this->surveyAssignment(scope, statement_ex4, ex4, mods);
  case K::DEV_PRINT: {
    this->validateModifiers(mods.getFuseFlags(), rq::ModifierFuseFlags::NONE);
    rq::Context &context = this->getContext();
    const rq::Expression &argument_ex4 = statement_ex4.getBranch();
    rq::Deduction deduction = this->surveyDeduction(scope, argument_ex4, mods);
    if (deduction.getHasError()) {
      return rq::OutAst::makeError();
    }
    rq::QualifiedType &type = this->_resolveBindingType(
        context.acquireInferenceType(), deduction.getType());
    rq::Destination dest = rq::Destination::makeTempDestination(type);
    rq::Expression &ex5 = deduction.getEx5();
    rq::RValue value = this->surveyRValue(scope, ex5, dest);
    if (!value.getIsOk()) {
      context.discardExpression(ex5);
      return rq::OutAst::makeError();
    }
    const llvm::APInt &integer = this->_getInteger(value.getHandle());
    llvm::SmallString<32> text;
    integer.toString(text, 10, type.getType().getIsSigned());
    context.logMessage(text);
    this->discardTemporary(value);
    context.discardExpression(ex5);
    return rq::OutAst::makeOk(rq::Forest{});
  }
  default:
    RQ_UNHANDLED_ERROR("unsupported global statement in generation");
  }
}

void Generator::validateModifiers(rq::ModifierFuseFlags found,
                                  rq::ModifierFuseFlags allowed) {
  if (!rq::getHasAll(allowed, found)) {
    RQ_UNHANDLED_ERROR("modifier is not allowed here");
  }
  using M = rq::ModifierFuseFlags;
  if (rq::getHasSome(found, M::EAGER_MODIFIER_MASK) &&
      rq::getHasSome(found, M::LAZY_MODIFIER_MASK)) {
    RQ_UNHANDLED_ERROR("conflicting eager and lazy modifiers");
  }
}

rq::Modifiers Generator::surveyModifiers(rq::SymbolTable &,
                                         const rq::Expression &ex4,
                                         rq::ModifierFactory &mods) {
  using K = rq::Keyword;
  for (const rq::Expression &ascribed_ex4 :
       ex4.getInclusiveFirstBranchSubrange()) {
    if (ascribed_ex4.getKeyword() != K::ASCRIBE_MODIFIER) {
      return rq::Modifiers::makeUnascribed(ascribed_ex4);
    }
    const rq::Expression &unascribed_ex4 = ascribed_ex4.getBranch();
    for (const rq::Expression &modifier_ex4 :
         unascribed_ex4.getNextSubrange()) {
      rq::Keyword keyword = modifier_ex4.getKeyword();
      const rq::Expression *attachment_ex4_ptr = nullptr;
      if (keyword == K::INSTANTIATE_MODIFIER_ATTACHMENT) {
        const rq::Expression &kind_ex4 = modifier_ex4.getBranch();
        keyword = kind_ex4.getKeyword();
        attachment_ex4_ptr = kind_ex4.getNextPtr();
      }
      if (rq::getHasNone(rq::getInfoFlags(keyword),
                         rq::KeywordInfoFlags::MODIFIER)) {
        RQ_UNHANDLED_ERROR("expected a modifier");
      }
      rq::ModifierKind kind = rq::getModifierKind(keyword);
      if (!mods.addFlag(kind, modifier_ex4, attachment_ex4_ptr)) {
        RQ_UNHANDLED_ERROR("duplicate or conflicting modifier");
      }
    }
  }
  RQ_UNREACHABLE();
}

rq::OutAst Generator::surveyAssignment(rq::SymbolTable &scope,
                                       const rq::Expression &ex4,
                                       const rq::Expression &ascribed_ex4,
                                       rq::ModifierFactory &mods) {
  using K = rq::Keyword;
  using M = rq::ModifierFuseFlags;
  rq::Context &context = this->getContext();
  const rq::Expression &left_ex4 = ex4.getBranch();
  const rq::Expression &right_ex4 = left_ex4.getNext();
  rq::Modifiers left_result = this->surveyModifiers(scope, left_ex4, mods);
  if (left_result.getHasError()) {
    return rq::OutAst::makeError();
  }
  const rq::Expression &binding_ex4 = left_result.getUnascribedEx4();
  if (binding_ex4.getKeyword() != K::BINDING) {
    RQ_UNHANDLED_ERROR("expected a global binding");
  }
  const rq::Expression &ascribed_name_ex4 = binding_ex4.getBranch();
  rq::Modifiers name_result =
      this->surveyModifiers(scope, ascribed_name_ex4, mods);
  if (name_result.getHasError()) {
    return rq::OutAst::makeError();
  }
  const rq::Expression &name_ex4 = name_result.getUnascribedEx4();
  if (name_ex4.getKeyword() != K::IDENTIFIER_LITERAL) {
    RQ_UNHANDLED_ERROR("unable to evaluate global binding name");
  }
  rq::Name name{name_ex4.getLiteralText()};
  rq::Module &module = rq::dereferencePtr(scope.getModulePtr());
  M flags = mods.getFuseFlags();
  this->validateModifiers(flags, ~M::NONE);
  if (mods.getHasLazyModifiers()) {
    rq::LazyVariableOverload &variable = context.acquireLazyVariableOverload();
    variable.setName(name);
    variable.setModule(module);
    variable.setContainer(scope);
    variable.setHostTable(scope);
    rq::Expression &initializer_ex5 = context.copyExpression(ex4);
    variable.setExpression(initializer_ex5);
    variable.setState(rq::LazyState::SURVEYED);
    variable.setModifierFuseFlags(flags | M::LAZY);
    scope.addMember(context, name, variable);
    rq::Expression &ex5 = context.acquireExpression();
    ex5.setKeyword(K::DECLARATION_LITERAL);
    ex5.setSource(ascribed_ex4);
    ex5.setIsStatement();
    ex5.setDeclaration(variable);
    return rq::OutAst::makeOk(rq::Forest{ex5});
  }
  rq::LValue lvalue = this->surveyLValue(scope, name_ex4, mods);
  if (!lvalue.getIsOk()) {
    return rq::OutAst::makeError();
  }
  rq::EagerVariable &variable = llvm::cast<rq::EagerVariable>(lvalue.getDest());
  if (llvm::isa<rq::PreEagerVariable>(variable)) {
    const rq::Expression &type_ex4 = ascribed_name_ex4.getNext();
    rq::Symbol &bound = this->_surveyBindingType(scope, type_ex4, mods);
    rq::Deduction deduction = this->surveyDeduction(scope, right_ex4, mods);
    if (deduction.getHasError()) {
      return rq::OutAst::makeError();
    }
    rq::QualifiedType &type =
        this->_resolveBindingType(bound, deduction.getType());
    rq::PreEagerVariable &pre = llvm::cast<rq::PreEagerVariable>(variable);
    pre.setType(type);
    rq::Destination dest = rq::Destination::makeVarDestination(type, pre);
    rq::Expression &ex5 = deduction.getEx5();
    rq::RValue value = this->surveyRValue(scope, ex5, dest);
    if (!value.getIsOk()) {
      context.discardExpression(ex5);
      return rq::OutAst::makeError();
    }
    if (value.getIsTemp()) {
      pre.setValueHandle(value.takeTemporaryHandle());
    } else {
      const llvm::APInt &integer = this->_getInteger(value.getHandle());
      pre.setValueHandle(this->_makeInteger(integer));
    }
    scope.addMember(context, name, pre);
    context.discardExpression(ex5);
    return rq::OutAst::makeOk(rq::Forest{});
  }
  scope.addMember(context, name, variable);
  rq::Expression &ex5 = context.copyExpression(ascribed_ex4);
  return rq::OutAst::makeOk(rq::Forest{ex5});
}

rq::LValue Generator::surveyLValue(rq::SymbolTable &scope,
                                   const rq::Expression &ex4,
                                   rq::ModifierFactory &mods) {
  using M = rq::ModifierFuseFlags;
  rq::Context &context = this->getContext();
  rq::Name name{ex4.getLiteralText()};
  rq::NodeListRef<rq::TableMember> members = scope.lookupList(name);
  if (!members.getIsEmpty()) {
    RQ_UNHANDLED_ERROR("global name is already declared");
  }
  M flags = mods.getFuseFlags();
  rq::EagerVariable *variable_ptr = nullptr;
  if (mods.getHasSome(M::POST)) {
    variable_ptr = &context.acquirePostEagerVariable();
  } else {
    if (this->_pre_scopes.empty() ||
        this->_pre_scopes.back()._scope_ptr != &scope) {
      RQ_UNHANDLED_ERROR("pre variable requires the active scope");
    }
    flags |= M::PRE;
    variable_ptr = &this->_pre_local_stack.emplace<rq::PreEagerVariable>();
  }
  rq::EagerVariable &variable = rq::dereferencePtr(variable_ptr);
  variable.setName(name);
  variable.setModule(rq::dereferencePtr(scope.getModulePtr()));
  variable.setContainer(scope);
  variable.setHost(scope);
  variable.setModifierFuseFlags(flags | M::EAGER);
  return rq::LValue::makeBinding(variable);
}

rq::Deduction Generator::surveyDeduction(rq::SymbolTable &scope,
                                         const rq::Expression &ex4,
                                         rq::ModifierFactory &) {
  using K = rq::Keyword;
  switch (ex4.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

    // LITERALS
  case K::INTEGER_LITERAL:
    return this->_makeDeduction(ex4,
                                this->getContext().acquireIntegerLiteralType());
  case K::FLOAT_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::STRING_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::CODEUNIT_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::IDENTIFIER_LITERAL: {
    rq::Entity &entity = this->_lookupSingleName(scope, ex4);
    if (llvm::isa<rq::PreEagerVariable>(entity)) {
      rq::PreEagerVariable &variable = llvm::cast<rq::PreEagerVariable>(entity);
      rq::QualifiedType &type = rq::dereferencePtr(variable.getTypePtr());
      rq::Expression &ex5 = this->getContext().copyExpression(ex4);
      return rq::Deduction::makeType(ex5, type);
    }
    if (!llvm::isa<rq::Symbol>(entity)) {
      RQ_UNHANDLED_ERROR("identifier does not name a symbol");
    }
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  }
  case K::DECLARATION_LITERAL:
    RQ_UNREACHABLE();
  case K::SEMANTIC_LITERAL:
    RQ_TODO_IMPLEMENTATION();

    // ERRORS
  case K::ERROR:
    RQ_UNREACHABLE();

    // SITUATIONAL
  case K::UNSITUATED_PARENTHESIS_GROUP:
    RQ_UNREACHABLE();
  case K::UNSITUATED_EQUAL_OPERATOR:
    RQ_UNREACHABLE();
  case K::UNSITUATED_ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::UNSITUATED_ASCRIBE_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::UNSITUATED_TRAIN:
    RQ_UNREACHABLE();

    // LOGICAL
  case K::LOGICAL_AND:
    RQ_TODO_IMPLEMENTATION();
  case K::LOGICAL_OR:
    RQ_TODO_IMPLEMENTATION();
  case K::LOGICAL_COMPLEMENT:
    RQ_TODO_IMPLEMENTATION();

    // COMPARISON
  case K::GREATER:
    RQ_TODO_IMPLEMENTATION();
  case K::GREATER_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::LESS:
    RQ_TODO_IMPLEMENTATION();
  case K::LESS_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::NOT_EQUAL:
    RQ_TODO_IMPLEMENTATION();

    // APPLY
  case K::EXTEND:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_EXTENSION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_CONFORMITY:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_REALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_ADAPTION:
    RQ_TODO_IMPLEMENTATION();
  case K::BINDING:
    RQ_TODO_IMPLEMENTATION();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF:
    RQ_TODO_IMPLEMENTATION();

    // JUXTAPOSITIONAL
  case K::CONCATENATE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_JUXT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_JUXT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_TRIP:
    RQ_TODO_IMPLEMENTATION();
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();

    // ARITHMETIC
  case K::ADD:
    [[fallthrough]];
  case K::SUBTRACT:
    [[fallthrough]];
  case K::MULTIPLY:
    [[fallthrough]];
  case K::DIVIDE:
    [[fallthrough]];
  case K::MODULUS:
    [[fallthrough]];
  case K::WRAPPING_ADD:
    [[fallthrough]];
  case K::WRAPPING_SUBTRACT:
    [[fallthrough]];
  case K::WRAPPING_MULTIPLY:
    [[fallthrough]];
  case K::SATURATING_ADD:
    [[fallthrough]];
  case K::SATURATING_SUBTRACT:
    [[fallthrough]];
  case K::SATURATING_MULTIPLY: {
    rq::QualifiedType &type = this->_deduceIntegerMathType(scope, ex4);
    rq::Expression &ex5 = this->getContext().copyExpression(ex4);
    return rq::Deduction::makeType(ex5, type);
  }
  case K::NEGATE:
    RQ_TODO_IMPLEMENTATION();

    // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    RQ_TODO_IMPLEMENTATION();

    // BITWISE
  case K::BITWISE_OR:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_AND:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_XOR:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_COMPLEMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_SHIFT_LEFT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_SHIFT_RIGHT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_ROTATE_LEFT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_ROTATE_RIGHT:
    RQ_TODO_IMPLEMENTATION();

    // MEMORY
  case K::ASSIGN:
    RQ_UNREACHABLE();
  case K::INDETERMINATE_ASSIGN:
    RQ_UNREACHABLE();
  case K::SPLIT:
    RQ_UNREACHABLE();
  case K::RVALUE_LABEL:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC_PARAMETER:
    RQ_UNREACHABLE();
  case K::CONTENT:
    RQ_UNREACHABLE();
  case K::CONTENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CALL:
    RQ_TODO_IMPLEMENTATION();
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    RQ_UNREACHABLE();

    // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_ARRAY:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_REF:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PTR:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_SLICE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_SPLIT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_GENERIC:
    RQ_TODO_IMPLEMENTATION();

    // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

    // BRACES
  case K::INSTANTIATE_TUPLE:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMED_ELEMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_LAYOUT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZE:
    RQ_TODO_IMPLEMENTATION();

    // PROCS
  case K::NAMED_ARGUMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SIGNATURE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PLACEMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_COMPOSITION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PARAMETER:
    RQ_TODO_IMPLEMENTATION();
  case K::DEFAULT_VALUE_PARAMETER:
    RQ_UNREACHABLE();
  case K::PROC:
    RQ_UNREACHABLE();
  case K::IMPLEMENT_PROC:
    RQ_UNREACHABLE();
  case K::USE_PROC:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR:
    RQ_UNREACHABLE();
  case K::LAYOUT_CONSTRUCTOR:
    RQ_UNREACHABLE();

    // CONTROL FLOW
  case K::RETURN:
    RQ_UNREACHABLE();

    // DECLARED TYPES
  case K::CLASS:
    RQ_UNREACHABLE();
  case K::ENUM:
    RQ_UNREACHABLE();
  case K::INTERFACE:
    RQ_UNREACHABLE();
  case K::ADAPTER:
    RQ_UNREACHABLE();
  case K::VARIANT:
    RQ_UNREACHABLE();

    // VALUES
  case K::ARRAY:
    RQ_TODO_IMPLEMENTATION();
  case K::TRUE:
    RQ_TODO_IMPLEMENTATION();
  case K::FALSE:
    RQ_TODO_IMPLEMENTATION();
  case K::CALLSITE:
    RQ_TODO_IMPLEMENTATION();

    // BUILTIN TYPES
  case K::SEQUENCE_CONDITION_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::SEQUENCE_STEP_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::INTEGER_LITERAL_TYPE:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::FLOAT_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::STRING_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::CODEUNIT_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::UNKNOWN:
    RQ_TODO_IMPLEMENTATION();
  case K::INFERENCE:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::EXPRESSION:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPRESSION_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::SYMBOL_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::VOID:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::NO_RETURN:
    RQ_TODO_IMPLEMENTATION();
  case K::BOOL:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::HALF:
    RQ_TODO_IMPLEMENTATION();
  case K::SINGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::DOUBLE:
    RQ_TODO_IMPLEMENTATION();
  case K::QUADRUPLE:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY16:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY32:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY64:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY128:
    RQ_TODO_IMPLEMENTATION();
  case K::BFLOAT16:
    RQ_TODO_IMPLEMENTATION();
  case K::SINT:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::UINT:
    return this->_makeDeduction(ex4, this->getContext().acquireAnyConcept());
  case K::FSINT:
    RQ_TODO_IMPLEMENTATION();
  case K::FUINT:
    RQ_TODO_IMPLEMENTATION();
  case K::LSINT:
    RQ_TODO_IMPLEMENTATION();
  case K::LUINT:
    RQ_TODO_IMPLEMENTATION();
  case K::SSIZE:
    RQ_TODO_IMPLEMENTATION();
  case K::USIZE:
    RQ_TODO_IMPLEMENTATION();
  case K::SINDEX:
    RQ_TODO_IMPLEMENTATION();
  case K::UINDEX:
    RQ_TODO_IMPLEMENTATION();
  case K::CHAR:
    RQ_TODO_IMPLEMENTATION();
  case K::ASCII:
    RQ_TODO_IMPLEMENTATION();
  case K::UTF8:
    RQ_TODO_IMPLEMENTATION();

    // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::FIRST_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC_ARGUMENTS:
    RQ_TODO_IMPLEMENTATION();

    // SCOPES
  case K::IF:
    RQ_UNREACHABLE();
  case K::ELSE_IF:
    RQ_UNREACHABLE();
  case K::ELSE:
    RQ_UNREACHABLE();
  case K::SWITCH:
    RQ_UNREACHABLE();
  case K::CASE:
    RQ_UNREACHABLE();
  case K::MATCH:
    RQ_UNREACHABLE();
  case K::ARM:
    RQ_UNREACHABLE();
  case K::TRY:
    RQ_UNREACHABLE();
  case K::CATCH:
    RQ_UNREACHABLE();
  case K::FOR:
    RQ_UNREACHABLE();
  case K::WHILE:
    RQ_UNREACHABLE();
  case K::SCOPE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_IF:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_ELSE_IF:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_ELSE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_SWITCH:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_CASE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_FOR:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_WHILE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_SCOPE:
    RQ_UNREACHABLE();
  case K::FOLD:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_FOLD:
    RQ_UNREACHABLE();
  case K::CHECK_GLOBAL:
    RQ_TODO_IMPLEMENTATION();
  case K::CHECK_FRAME:
    RQ_TODO_IMPLEMENTATION();
  case K::VALIDATE:
    RQ_TODO_IMPLEMENTATION();
  case K::BREAK:
    RQ_UNREACHABLE();
  case K::BREAK_OF:
    RQ_UNREACHABLE();
  case K::CONTINUE:
    RQ_UNREACHABLE();
  case K::CONTINUE_OF:
    RQ_UNREACHABLE();

    // RANGES
  case K::INSTANTIATE_SEQUENCE:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_FOREVER:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_LESS:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_LESS_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_GREATER:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_GREATER_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_NOT_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_NOTHING:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_DIVIDE:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_MODULUS:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_NOT_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_MULTIPLY:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_DIVIDE:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_MODULUS:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_MULTIPLY:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_MULTIPLY:
    RQ_UNREACHABLE();

    // ENTITY GRAPH
  case K::IMPORT:
    RQ_UNREACHABLE();
  case K::IMPORT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMESPACE:
    RQ_TODO_IMPLEMENTATION();
  case K::C:
    RQ_TODO_IMPLEMENTATION();

    // HINTS
  case K::DEV_PRINT:
    RQ_UNREACHABLE();
  case K::DEBUG_BREAK:
    RQ_UNREACHABLE();
  case K::ABORT:
    RQ_UNREACHABLE();
  case K::ASSERT:
    RQ_UNREACHABLE();
  case K::UNREACHABLE:
    RQ_UNREACHABLE();
  case K::ASSUME:
    RQ_UNREACHABLE();

    // MODIFIERS
  case K::NO_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR:
    RQ_TODO_IMPLEMENTATION();
  case K::INITS:
    RQ_TODO_IMPLEMENTATION();
  case K::RESIDENT:
    RQ_TODO_IMPLEMENTATION();
  case K::FLANK:
    RQ_TODO_IMPLEMENTATION();
  case K::TRANSPARENT:
    RQ_TODO_IMPLEMENTATION();
  case K::OPAQUE:
    RQ_TODO_IMPLEMENTATION();
  case K::PRIVATE:
    RQ_TODO_IMPLEMENTATION();
  case K::PUBLIC:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERNAL:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPORT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUTABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::PARTIALLY_MUTABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTANT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY:
    RQ_TODO_IMPLEMENTATION();
  case K::POST:
    RQ_TODO_IMPLEMENTATION();
  case K::PRE:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUMERATOR:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::RUNTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::COMTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::ANYTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::PRESET:
    RQ_TODO_IMPLEMENTATION();
  case K::SINGLETON:
    RQ_TODO_IMPLEMENTATION();
  case K::CAPTURE:
    RQ_TODO_IMPLEMENTATION();
  case K::LINKED:
    RQ_TODO_IMPLEMENTATION();
  case K::INLINE:
    RQ_TODO_IMPLEMENTATION();
  case K::PURE:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPURE:
    RQ_TODO_IMPLEMENTATION();
  case K::STANDARD_MANGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::MANGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::PAD:
    RQ_TODO_IMPLEMENTATION();
  case K::PACK:
    RQ_TODO_IMPLEMENTATION();
  case K::EQUIVOCAL:
    RQ_TODO_IMPLEMENTATION();
  case K::LIKELY:
    RQ_TODO_IMPLEMENTATION();
  case K::UNLIKELY:
    RQ_TODO_IMPLEMENTATION();
  case K::SUPPORTED:
    RQ_TODO_IMPLEMENTATION();
  case K::DEPRECIATED:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPERIMENTAL:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVEABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::COPYABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::INVARIADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::BEST_LOCATION:
    RQ_TODO_IMPLEMENTATION();
  case K::LOCATION:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRAINT:
    RQ_TODO_IMPLEMENTATION();
  case K::MANUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::AUTO:
    RQ_TODO_IMPLEMENTATION();
  case K::DIRECT:
    RQ_TODO_IMPLEMENTATION();
  case K::VIRTUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::REQUIRE:
    RQ_TODO_IMPLEMENTATION();
  case K::ENSURE:
    RQ_TODO_IMPLEMENTATION();

    // QUALIFIERS
  case K::NO_MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARTIAL_MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_VOLATILE:
    RQ_TODO_IMPLEMENTATION();
  case K::VOLATILE:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_ATOMIC:
    RQ_TODO_IMPLEMENTATION();
  case K::ATOMIC:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_NULL_TERMINATE:
    RQ_TODO_IMPLEMENTATION();
  case K::NULL_TERMINATE:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_MARGIN:
    RQ_TODO_IMPLEMENTATION();
  case K::MARGIN:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_THROWS:
    RQ_TODO_IMPLEMENTATION();
  case K::THROWS:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_UNINIT:
    RQ_TODO_IMPLEMENTATION();
  case K::UNINIT:
    RQ_TODO_IMPLEMENTATION();

    // REFLECTIONS
  case K::MODULE:
    RQ_TODO_IMPLEMENTATION();
  case K::MODULE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::MEMBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::LINE:
    RQ_UNREACHABLE();
  case K::LINE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::COLUMN:
    RQ_UNREACHABLE();
  case K::COLUMN_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTRUCTOR:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTRUCTOR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEKER:
    RQ_TODO_IMPLEMENTATION();
  case K::PEEKER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    RQ_UNREACHABLE();
  case K::CONSUMER:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSUMER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBER:
    RQ_TODO_IMPLEMENTATION();
  case K::PROBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    RQ_UNREACHABLE();
  case K::ITERATOR:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATOR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::THROW:
    RQ_UNREACHABLE();
  case K::THROW_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PASS:
    RQ_UNREACHABLE();
  case K::PASS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SCOPE_WITH_UID:
    RQ_UNREACHABLE();
  case K::SCOPE_WITH_UID_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    RQ_TODO_IMPLEMENTATION();

    // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COMTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::RUNTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANYTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ROUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FIGURATIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REFLECTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FITTING_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::STANDARD_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SCALED_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::UNSIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EXACT_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LEAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BFLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SUBSYMBOL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARRAY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REF_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PTR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SLICE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPLIT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MODULE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPORT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PORTAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONFORMITY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TRIP_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::JUXT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_INTERVAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_DECLARATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUMERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::POST_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAYOUT_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_LIST_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAYOUT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PLACEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COMPOSITION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SYMBOL_TABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMESPACE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ELSE_IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ELSE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SWITCH_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CASE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FOR_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SCOPE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ATTRIBUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONTAINER_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VISIBILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ACCESS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUTABILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::DIALECT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TENURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLOSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LINKAGE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MANGLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PACK_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COPYABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::OFFSET_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::DEDUCTION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REQUIRE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUT_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VOLATILE_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ATOMIC_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MARGIN_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::THROWS_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();

  case K::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

rq::Deduction Generator::_makeDeduction(const rq::Expression &ex4,
                                        rq::Symbol &type) {
  rq::Context &context = this->getContext();
  rq::QualifiedType &qualified =
      context.acquireQualifiedType(type, rq::QualifierFuseFlags::NONE, 0);
  rq::Expression &ex5 = context.copyExpression(ex4);
  return rq::Deduction::makeType(ex5, qualified);
}

rq::Symbol &Generator::_surveyBindingType(rq::SymbolTable &scope,
                                          const rq::Expression &type_ex4,
                                          rq::ModifierFactory &mods) {
  rq::Context &context = this->getContext();
  rq::Deduction deduction = this->surveyDeduction(scope, type_ex4, mods);
  if (deduction.getHasError()) {
    RQ_UNHANDLED_ERROR("unable to deduce binding type expression");
  }
  rq::Expression &ex5 = deduction.getEx5();
  rq::QualifiedType &type = deduction.getType();
  if (&type.getType() != &context.acquireAnyConcept()) {
    RQ_UNHANDLED_ERROR("binding type expression must evaluate to a symbol");
  }
  rq::Destination dest = rq::Destination::makeTempDestination(type);
  rq::RValue value = this->surveyRValue(scope, ex5, dest);
  if (!value.getIsOk()) {
    RQ_UNHANDLED_ERROR("unable to evaluate binding type expression");
  }
  rq::SeeMultiHandle handle = value.takeTemporaryHandle();
  rq::SeeValue &item = rq::dereferencePtr(handle.getItemPtr(0));
  rq::Entity &entity =
      rq::dereferencePtr(item.get<rq::EntityValue>().entity_ptr);
  item.destroy<rq::EntityValue>();
  std::destroy_at(&item);
  this->_see_value_arena.releaseSlots(handle);
  context.discardExpression(ex5);
  if (!llvm::isa<rq::Symbol>(entity) || !entity.getIsType()) {
    RQ_UNHANDLED_ERROR("binding type expression must name a type");
  }
  return llvm::cast<rq::Symbol>(entity);
}

rq::QualifiedType &Generator::_resolveBindingType(rq::Symbol &bound,
                                                  rq::QualifiedType &deduced) {
  using S = rq::SymbolKind;
  rq::Context &context = this->getContext();
  const bool infer = bound.getSymbolKind() == S::INFERENCE_TYPE;
  const bool integer_literal =
      deduced.getType().getSymbolKind() == S::INTEGER_LITERAL_TYPE;
  rq::QualifiedType *type_ptr = &deduced;
  if (infer && integer_literal) {
    type_ptr = &context.acquireQualifiedType(context.acquireSIntType(),
                                             rq::QualifierFuseFlags::NONE, 0);
  } else if (!infer) {
    type_ptr =
        &context.acquireQualifiedType(bound, rq::QualifierFuseFlags::NONE, 0);
    if (!integer_literal && type_ptr != &deduced) {
      RQ_UNHANDLED_ERROR("implicit numeric conversions are not allowed");
    }
  }
  rq::QualifiedType &type = rq::dereferencePtr(type_ptr);
  switch (type.getType().getSymbolKind()) {
  case S::SINT_TYPE:
    [[fallthrough]];
  case S::UINT_TYPE:
    [[fallthrough]];
  case S::SCALED_SINT_TYPE:
    [[fallthrough]];
  case S::SCALED_UINT_TYPE:
    return type;
  default:
    RQ_UNHANDLED_ERROR("unsupported type in global pre binding");
  }
}

rq::RValue Generator::surveyRValue(rq::SymbolTable &scope, rq::Expression &ex5,
                                   rq::Destination &dest) {
  using K = rq::Keyword;
  switch (ex5.getKeyword()) {
  case K::NONE:
    RQ_UNREACHABLE();

    // LITERALS
  case K::INTEGER_LITERAL: {
    rq::Context &context = this->getContext();
    const rq::QualifiedType &type = dest.getType();
    const bool is_signed = type.getType().getIsSigned();
    llvm::APSInt integer(context.getDepth(type), !is_signed);
    const rq::NumericResultCode code =
        rq::getNumericValue(ex5.getLiteralText(), integer);
    if (code == rq::NumericResultCode::ERROR_TERM_TOO_BIG) {
      RQ_UNHANDLED_ERROR("integer literal does not fit destination type");
    }
    if (code != rq::NumericResultCode::OK) {
      RQ_UNHANDLED_ERROR("invalid integer literal");
    }
    this->_setIntegerLiteral(ex5, integer, is_signed);
    rq::SeeMultiHandle handle = this->_makeInteger(std::move(integer));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::FLOAT_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::STRING_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::CODEUNIT_LITERAL:
    RQ_TODO_IMPLEMENTATION();
  case K::IDENTIFIER_LITERAL: {
    rq::Entity &entity = this->_lookupSingleName(scope, ex5);
    if (!llvm::isa<rq::PreEagerVariable>(entity)) {
      if (!llvm::isa<rq::Symbol>(entity)) {
        RQ_UNHANDLED_ERROR("identifier does not name a symbol");
      }
      rq::Context &context = this->getContext();
      if (&dest.getType().getType() != &context.acquireAnyConcept()) {
        RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
      }
      rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
      rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
      rq::EntityValue &value = item.construct<rq::EntityValue>();
      value.entity_ptr = &entity;
      context.discardExpressionForest(ex5.resolve(entity));
      return rq::RValue::makeTemporary(ex5, handle);
    }
    const rq::PreEagerVariable &variable =
        llvm::cast<rq::PreEagerVariable>(entity);
    const rq::QualifiedType &source_type =
        rq::dereferencePtr(variable.getTypePtr());
    if (&source_type != &dest.getType()) {
      RQ_UNHANDLED_ERROR("implicit numeric conversions are not allowed");
    }
    const rq::SeeMultiHandle handle = variable.getValueHandle();
    this->getContext().discardExpressionForest(ex5.resolve(entity));
    return rq::RValue::makeBorrowed(ex5, handle);
  }
  case K::DECLARATION_LITERAL:
    RQ_UNREACHABLE();
  case K::SEMANTIC_LITERAL:
    RQ_TODO_IMPLEMENTATION();

    // ERRORS
  case K::ERROR:
    RQ_UNREACHABLE();

    // SITUATIONAL
  case K::UNSITUATED_PARENTHESIS_GROUP:
    RQ_UNREACHABLE();
  case K::UNSITUATED_EQUAL_OPERATOR:
    RQ_UNREACHABLE();
  case K::UNSITUATED_ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::UNSITUATED_ASCRIBE_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::UNSITUATED_TRAIN:
    RQ_UNREACHABLE();

    // LOGICAL
  case K::LOGICAL_AND:
    RQ_TODO_IMPLEMENTATION();
  case K::LOGICAL_OR:
    RQ_TODO_IMPLEMENTATION();
  case K::LOGICAL_COMPLEMENT:
    RQ_TODO_IMPLEMENTATION();

    // COMPARISON
  case K::GREATER:
    RQ_TODO_IMPLEMENTATION();
  case K::GREATER_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::LESS:
    RQ_TODO_IMPLEMENTATION();
  case K::LESS_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::NOT_EQUAL:
    RQ_TODO_IMPLEMENTATION();

    // APPLY
  case K::EXTEND:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_EXTENSION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_CONFORMITY:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_REALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_ADAPTION:
    RQ_TODO_IMPLEMENTATION();
  case K::BINDING:
    RQ_TODO_IMPLEMENTATION();
  case K::UPBINDING:
    RQ_UNREACHABLE();
  case K::ASCRIBE_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::ASCRIBE_MODIFIER:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_MODIFIER_ATTACHMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_QUALIFIER_ATTACHMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::AS_IDENTIFIER:
    RQ_UNREACHABLE();
  case K::AS_IDENTIFIER_OF:
    RQ_TODO_IMPLEMENTATION();

    // JUXTAPOSITIONAL
  case K::CONCATENATE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_JUXT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_JUXT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::JUXT_RANGE:
    RQ_UNREACHABLE();
  case K::JUXT_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_TRIP:
    RQ_TODO_IMPLEMENTATION();
  case K::TRIP_RANGE:
    RQ_UNREACHABLE();
  case K::TRIP_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();

    // ARITHMETIC
  case K::ADD:
    [[fallthrough]];
  case K::SUBTRACT:
    [[fallthrough]];
  case K::MULTIPLY:
    [[fallthrough]];
  case K::DIVIDE:
    [[fallthrough]];
  case K::MODULUS:
    [[fallthrough]];
  case K::WRAPPING_ADD:
    [[fallthrough]];
  case K::WRAPPING_SUBTRACT:
    [[fallthrough]];
  case K::WRAPPING_MULTIPLY:
    [[fallthrough]];
  case K::SATURATING_ADD:
    [[fallthrough]];
  case K::SATURATING_SUBTRACT:
    [[fallthrough]];
  case K::SATURATING_MULTIPLY: {
    rq::Context &context = this->getContext();
    rq::QualifiedType &type = dest.getType();
    rq::Destination operand_dest = rq::Destination::makeTempDestination(type);
    const bool is_signed = type.getType().getIsSigned();
    const rq::Keyword keyword = ex5.getKeyword();
    rq::Expression &first_ex5 = ex5.getBranch();
    rq::RValue first = this->surveyRValue(scope, first_ex5, operand_dest);
    if (!first.getIsOk()) {
      return rq::RValue::makeError();
    }
    llvm::APInt result = this->_getInteger(first.getHandle());
    this->discardTemporary(first);
    for (rq::Expression &operand_ex5 : first_ex5.getNextSubrange()) {
      rq::RValue operand = this->surveyRValue(scope, operand_ex5, operand_dest);
      if (!operand.getIsOk()) {
        return rq::RValue::makeError();
      }
      const llvm::APInt &integer = this->_getInteger(operand.getHandle());
      bool overflow = false;
      switch (keyword) {
      case K::ADD:
        if (is_signed) {
          result = result.sadd_ov(integer, overflow);
        } else {
          result = result.uadd_ov(integer, overflow);
        }
        break;
      case K::SUBTRACT:
        if (is_signed) {
          result = result.ssub_ov(integer, overflow);
        } else {
          result = result.usub_ov(integer, overflow);
        }
        break;
      case K::MULTIPLY:
        if (is_signed) {
          result = result.smul_ov(integer, overflow);
        } else {
          result = result.umul_ov(integer, overflow);
        }
        break;
      case K::DIVIDE:
        if (integer.isZero()) {
          RQ_UNHANDLED_ERROR("integer division by zero");
        }
        if (is_signed) {
          result = result.sdiv_ov(integer, overflow);
        } else {
          result = result.udiv(integer);
        }
        break;
      case K::MODULUS:
        if (integer.isZero()) {
          RQ_UNHANDLED_ERROR("integer modulus by zero");
        }
        if (is_signed) {
          result = result.srem(integer);
        } else {
          result = result.urem(integer);
        }
        break;
      case K::WRAPPING_ADD:
        result = result + integer;
        break;
      case K::WRAPPING_SUBTRACT:
        result = result - integer;
        break;
      case K::WRAPPING_MULTIPLY:
        result = result * integer;
        break;
      case K::SATURATING_ADD:
        if (is_signed) {
          result = result.sadd_sat(integer);
        } else {
          result = result.uadd_sat(integer);
        }
        break;
      case K::SATURATING_SUBTRACT:
        if (is_signed) {
          result = result.ssub_sat(integer);
        } else {
          result = result.usub_sat(integer);
        }
        break;
      case K::SATURATING_MULTIPLY:
        if (is_signed) {
          result = result.smul_sat(integer);
        } else {
          result = result.umul_sat(integer);
        }
        break;
      default:
        RQ_UNREACHABLE();
      }
      this->discardTemporary(operand);
      if (overflow) {
        RQ_UNHANDLED_ERROR("integer arithmetic overflow");
      }
    }
    rq::Expression *operand_ex5_ptr = ex5.popBranchPtr();
    while (operand_ex5_ptr != nullptr) {
      rq::Expression &operand_ex5 = rq::dereferencePtr(operand_ex5_ptr);
      operand_ex5_ptr = operand_ex5.popNextPtr();
      context.discardExpression(operand_ex5);
    }
    this->_setIntegerLiteral(ex5, result, is_signed);
    rq::SeeMultiHandle handle = this->_makeInteger(std::move(result));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::NEGATE:
    RQ_TODO_IMPLEMENTATION();

    // CASTS
  case K::AS:
    RQ_UNREACHABLE();
  case K::AS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OF:
    RQ_UNREACHABLE();
  case K::OF_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CAST:
    RQ_UNREACHABLE();
  case K::CAST_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_CAST:
    RQ_UNREACHABLE();
  case K::BITWISE_CAST_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_CAST:
    RQ_UNREACHABLE();
  case K::SIGNATURE_CAST_OF:
    RQ_TODO_IMPLEMENTATION();

    // BITWISE
  case K::BITWISE_OR:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_AND:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_XOR:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_COMPLEMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_SHIFT_LEFT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_SHIFT_RIGHT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_ROTATE_LEFT:
    RQ_TODO_IMPLEMENTATION();
  case K::BITWISE_ROTATE_RIGHT:
    RQ_TODO_IMPLEMENTATION();

    // MEMORY
  case K::ASSIGN:
    RQ_UNREACHABLE();
  case K::INDETERMINATE_ASSIGN:
    RQ_UNREACHABLE();
  case K::SPLIT:
    RQ_UNREACHABLE();
  case K::RVALUE_LABEL:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC_PARAMETER:
    RQ_UNREACHABLE();
  case K::CONTENT:
    RQ_UNREACHABLE();
  case K::CONTENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PTR:
    RQ_UNREACHABLE();
  case K::PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SLICE:
    RQ_UNREACHABLE();
  case K::SLICE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_PTR:
    RQ_UNREACHABLE();
  case K::PROC_PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::REF:
    RQ_UNREACHABLE();
  case K::REF_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DATA_PTR:
    RQ_UNREACHABLE();
  case K::DATA_PTR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVE:
    RQ_UNREACHABLE();
  case K::MOVE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TAKE:
    RQ_UNREACHABLE();
  case K::TAKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TO:
    RQ_UNREACHABLE();
  case K::TO_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CALL:
    RQ_TODO_IMPLEMENTATION();
  case K::EMPLACE:
    RQ_UNREACHABLE();
  case K::EMPLACE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INVOKE:
    RQ_UNREACHABLE();
  case K::INVOKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::COMPOSE:
    RQ_UNREACHABLE();
  case K::COMPOSE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DECOMPOSE:
    RQ_UNREACHABLE();
  case K::DECOMPOSE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPT:
    RQ_UNREACHABLE();
  case K::ADAPT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INIT:
    RQ_UNREACHABLE();
  case K::INIT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::INPLACE_DESTROY:
    RQ_UNREACHABLE();
  case K::INPLACE_DESTROY_OF:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT:
    RQ_UNREACHABLE();
  case K::INPLACE_INIT_OF:
    RQ_UNREACHABLE();

    // SUBSYMBOL
  case K::INSTANTIATE_WRAP:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_ARRAY:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_REF:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PTR:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_SLICE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_SPLIT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_GENERIC:
    RQ_TODO_IMPLEMENTATION();

    // PARAMETER RULES
  case K::POSITIONAL_PARAMETERS_END:
    RQ_UNREACHABLE();
  case K::NONPOSITIONAL_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();
  case K::LOCKED_PARAMETERS_BEGIN:
    RQ_UNREACHABLE();

    // BRACES
  case K::INSTANTIATE_TUPLE:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMED_ELEMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_LAYOUT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZE:
    RQ_TODO_IMPLEMENTATION();

    // PROCS
  case K::NAMED_ARGUMENT:
    RQ_UNREACHABLE();
  case K::INSTANTIATE_SIGNATURE:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PLACEMENT:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_COMPOSITION:
    RQ_TODO_IMPLEMENTATION();
  case K::INSTANTIATE_PARAMETER:
    RQ_TODO_IMPLEMENTATION();
  case K::DEFAULT_VALUE_PARAMETER:
    RQ_UNREACHABLE();
  case K::PROC:
    RQ_UNREACHABLE();
  case K::IMPLEMENT_PROC:
    RQ_UNREACHABLE();
  case K::USE_PROC:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR:
    RQ_UNREACHABLE();
  case K::LAYOUT_CONSTRUCTOR:
    RQ_UNREACHABLE();

    // CONTROL FLOW
  case K::RETURN:
    RQ_UNREACHABLE();

    // DECLARED TYPES
  case K::CLASS:
    RQ_UNREACHABLE();
  case K::ENUM:
    RQ_UNREACHABLE();
  case K::INTERFACE:
    RQ_UNREACHABLE();
  case K::ADAPTER:
    RQ_UNREACHABLE();
  case K::VARIANT:
    RQ_UNREACHABLE();

    // VALUES
  case K::ARRAY:
    RQ_TODO_IMPLEMENTATION();
  case K::TRUE:
    RQ_TODO_IMPLEMENTATION();
  case K::FALSE:
    RQ_TODO_IMPLEMENTATION();
  case K::CALLSITE:
    RQ_TODO_IMPLEMENTATION();

    // BUILTIN TYPES
  case K::SEQUENCE_CONDITION_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::SEQUENCE_STEP_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::INTEGER_LITERAL_TYPE: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireIntegerLiteralType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::FLOAT_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::STRING_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::CODEUNIT_LITERAL_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::UNKNOWN:
    RQ_TODO_IMPLEMENTATION();
  case K::INFERENCE: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireInferenceType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::EXPRESSION:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPRESSION_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::SYMBOL_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::VOID: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireVoidType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::NO_RETURN:
    RQ_TODO_IMPLEMENTATION();
  case K::BOOL: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireBooleanType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::HALF:
    RQ_TODO_IMPLEMENTATION();
  case K::SINGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::DOUBLE:
    RQ_TODO_IMPLEMENTATION();
  case K::QUADRUPLE:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY16:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY32:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY64:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY128:
    RQ_TODO_IMPLEMENTATION();
  case K::BFLOAT16:
    RQ_TODO_IMPLEMENTATION();
  case K::SINT: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireSIntType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::UINT: {
    rq::Context &context = this->getContext();
    if (&dest.getType().getType() != &context.acquireAnyConcept()) {
      RQ_UNHANDLED_ERROR("symbol value requires an ANY destination");
    }
    rq::Symbol &symbol = context.acquireUIntType();
    rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
    rq::SeeValue &item = rq::dereferencePtr(handle.constructItem(0));
    rq::EntityValue &value = item.construct<rq::EntityValue>();
    value.entity_ptr = &symbol;
    context.discardExpressionForest(ex5.resolve(symbol));
    return rq::RValue::makeTemporary(ex5, handle);
  }
  case K::FSINT:
    RQ_TODO_IMPLEMENTATION();
  case K::FUINT:
    RQ_TODO_IMPLEMENTATION();
  case K::LSINT:
    RQ_TODO_IMPLEMENTATION();
  case K::LUINT:
    RQ_TODO_IMPLEMENTATION();
  case K::SSIZE:
    RQ_TODO_IMPLEMENTATION();
  case K::USIZE:
    RQ_TODO_IMPLEMENTATION();
  case K::SINDEX:
    RQ_TODO_IMPLEMENTATION();
  case K::UINDEX:
    RQ_TODO_IMPLEMENTATION();
  case K::CHAR:
    RQ_TODO_IMPLEMENTATION();
  case K::ASCII:
    RQ_TODO_IMPLEMENTATION();
  case K::UTF8:
    RQ_TODO_IMPLEMENTATION();

    // VARIADIC ARGUMENTS
  case K::VARIADIC_ARGUMENTS_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::FIRST_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::FIRST_VARIADIC_ARGUMENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NEXT_VARIADIC_ARGUMENT:
    RQ_UNREACHABLE();
  case K::NEXT_VARIADIC_ARGUMENT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC_ARGUMENTS:
    RQ_TODO_IMPLEMENTATION();

    // SCOPES
  case K::IF:
    RQ_UNREACHABLE();
  case K::ELSE_IF:
    RQ_UNREACHABLE();
  case K::ELSE:
    RQ_UNREACHABLE();
  case K::SWITCH:
    RQ_UNREACHABLE();
  case K::CASE:
    RQ_UNREACHABLE();
  case K::MATCH:
    RQ_UNREACHABLE();
  case K::ARM:
    RQ_UNREACHABLE();
  case K::TRY:
    RQ_UNREACHABLE();
  case K::CATCH:
    RQ_UNREACHABLE();
  case K::FOR:
    RQ_UNREACHABLE();
  case K::WHILE:
    RQ_UNREACHABLE();
  case K::SCOPE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_IF:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_ELSE_IF:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_ELSE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_SWITCH:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_CASE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_FOR:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_WHILE:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_SCOPE:
    RQ_UNREACHABLE();
  case K::FOLD:
    RQ_UNREACHABLE();
  case K::IDENTIFIED_FOLD:
    RQ_UNREACHABLE();
  case K::CHECK_GLOBAL:
    RQ_TODO_IMPLEMENTATION();
  case K::CHECK_FRAME:
    RQ_TODO_IMPLEMENTATION();
  case K::VALIDATE:
    RQ_TODO_IMPLEMENTATION();
  case K::BREAK:
    RQ_UNREACHABLE();
  case K::BREAK_OF:
    RQ_UNREACHABLE();
  case K::CONTINUE:
    RQ_UNREACHABLE();
  case K::CONTINUE_OF:
    RQ_UNREACHABLE();

    // RANGES
  case K::INSTANTIATE_SEQUENCE:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_FOREVER:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_LESS:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_LESS_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_GREATER:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_GREATER_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILST_NOT_EQUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_NOTHING:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_DIVIDE:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_MODULUS:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_WRAPPING_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_ADD:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_SUBTRACT:
    RQ_TODO_IMPLEMENTATION();
  case K::DO_SATURATING_MULTIPLY:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_LESS_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_GREATER_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_CONDITION_NOT_EQUAL:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_MULTIPLY:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_DIVIDE:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_MODULUS:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_WRAPPING_MULTIPLY:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_ADD:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_SUBTRACT:
    RQ_UNREACHABLE();
  case K::ARITHMETIC_SEQUENCE_STEP_SATURATING_MULTIPLY:
    RQ_UNREACHABLE();

    // ENTITY GRAPH
  case K::IMPORT:
    RQ_UNREACHABLE();
  case K::IMPORT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMESPACE:
    RQ_TODO_IMPLEMENTATION();
  case K::C:
    RQ_TODO_IMPLEMENTATION();

    // HINTS
  case K::DEV_PRINT:
    RQ_UNREACHABLE();
  case K::DEBUG_BREAK:
    RQ_UNREACHABLE();
  case K::ABORT:
    RQ_UNREACHABLE();
  case K::ASSERT:
    RQ_UNREACHABLE();
  case K::UNREACHABLE:
    RQ_UNREACHABLE();
  case K::ASSUME:
    RQ_UNREACHABLE();

    // MODIFIERS
  case K::NO_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR:
    RQ_TODO_IMPLEMENTATION();
  case K::INITS:
    RQ_TODO_IMPLEMENTATION();
  case K::RESIDENT:
    RQ_TODO_IMPLEMENTATION();
  case K::FLANK:
    RQ_TODO_IMPLEMENTATION();
  case K::TRANSPARENT:
    RQ_TODO_IMPLEMENTATION();
  case K::OPAQUE:
    RQ_TODO_IMPLEMENTATION();
  case K::PRIVATE:
    RQ_TODO_IMPLEMENTATION();
  case K::PUBLIC:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERNAL:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPORT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUTABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::PARTIALLY_MUTABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTANT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY:
    RQ_TODO_IMPLEMENTATION();
  case K::POST:
    RQ_TODO_IMPLEMENTATION();
  case K::PRE:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUMERATOR:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::RUNTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::COMTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::ANYTIME:
    RQ_TODO_IMPLEMENTATION();
  case K::PRESET:
    RQ_TODO_IMPLEMENTATION();
  case K::SINGLETON:
    RQ_TODO_IMPLEMENTATION();
  case K::CAPTURE:
    RQ_TODO_IMPLEMENTATION();
  case K::LINKED:
    RQ_TODO_IMPLEMENTATION();
  case K::INLINE:
    RQ_TODO_IMPLEMENTATION();
  case K::PURE:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPURE:
    RQ_TODO_IMPLEMENTATION();
  case K::STANDARD_MANGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::MANGLE:
    RQ_TODO_IMPLEMENTATION();
  case K::PAD:
    RQ_TODO_IMPLEMENTATION();
  case K::PACK:
    RQ_TODO_IMPLEMENTATION();
  case K::EQUIVOCAL:
    RQ_TODO_IMPLEMENTATION();
  case K::LIKELY:
    RQ_TODO_IMPLEMENTATION();
  case K::UNLIKELY:
    RQ_TODO_IMPLEMENTATION();
  case K::SUPPORTED:
    RQ_TODO_IMPLEMENTATION();
  case K::DEPRECIATED:
    RQ_TODO_IMPLEMENTATION();
  case K::EXPERIMENTAL:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVEABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::COPYABLE:
    RQ_TODO_IMPLEMENTATION();
  case K::INVARIADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC:
    RQ_TODO_IMPLEMENTATION();
  case K::BEST_LOCATION:
    RQ_TODO_IMPLEMENTATION();
  case K::LOCATION:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRAINT:
    RQ_TODO_IMPLEMENTATION();
  case K::MANUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::AUTO:
    RQ_TODO_IMPLEMENTATION();
  case K::DIRECT:
    RQ_TODO_IMPLEMENTATION();
  case K::VIRTUAL:
    RQ_TODO_IMPLEMENTATION();
  case K::REQUIRE:
    RQ_TODO_IMPLEMENTATION();
  case K::ENSURE:
    RQ_TODO_IMPLEMENTATION();

    // QUALIFIERS
  case K::NO_MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARTIAL_MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUT:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_VOLATILE:
    RQ_TODO_IMPLEMENTATION();
  case K::VOLATILE:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_ATOMIC:
    RQ_TODO_IMPLEMENTATION();
  case K::ATOMIC:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_NULL_TERMINATE:
    RQ_TODO_IMPLEMENTATION();
  case K::NULL_TERMINATE:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_MARGIN:
    RQ_TODO_IMPLEMENTATION();
  case K::MARGIN:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_THROWS:
    RQ_TODO_IMPLEMENTATION();
  case K::THROWS:
    RQ_TODO_IMPLEMENTATION();
  case K::NO_UNINIT:
    RQ_TODO_IMPLEMENTATION();
  case K::UNINIT:
    RQ_TODO_IMPLEMENTATION();

    // REFLECTIONS
  case K::MODULE:
    RQ_TODO_IMPLEMENTATION();
  case K::MODULE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::MEMBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BAKE:
    RQ_UNREACHABLE();
  case K::BAKE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::IGNORE:
    RQ_UNREACHABLE();
  case K::IGNORE_OF:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE:
    RQ_UNREACHABLE();
  case K::BYTE_SIZE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::BIT_DEPTH:
    RQ_UNREACHABLE();
  case K::BIT_DEPTH_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ELEMENT_COUNT:
    RQ_UNREACHABLE();
  case K::ELEMENT_COUNT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SNIPPET:
    RQ_UNREACHABLE();
  case K::SNIPPET_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NAME:
    RQ_UNREACHABLE();
  case K::NAME_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::LINE:
    RQ_UNREACHABLE();
  case K::LINE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::COLUMN:
    RQ_UNREACHABLE();
  case K::COLUMN_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::IS:
    RQ_UNREACHABLE();
  case K::IS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HOLDS:
    RQ_UNREACHABLE();
  case K::HOLDS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HAS_MEMBER:
    RQ_UNREACHABLE();
  case K::HAS_MEMBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::HAS:
    RQ_UNREACHABLE();
  case K::HAS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::GET:
    RQ_UNREACHABLE();
  case K::GET_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE:
    RQ_UNREACHABLE();
  case K::SIGNATURE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM:
    RQ_UNREACHABLE();
  case K::SYNONYM_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::AT:
    RQ_UNREACHABLE();
  case K::AT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTRUCTOR:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTRUCTOR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::DESTROY:
    RQ_UNREACHABLE();
  case K::DESTROY_OF:
    RQ_UNREACHABLE();
  case K::PEEKER:
    RQ_TODO_IMPLEMENTATION();
  case K::PEEKER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PEEK:
    RQ_UNREACHABLE();
  case K::PEEK_OF:
    RQ_UNREACHABLE();
  case K::CONSUMER:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSUMER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSUME:
    RQ_UNREACHABLE();
  case K::CONSUME_OF:
    RQ_UNREACHABLE();
  case K::PROBER:
    RQ_TODO_IMPLEMENTATION();
  case K::PROBER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PROBE:
    RQ_UNREACHABLE();
  case K::PROBE_OF:
    RQ_UNREACHABLE();
  case K::ITERATOR:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATOR_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATE:
    RQ_UNREACHABLE();
  case K::ITERATE_OF:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_VALUE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::UNDERLYING_TYPE:
    RQ_UNREACHABLE();
  case K::UNDERLYING_TYPE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::THROW:
    RQ_UNREACHABLE();
  case K::THROW_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PASS:
    RQ_UNREACHABLE();
  case K::PASS_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::REFLECT:
    RQ_UNREACHABLE();
  case K::REFLECT_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYMORPH:
    RQ_UNREACHABLE();
  case K::POLYMORPH_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SCOPE_WITH_UID:
    RQ_UNREACHABLE();
  case K::SCOPE_WITH_UID_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM_WITH_UID:
    RQ_UNREACHABLE();
  case K::SYNONYM_WITH_UID_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_RANGE:
    RQ_UNREACHABLE();
  case K::PARAMETER_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::NEXT_AFTER:
    RQ_UNREACHABLE();
  case K::NEXT_AFTER_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_RANGE:
    RQ_UNREACHABLE();
  case K::OVERLOAD_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZATION_RANGE:
    RQ_UNREACHABLE();
  case K::SPECIALIZATION_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_RANGE:
    RQ_UNREACHABLE();
  case K::TEMPLATE_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRUCTOR_RANGE:
    RQ_UNREACHABLE();
  case K::CONSTRUCTOR_RANGE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_TEMPLATE:
    RQ_UNREACHABLE();
  case K::RESOLVE_TEMPLATE_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_PROC:
    RQ_UNREACHABLE();
  case K::RESOLVE_PROC_OF:
    RQ_TODO_IMPLEMENTATION();
  case K::RESOLVE_ADAPTER:
    RQ_UNREACHABLE();
  case K::RESOLVE_ADAPTER_OF:
    RQ_TODO_IMPLEMENTATION();

    // BUILTIN CONCEPTS
  case K::ANY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TYPE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COMTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::RUNTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANYTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ITERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ROUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FIGURATIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REFLECTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FITTING_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::STANDARD_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SCALED_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::UNSIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EXACT_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LEAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BINARY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BFLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SUBSYMBOL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARRAY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REF_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PTR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SLICE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPLIT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MODULE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPORT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PORTAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONFORMITY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TRIP_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::JUXT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ARITHMETIC_INTERVAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_DECLARATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUMERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::POST_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAYOUT_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PARAMETER_LIST_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIGNATURE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAYOUT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PLACEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COMPOSITION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SYNONYM_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SYMBOL_TABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::NAMESPACE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ELSE_IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ELSE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SWITCH_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CASE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FOR_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::WHILE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SCOPE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLASS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENUM_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INTERFACE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ADAPTER_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PROC_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ALIAS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONCEPT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIANT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ATTRIBUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ANCHOR_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONTAINER_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VISIBILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ACCESS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUTABILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::DIALECT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::TENURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CLOSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LINKAGE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MANGLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::PACK_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MOVABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::COPYABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VARIADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::POLYADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::OFFSET_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::DEDUCTION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::REQUIRE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ENSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MUT_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::VOLATILE_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::ATOMIC_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::MARGIN_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case K::THROWS_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();

  case K::LAST:
    RQ_UNREACHABLE();
  }
  RQ_UNREACHABLE();
}

rq::Entity &Generator::_lookupSingleName(rq::SymbolTable &scope,
                                         const rq::Expression &expression) {
  rq::Keyword keyword = expression.getKeyword();
  llvm::StringRef name;
  if (keyword == rq::Keyword::IDENTIFIER_LITERAL) {
    name = expression.getLiteralText();
    keyword = rq::Keyword::NONE;
  }
  const rq::PathComponent component{name, keyword, expression};
  llvm::SmallPtrSet<rq::Entity *, 4> candidates;
  this->lookup(scope, component, candidates);
  if (candidates.empty()) {
    RQ_UNHANDLED_ERROR("unknown identifier");
  }
  if (candidates.size() > 1) {
    RQ_UNHANDLED_ERROR("name collision");
  }
  return rq::dereferencePtr(*candidates.begin());
}

rq::QualifiedType &
Generator::_deduceIntegerMathType(rq::SymbolTable &scope,
                                  const rq::Expression &ex4) {
  using K = rq::Keyword;
  rq::Context &context = this->getContext();
  rq::QualifiedType &literal_type = context.acquireQualifiedType(
      context.acquireIntegerLiteralType(), rq::QualifierFuseFlags::NONE, 0);
  switch (ex4.getKeyword()) {
  case K::INTEGER_LITERAL:
    return literal_type;
  case K::IDENTIFIER_LITERAL: {
    rq::Entity &entity = this->_lookupSingleName(scope, ex4);
    if (!llvm::isa<rq::PreEagerVariable>(entity)) {
      RQ_UNHANDLED_ERROR("expected an integer operand");
    }
    rq::PreEagerVariable &variable = llvm::cast<rq::PreEagerVariable>(entity);
    return rq::dereferencePtr(variable.getTypePtr());
  }
  case K::ADD:
    [[fallthrough]];
  case K::SUBTRACT:
    [[fallthrough]];
  case K::MULTIPLY:
    [[fallthrough]];
  case K::DIVIDE:
    [[fallthrough]];
  case K::MODULUS:
    [[fallthrough]];
  case K::WRAPPING_ADD:
    [[fallthrough]];
  case K::WRAPPING_SUBTRACT:
    [[fallthrough]];
  case K::WRAPPING_MULTIPLY:
    [[fallthrough]];
  case K::SATURATING_ADD:
    [[fallthrough]];
  case K::SATURATING_SUBTRACT:
    [[fallthrough]];
  case K::SATURATING_MULTIPLY: {
    rq::QualifiedType *type_ptr = &literal_type;
    for (const rq::Expression &operand_ex4 : ex4.getBranchSubrange()) {
      rq::QualifiedType &operand_type =
          this->_deduceIntegerMathType(scope, operand_ex4);
      if (&operand_type == &literal_type) {
        continue;
      }
      if (type_ptr != &literal_type && type_ptr != &operand_type) {
        RQ_UNHANDLED_ERROR("implicit numeric conversions are not allowed");
      }
      type_ptr = &operand_type;
    }
    return rq::dereferencePtr(type_ptr);
  }
  default:
    RQ_UNHANDLED_ERROR("unsupported compile-time integer expression");
  }
}

const llvm::APInt &
Generator::_getInteger(const rq::SeeMultiHandle &handle) const {
  const rq::SeeValue *item_ptr = handle.getItemPtr(0);
  if (item_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("integer value is no longer available");
  }
  const rq::SeeValue &item = rq::dereferencePtr(item_ptr);
  return item.get<rq::ApIntValue>().llvm_int;
}

rq::SeeMultiHandle Generator::_makeInteger(llvm::APInt integer) {
  rq::SeeMultiHandle handle = this->_see_value_arena.acquireSlots(1);
  rq::SeeValue *item_ptr = handle.constructItem(0);
  if (item_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("could not construct SEE value");
  }
  rq::SeeValue &item = rq::dereferencePtr(item_ptr);
  rq::ApIntValue &value = item.construct<rq::ApIntValue>();
  value.llvm_int = std::move(integer);
  return handle;
}

void Generator::_setIntegerLiteral(rq::Expression &ex5,
                                   const llvm::APInt &integer, bool is_signed) {
  llvm::SmallString<32> text;
  integer.toString(text, 10, is_signed);
  ex5.changeKeyword(rq::Keyword::INTEGER_LITERAL);
  ex5.replaceLiteralText(this->getContext(), text);
}

void Generator::lookup(rq::SymbolTable &host,
                       llvm::ArrayRef<rq::PathComponent> path,
                       llvm::SmallPtrSetImpl<rq::Entity *> &candidates) {
  RQ_ASSERT(path.size() >= 1, "no names in path");
  rq::Module &module = rq::dereferencePtr(host.getModulePtr());
  const rq::PathComponent &front_component = path.front();
  for (rq::SymbolTable &scope : host.getInclusiveAscendingSubrange()) {
    rq::NodeListRef<rq::TableMember> list =
        scope.lookupList(front_component.getName());
    for (rq::TableMember &member : list) {
      if (!this->tryImplement(member)) {
        continue;
      }
      if (llvm::isa<rq::Route>(member)) {
        rq::Route &route = llvm::cast<rq::Route>(member);
        rq::SymbolicPath &route_symbolic_path =
            rq::dereferencePtr(route.getSymbolicPathPtr());
        rq::SymbolTable &route_start =
            rq::dereferencePtr(route.getDerivedRouteStartPtr());
        llvm::SmallPtrSet<rq::Route *, 1> found_redirects{&route};
        this->dfsSymbolicPath(module, route_start, path.drop_front(1),
                              found_redirects, {}, route, route_symbolic_path,
                              candidates);
      } else if (path.size() > 1) {
        this->dfsPath(module, member, path.drop_front(1), candidates);
      } else {
        candidates.insert(&member);
      }
    }
    if (!candidates.empty()) {
      return;
    }
  }
  if (path.size() == 1) {
    rq::Entity *builtin_ptr = this->tryLookupBuiltin(path.front().getName());
    if (builtin_ptr == nullptr) {
      return;
    }
    candidates.insert(builtin_ptr);
  }
}

void Generator::dfsPath(rq::Module &module, rq::TableMember &receiver,
                        llvm::ArrayRef<rq::PathComponent> path,
                        llvm::SmallPtrSetImpl<rq::Entity *> &candidates) {
  RQ_ASSERT(path.size() >= 1, "no names in path");
  if (!llvm::isa<rq::SymbolTable>(receiver)) {
    return;
  }
  rq::SymbolTable &table = llvm::cast<rq::SymbolTable>(receiver);
  const rq::PathComponent &front_component = path.front();
  rq::NodeListRef<rq::TableMember> list =
      table.lookupList(front_component.getName());
  for (rq::TableMember &member : list) {
    rq::Module &member_module = rq::dereferencePtr(member.getModulePtr());
    rq::ModifierFuseFlags member_flags = member.getModifierFuseFlags();
    if (member_module != module) {
      if (rq::getHasNone(member_flags, rq::ModifierFuseFlags::EXPORT)) {
        continue;
      }
    }
    if (!this->tryImplement(member)) {
      continue;
    }
    if (llvm::isa<rq::Route>(member)) {
      rq::Route &route = llvm::cast<rq::Route>(member);
      rq::SymbolicPath &route_symbolic_path =
          rq::dereferencePtr(route.getSymbolicPathPtr());
      rq::SymbolTable &route_start =
          rq::dereferencePtr(route.getDerivedRouteStartPtr());
      llvm::SmallPtrSet<rq::Route *, 1> found_redirects{&route};
      this->dfsSymbolicPath(module, route_start, path.drop_front(1),
                            found_redirects, {}, route, route_symbolic_path,
                            candidates);
    } else if (path.size() > 1) {
      this->dfsPath(module, member, path.drop_front(1), candidates);
    } else {
      candidates.insert(&member);
    }
  }
}

void Generator::dfsSymbolicPath(
    rq::Module &module, rq::SymbolTable &host,
    llvm::ArrayRef<rq::PathComponent> path,
    llvm::SmallPtrSetImpl<rq::Route *> &found_redirects,
    llvm::ArrayRef<rq::SymbolicPathSnapshot> snapshot_stack,
    rq::Route &redirect, rq::SymbolicPath &symbolic_path,
    llvm::SmallPtrSetImpl<rq::Entity *> &candidates) {
  rq::NodeListRef<rq::TableMember> list =
      host.lookupList(symbolic_path.getName());
  for (rq::TableMember &member : list) {
    rq::Module &member_module = rq::dereferencePtr(member.getModulePtr());
    rq::ModifierFuseFlags member_flags = member.getModifierFuseFlags();
    if (member_module != module) {
      if (rq::getHasNone(member_flags, rq::ModifierFuseFlags::EXPORT)) {
        continue;
      }
    }
    if (!this->tryImplement(member)) {
      continue;
    }
    if (llvm::isa<rq::Route>(member)) {
      rq::Route &route = llvm::cast<rq::Route>(member);
      if (found_redirects.contains(&route)) {
        continue;
      }
      found_redirects.insert(&route);
      llvm::SmallVector<rq::SymbolicPathSnapshot, 1> new_snapshot_stack{};
      new_snapshot_stack.reserve(snapshot_stack.size() + 1);
      new_snapshot_stack.append(snapshot_stack.begin(), snapshot_stack.end());
      new_snapshot_stack.emplace_back(redirect, symbolic_path, host);
      rq::SymbolicPath &route_symbolic_path =
          rq::dereferencePtr(route.getSymbolicPathPtr());
      rq::SymbolTable &route_start =
          rq::dereferencePtr(route.getDerivedRouteStartPtr());
      llvm::SmallPtrSet<rq::Route *, 1> found_redirects{&route};
      this->dfsSymbolicPath(module, route_start, path.drop_front(1),
                            found_redirects, new_snapshot_stack, route,
                            route_symbolic_path, candidates);
      continue;
    }
    if (symbolic_path.getNextPtr() == nullptr) {
      if (snapshot_stack.empty()) {
        if (path.empty()) {
          candidates.insert(&member);
          continue;
        }
      } else {
        rq::SymbolicPathSnapshot snapshot = snapshot_stack.back();
        this->dfsSymbolicPath(module, snapshot.host, path, found_redirects,
                              snapshot_stack.drop_back(1), snapshot.route,
                              snapshot.symbolic_path, candidates);
        continue;
      }
    }
    if (llvm::isa<rq::SymbolTable>(member)) {
      rq::SymbolTable &member_table = llvm::cast<rq::SymbolTable>(member);
      if (symbolic_path.getNextPtr() != nullptr) {
        rq::SymbolicPath &next_symbolic_path =
            rq::dereferencePtr(symbolic_path.getNextPtr());
        this->dfsSymbolicPath(module, member_table, path, found_redirects,
                              snapshot_stack, redirect, next_symbolic_path,
                              candidates);
      } else {
        this->dfsPath(module, member_table, path, candidates);
      }
    }
  }
}

[[nodiscard]] bool Generator::tryImplement(rq::TableMember &member) {
  if (llvm::isa<rq::LazyDeclaration>(member)) {
    rq::LazyDeclaration &lazy = llvm::cast<rq::LazyDeclaration>(member);
    if (lazy.getState() < rq::LazyState::IMPLEMENTED) {
      RQ_TODO_IMPLEMENTATION();
    }
  }
  return true;
}

[[nodiscard]] rq::Entity *Generator::tryLookupBuiltin(rq::Name name) {
  using K = rq::Keyword;
  const K keyword = this->getContext().getBuiltinKeyword(name);
  if (keyword == K::NONE) {
    const llvm::StringRef text = name.getText();
    const std::size_t digit_i = text.find_first_of("0123456789");
    if (digit_i == llvm::StringRef::npos) {
      return nullptr;
    }
    const llvm::StringRef depth_text = text.drop_front(digit_i);
    unsigned depth = 0;
    if (depth_text.getAsInteger(10, depth) == true) {
      return nullptr;
    }
    if (depth == 0 || depth > rq::MAX_SCALED_PRIMITIVE_DEPTH) {
      return nullptr;
    }
    const llvm::StringRef prefix = text.take_front(digit_i);
    if (prefix == "SInt") {
      return &this->getContext().acquireScaledSIntType(depth);
    }
    if (prefix == "UInt") {
      return &this->getContext().acquireScaledUIntType(depth);
    }
    if (prefix == "FSInt") {
      return &this->getContext().acquireScaledFSIntType(depth);
    }
    if (prefix == "FUInt") {
      return &this->getContext().acquireScaledFUIntType(depth);
    }
    if (prefix == "LSInt") {
      return &this->getContext().acquireScaledLSIntType(depth);
    }
    if (prefix == "LUInt") {
      return &this->getContext().acquireScaledLUIntType(depth);
    }
    return nullptr;
  }
  switch (keyword) {
  case K::SEQUENCE_CONDITION_TYPE:
    return &this->getContext().acquireSequenceConditionType();
  case K::SEQUENCE_STEP_TYPE:
    return &this->getContext().acquireSequenceStepType();
  case K::INSTANTIATE_ARRAY:
    return &this->getContext().acquireArray();
  case K::INSTANTIATE_REF:
    return &this->getContext().acquireRef();
  case K::INSTANTIATE_PTR:
    return &this->getContext().acquirePtr();
  case K::INSTANTIATE_SLICE:
    return &this->getContext().acquireSlice();
  case K::INSTANTIATE_SPLIT:
    return &this->getContext().acquireSplit();
  case K::INSTANTIATE_GENERIC:
    return &this->getContext().acquireGeneric();
  case K::INTEGER_LITERAL_TYPE:
    return &this->getContext().acquireIntegerLiteralType();
  case K::FLOAT_LITERAL_TYPE:
    return &this->getContext().acquireFloatLiteralType();
  case K::STRING_LITERAL_TYPE:
    return &this->getContext().acquireStringLiteralType();
  case K::CODEUNIT_LITERAL_TYPE:
    return &this->getContext().acquireCodeunitLiteralType();
  case K::UNKNOWN:
    return &this->getContext().acquireUnknownType();
  case K::INFERENCE:
    return &this->getContext().acquireInferenceType();
  case K::VOID:
    return &this->getContext().acquireVoidType();
  case K::NO_RETURN:
    return &this->getContext().acquireNoReturnType();
  case K::EXPRESSION:
    return &this->getContext().acquireExpressionType();
  case K::EXPRESSION_RANGE_TYPE:
    return &this->getContext().acquireExpressionRangeType();
  case K::SYMBOL_RANGE_TYPE:
    return &this->getContext().acquireSymbolRangeType();
  case K::FSINT:
    return &this->getContext().acquireFittingFSIntType();
  case K::FUINT:
    return &this->getContext().acquireFittingFUIntType();
  case K::LSINT:
    return &this->getContext().acquireFittingLSIntType();
  case K::LUINT:
    return &this->getContext().acquireFittingLUIntType();
  case K::BOOL:
    return &this->getContext().acquireBooleanType();
  case K::HALF:
    return &this->getContext().acquireHalfType();
  case K::SINGLE:
    return &this->getContext().acquireSingleType();
  case K::DOUBLE:
    return &this->getContext().acquireDoubleType();
  case K::QUADRUPLE:
    return &this->getContext().acquireQuadrupleType();
  case K::SINT:
    return &this->getContext().acquireSIntType();
  case K::UINT:
    return &this->getContext().acquireUIntType();
  case K::SSIZE:
    return &this->getContext().acquireSSizeType();
  case K::USIZE:
    return &this->getContext().acquireUSizeType();
  case K::SINDEX:
    return &this->getContext().acquireSIndexType();
  case K::UINDEX:
    return &this->getContext().acquireUIndexType();
  case K::CHAR:
    return &this->getContext().acquireCharType();
  case K::BINARY16:
    return &this->getContext().acquireBinary16Type();
  case K::BINARY32:
    return &this->getContext().acquireBinary32Type();
  case K::BINARY64:
    return &this->getContext().acquireBinary64Type();
  case K::BINARY128:
    return &this->getContext().acquireBinary128Type();
  case K::BFLOAT16:
    return &this->getContext().acquireBFloat16Type();
  case K::ASCII:
    return &this->getContext().acquireAsciiType();
  case K::UTF8:
    return &this->getContext().acquireUtf8Type();
  case K::NO_MODIFIER:
    return &this->getContext().acquireNoModifier();
  case K::ANCHOR:
    return &this->getContext().acquireAnchorModifier();
  case K::INITS:
    return &this->getContext().acquireInitsModifier();
  case K::RESIDENT:
    return &this->getContext().acquireResidentModifier();
  case K::FLANK:
    return &this->getContext().acquireFlankModifier();
  case K::TRANSPARENT:
    return &this->getContext().acquireTransparentModifier();
  case K::OPAQUE:
    return &this->getContext().acquireOpaqueModifier();
  case K::PRIVATE:
    return &this->getContext().acquirePrivateModifier();
  case K::PUBLIC:
    return &this->getContext().acquirePublicModifier();
  case K::INTERNAL:
    return &this->getContext().acquireInternalModifier();
  case K::EXPORT:
    return &this->getContext().acquireExportModifier();
  case K::MUTABLE:
    return &this->getContext().acquireMutableModifier();
  case K::PARTIALLY_MUTABLE:
    return &this->getContext().acquirePartiallyMutableModifier();
  case K::CONSTANT:
    return &this->getContext().acquireConstantModifier();
  case K::EAGER:
    return &this->getContext().acquireEagerModifier();
  case K::LAZY:
    return &this->getContext().acquireLazyModifier();
  case K::POST:
    return &this->getContext().acquirePostModifier();
  case K::PRE:
    return &this->getContext().acquirePreModifier();
  case K::ALIAS:
    return &this->getContext().acquireAliasModifier();
  case K::ENUMERATOR:
    return &this->getContext().acquireEnumeratorModifier();
  case K::CONCEPT:
    return &this->getContext().acquireConceptModifier();
  case K::SPLIT:
    return &this->getContext().acquireSplitModifier();
  case K::RUNTIME:
    return &this->getContext().acquireRuntimeModifier();
  case K::COMTIME:
    return &this->getContext().acquireComtimeModifier();
  case K::ANYTIME:
    return &this->getContext().acquireAnytimeModifier();
  case K::PRESET:
    return &this->getContext().acquirePresetModifier();
  case K::SINGLETON:
    return &this->getContext().acquireSingletonModifier();
  case K::CAPTURE:
    return &this->getContext().acquireCaptureModifier();
  case K::INLINE:
    return &this->getContext().acquireInlineModifier();
  case K::PURE:
    return &this->getContext().acquirePureModifier();
  case K::IMPURE:
    return &this->getContext().acquireImpureModifier();
  case K::STANDARD_MANGLE:
    return &this->getContext().acquireStandardMangleModifier();
  case K::MANGLE:
    return &this->getContext().acquireMangleModifier();
  case K::PAD:
    return &this->getContext().acquirePadModifier();
  case K::PACK:
    return &this->getContext().acquirePackModifier();
  case K::EQUIVOCAL:
    return &this->getContext().acquireEquivocalModifier();
  case K::LIKELY:
    return &this->getContext().acquireLikelyModifier();
  case K::UNLIKELY:
    return &this->getContext().acquireUnlikelyModifier();
  case K::SUPPORTED:
    return &this->getContext().acquireSupportedModifier();
  case K::DEPRECIATED:
    return &this->getContext().acquireDepreciatedModifier();
  case K::EXPERIMENTAL:
    return &this->getContext().acquireExperimentalModifier();
  case K::MOVEABLE:
    return &this->getContext().acquireMovableModifier();
  case K::COPYABLE:
    return &this->getContext().acquireCopyableModifier();
  case K::INVARIADIC:
    return &this->getContext().acquireInvariadicModifier();
  case K::VARIADIC:
    return &this->getContext().acquireVariadicModifier();
  case K::POLYADIC:
    return &this->getContext().acquirePolyadicModifier();
  case K::BEST_LOCATION:
    return &this->getContext().acquireBestLocationModifier();
  case K::LOCATION:
    return &this->getContext().acquireLocationModifier();
  case K::TEMPLATE:
    return &this->getContext().acquireTemplateModifier();
  case K::OVERLOAD:
    return &this->getContext().acquireOverloadModifier();
  case K::CONSTRAINT:
    return &this->getContext().acquireConstraintModifier();
  case K::MANUAL:
    return &this->getContext().acquireManualModifier();
  case K::AUTO:
    return &this->getContext().acquireAutoModifier();
  case K::DIRECT:
    return &this->getContext().acquireDirectModifier();
  case K::VIRTUAL:
    return &this->getContext().acquireVirtualModifier();
  case K::REQUIRE:
    return &this->getContext().acquireRequireModifier();
  case K::ENSURE:
    return &this->getContext().acquireEnsureModifier();
  case K::NO_MUT:
    return &this->getContext().acquireNoMutQualifier();
  case K::PARTIAL_MUT:
    return &this->getContext().acquirePartialMutQualifier();
  case K::MUT:
    return &this->getContext().acquireMutQualifier();
  case K::NO_VOLATILE:
    return &this->getContext().acquireNoVolatileQualifier();
  case K::VOLATILE:
    return &this->getContext().acquireVolatileQualifier();
  case K::NO_ATOMIC:
    return &this->getContext().acquireNoAtomicQualifier();
  case K::ATOMIC:
    return &this->getContext().acquireAtomicQualifier();
  case K::NO_NULL_TERMINATE:
    return &this->getContext().acquireNoNullTerminateQualifier();
  case K::NULL_TERMINATE:
    return &this->getContext().acquireNullTerminateQualifier();
  case K::NO_MARGIN:
    return &this->getContext().acquireNoMarginQualifier();
  case K::MARGIN:
    return &this->getContext().acquireMarginQualifier();

  case K::NO_THROWS:
    return &this->getContext().acquireNoThrowsQualifier();
  case K::THROWS:
    return &this->getContext().acquireThrowsQualifier();
  case K::ANY_CONCEPT:
    return &this->getContext().acquireAnyConcept();
  case K::TYPE_CONCEPT:
    return &this->getContext().acquireTypeConcept();
  case K::COMTIME_CONCEPT:
    return &this->getContext().acquireComtimeConcept();
  case K::RUNTIME_CONCEPT:
    return &this->getContext().acquireRuntimeConcept();
  case K::ANYTIME_CONCEPT:
    return &this->getContext().acquireAnytimeConcept();
  case K::ITERATOR_CONCEPT:
    return &this->getContext().acquireIteratorConcept();
  case K::ROUTE_CONCEPT:
    return &this->getContext().acquireRouteConcept();
  case K::FIGURATIVE_CONCEPT:
    return &this->getContext().acquireFigurativeConcept();
  case K::REFLECTION_CONCEPT:
    return &this->getContext().acquireReflectionConcept();
  case K::PRIMITIVE_CONCEPT:
    return &this->getContext().acquirePrimitiveConcept();
  case K::FITTING_PRIMITIVE_CONCEPT:
    return &this->getContext().acquireFittingPrimitiveConcept();
  case K::PLATFORM_PRIMITIVE_CONCEPT:
    return &this->getContext().acquirePlatformPrimitiveConcept();
  case K::STANDARD_PRIMITIVE_CONCEPT:
    return &this->getContext().acquireStandardPrimitiveConcept();
  case K::SCALED_PRIMITIVE_CONCEPT:
    return &this->getContext().acquireScaledPrimitiveConcept();
  case K::SIGNED_CONCEPT:
    return &this->getContext().acquireSignedConcept();
  case K::UNSIGNED_CONCEPT:
    return &this->getContext().acquireUnsignedConcept();
  case K::INT_CONCEPT:
    return &this->getContext().acquireIntConcept();
  case K::EXACT_INT_CONCEPT:
    return &this->getContext().acquireExactIntConcept();
  case K::FAST_INT_CONCEPT:
    return &this->getContext().acquireFastIntConcept();
  case K::LEAST_INT_CONCEPT:
    return &this->getContext().acquireLeastIntConcept();
  case K::FLOAT_CONCEPT:
    return &this->getContext().acquireFloatConcept();
  case K::BINARY_CONCEPT:
    return &this->getContext().acquireBinaryConcept();
  case K::BFLOAT_CONCEPT:
    return &this->getContext().acquireBFloatConcept();
  case K::CONCEPT_CONCEPT:
    return &this->getContext().acquireConceptConcept();
  case K::SUBSYMBOL_CONCEPT:
    return &this->getContext().acquireSubsymbolConcept();
  case K::ARRAY_CONCEPT:
    return &this->getContext().acquireArrayConcept();
  case K::REF_CONCEPT:
    return &this->getContext().acquireRefConcept();
  case K::PTR_CONCEPT:
    return &this->getContext().acquirePtrConcept();
  case K::SLICE_CONCEPT:
    return &this->getContext().acquireSliceConcept();
  case K::SPLIT_CONCEPT:
    return &this->getContext().acquireSplitConcept();
  case K::MODULE_CONCEPT:
    return &this->getContext().acquireModuleConcept();
  case K::IMPORT_CONCEPT:
    return &this->getContext().acquireImportConcept();
  case K::PORTAL_CONCEPT:
    return &this->getContext().acquirePortalConcept();
  case K::REALIZATION_CONCEPT:
    return &this->getContext().acquireRealizationConcept();
  case K::CONFORMITY_CONCEPT:
    return &this->getContext().acquireConformityConcept();
  case K::ADAPTION_CONCEPT:
    return &this->getContext().acquireAdaptionConcept();
  case K::TRIP_CONCEPT:
    return &this->getContext().acquireTripConcept();
  case K::JUXT_CONCEPT:
    return &this->getContext().acquireJuxtConcept();
  case K::ARITHMETIC_SEQUENCE_CONCEPT:
    return &this->getContext().acquireArithmeticSequenceConcept();
  case K::ARITHMETIC_INTERVAL_CONCEPT:
    return &this->getContext().acquireArithmeticIntervalConcept();
  case K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return &this->getContext().acquireInfiniteArithmeticSequenceConcept();
  case K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
    return &this->getContext().acquireFiniteArithmeticSequenceConcept();
  case K::EAGER_DECLARATION_CONCEPT:
    return &this->getContext().acquireEagerDeclarationConcept();
  case K::ANCHOR_CONCEPT:
    return &this->getContext().acquireAnchorConcept();
  case K::ENUMERATOR_CONCEPT:
    return &this->getContext().acquireEnumeratorConcept();
  case K::VARIABLE_CONCEPT:
    return &this->getContext().acquireVariableConcept();
  case K::EAGER_VARIABLE_CONCEPT:
    return &this->getContext().acquireEagerVariableConcept();
  case K::POST_EAGER_VARIABLE_CONCEPT:
    return &this->getContext().acquirePostEagerVariableConcept();
  case K::PRE_EAGER_VARIABLE_CONCEPT:
    return &this->getContext().acquirePreEagerVariableConcept();
  case K::PARAMETER_CONCEPT:
    return &this->getContext().acquireParameterConcept();
  case K::SIGNATURE_CONCEPT:
    return &this->getContext().acquireSignatureConcept();
  case K::LAYOUT_CONCEPT:
    return &this->getContext().acquireLayoutConcept();
  case K::PLACEMENT_CONCEPT:
    return &this->getContext().acquirePlacementConcept();
  case K::COMPOSITION_CONCEPT:
    return &this->getContext().acquireCompositionConcept();
  case K::SYNONYM_CONCEPT:
    return &this->getContext().acquireSynonymConcept();
  case K::SYMBOL_TABLE_CONCEPT:
    return &this->getContext().acquireSymbolTableConcept();
  case K::NAMESPACE_CONCEPT:
    return &this->getContext().acquireNamespaceConcept();
  case K::EAGER_SCOPING_STATEMENT_CONCEPT:
    return &this->getContext().acquireEagerScopingStatementConcept();
  case K::IF_STATEMENT_CONCEPT:
    return &this->getContext().acquireIfStatementConcept();
  case K::ELSE_IF_STATEMENT_CONCEPT:
    return &this->getContext().acquireElseIfStatementConcept();
  case K::ELSE_STATEMENT_CONCEPT:
    return &this->getContext().acquireElseStatementConcept();
  case K::SWITCH_STATEMENT_CONCEPT:
    return &this->getContext().acquireSwitchStatementConcept();
  case K::CASE_STATEMENT_CONCEPT:
    return &this->getContext().acquireCaseStatementConcept();
  case K::FOR_STATEMENT_CONCEPT:
    return &this->getContext().acquireForStatementConcept();
  case K::WHILE_STATEMENT_CONCEPT:
    return &this->getContext().acquireWhileStatementConcept();
  case K::SCOPE_STATEMENT_CONCEPT:
    return &this->getContext().acquireScopeStatementConcept();
  case K::IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireImplementationConcept();
  case K::OVERLOAD_CONCEPT:
    return &this->getContext().acquireOverloadConcept();
  case K::SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireSpecializationConcept();
  case K::TEMPLATE_CONCEPT:
    return &this->getContext().acquireTemplateConcept();
  case K::CLASS_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireClassImplementationConcept();
  case K::CLASS_OVERLOAD_CONCEPT:
    return &this->getContext().acquireClassOverloadConcept();
  case K::CLASS_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireClassSpecializationConcept();
  case K::CLASS_TEMPLATE_CONCEPT:
    return &this->getContext().acquireClassTemplateConcept();
  case K::ENUM_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireEnumImplementationConcept();
  case K::ENUM_OVERLOAD_CONCEPT:
    return &this->getContext().acquireEnumOverloadConcept();
  case K::INTERFACE_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireInterfaceImplementationConcept();
  case K::INTERFACE_OVERLOAD_CONCEPT:
    return &this->getContext().acquireInterfaceOverloadConcept();
  case K::INTERFACE_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireInterfaceSpecializationConcept();
  case K::ADAPTER_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireAdapterImplementationConcept();
  case K::ADAPTER_OVERLOAD_CONCEPT:
    return &this->getContext().acquireAdapterOverloadConcept();
  case K::ADAPTER_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireAdapterSpecializationConcept();
  case K::ADAPTER_TEMPLATE_CONCEPT:
    return &this->getContext().acquireAdapterTemplateConcept();
  case K::PROC_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireProcImplementationConcept();
  case K::PROC_OVERLOAD_CONCEPT:
    return &this->getContext().acquireProcOverloadConcept();
  case K::PROC_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireProcSpecializationConcept();
  case K::PROC_TEMPLATE_CONCEPT:
    return &this->getContext().acquireProcTemplateConcept();
  case K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireLazyVariableImplementationConcept();
  case K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireLazyVariableSpecializationConcept();
  case K::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    return &this->getContext().acquireLazyVariableTemplateConcept();
  case K::ALIAS_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireAliasImplementationConcept();
  case K::ALIAS_OVERLOAD_CONCEPT:
    return &this->getContext().acquireAliasOverloadConcept();
  case K::ALIAS_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireAliasSpecializationConcept();
  case K::ALIAS_TEMPLATE_CONCEPT:
    return &this->getContext().acquireAliasTemplateConcept();
  case K::CONCEPT_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireConceptImplementationConcept();
  case K::VARIANT_IMPLEMENTATION_CONCEPT:
    return &this->getContext().acquireVariantImplementationConcept();
  case K::VARIANT_OVERLOAD_CONCEPT:
    return &this->getContext().acquireVariantOverloadConcept();
  case K::VARIANT_SPECIALIZATION_CONCEPT:
    return &this->getContext().acquireVariantSpecializationConcept();
  case K::VARIANT_TEMPLATE_CONCEPT:
    return &this->getContext().acquireVariantTemplateConcept();
  case K::ATTRIBUTE_CONCEPT:
    return &this->getContext().acquireAttributeConcept();
  case K::MODIFIER_CONCEPT:
    return &this->getContext().acquireModifierConcept();
  case K::ANCHOR_MODIFIER_CONCEPT:
    return &this->getContext().acquireAnchorModifierConcept();
  case K::CONTAINER_MODIFIER_CONCEPT:
    return &this->getContext().acquireContainerModifierConcept();
  case K::VISIBILITY_MODIFIER_CONCEPT:
    return &this->getContext().acquireVisibilityModifierConcept();
  case K::ACCESS_MODIFIER_CONCEPT:
    return &this->getContext().acquireAccessModifierConcept();
  case K::MUTABILITY_MODIFIER_CONCEPT:
    return &this->getContext().acquireMutabilityModifierConcept();
  case K::EVALUATION_TIME_MODIFIER_CONCEPT:
    return &this->getContext().acquireEvaluationTimeModifierConcept();
  case K::DIALECT_MODIFIER_CONCEPT:
    return &this->getContext().acquireDialectModifierConcept();
  case K::TENURE_MODIFIER_CONCEPT:
    return &this->getContext().acquireTenureModifierConcept();
  case K::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    return &this->getContext().acquireInitializationTimeModifierConcept();
  case K::CLOSURE_MODIFIER_CONCEPT:
    return &this->getContext().acquireClosureModifierConcept();
  case K::LINKAGE_MODIFIER_CONCEPT:
    return &this->getContext().acquireLinkageModifierConcept();
  case K::SIDE_EFFECTS_MODIFIER_CONCEPT:
    return &this->getContext().acquireSideEffectsModifierConcept();
  case K::MANGLE_MODIFIER_CONCEPT:
    return &this->getContext().acquireMangleModifierConcept();
  case K::PACK_MODIFIER_CONCEPT:
    return &this->getContext().acquirePackModifierConcept();
  case K::BRANCH_TREND_MODIFIER_CONCEPT:
    return &this->getContext().acquireBranchTrendModifierConcept();
  case K::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    return &this->getContext().acquireSupportNoticeModifierConcept();
  case K::MOVABLE_MODIFIER_CONCEPT:
    return &this->getContext().acquireMovableModifierConcept();
  case K::COPYABLE_MODIFIER_CONCEPT:
    return &this->getContext().acquireCopyableModifierConcept();
  case K::VARIADIC_MODIFIER_CONCEPT:
    return &this->getContext().acquireVariadicModifierConcept();
  case K::POLYADIC_MODIFIER_CONCEPT:
    return &this->getContext().acquirePolyadicModifierConcept();
  case K::OFFSET_MODIFIER_CONCEPT:
    return &this->getContext().acquireOffsetModifierConcept();
  case K::LAZY_DECLARATION_MODIFIER_CONCEPT:
    return &this->getContext().acquireLazyDeclarationModifierConcept();
  case K::CONSTRAINT_MODIFIER_CONCEPT:
    return &this->getContext().acquireConstraintModifierConcept();
  case K::DEDUCTION_MODIFIER_CONCEPT:
    return &this->getContext().acquireDeductionModifierConcept();
  case K::VIRTUALITY_MODIFIER_CONCEPT:
    return &this->getContext().acquireVirtualityModifierConcept();
  case K::REQUIRE_MODIFIER_CONCEPT:
    return &this->getContext().acquireRequireModifierConcept();
  case K::ENSURE_MODIFIER_CONCEPT:
    return &this->getContext().acquireEnsureModifierConcept();
  case K::QUALIFIER_CONCEPT:
    return &this->getContext().acquireQualifierConcept();
  case K::MUT_QUALIFIER_CONCEPT:
    return &this->getContext().acquireMutQualifierConcept();
  case K::VOLATILE_QUALIFIER_CONCEPT:
    return &this->getContext().acquireVolatileQualifierConcept();
  case K::ATOMIC_QUALIFIER_CONCEPT:
    return &this->getContext().acquireAtomicQualifierConcept();
  case K::NULL_TERMINATE_QUALIFIER_CONCEPT:
    return &this->getContext().acquireNullTerminateQualifierConcept();

  case K::MARGIN_QUALIFIER_CONCEPT:
    return &this->getContext().acquireMarginQualifierConcept();
  case K::THROWS_QUALIFIER_CONCEPT:
    return &this->getContext().acquireThrowsQualifierConcept();
  default:
    break;
  }
  return nullptr;
}

} // namespace rq
