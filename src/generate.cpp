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

static bool _getIsIntegerMath(rq::Keyword keyword) {
  using K = rq::Keyword;
  switch (keyword) {
  case K::ADD:
  case K::SUBTRACT:
  case K::MULTIPLY:
  case K::DIVIDE:
  case K::MODULUS:
  case K::WRAPPING_ADD:
  case K::WRAPPING_SUBTRACT:
  case K::WRAPPING_MULTIPLY:
  case K::SATURATING_ADD:
  case K::SATURATING_SUBTRACT:
  case K::SATURATING_MULTIPLY:
    return true;
  default:
    return false;
  }
}

static llvm::APInt _applyIntegerMath(rq::Keyword keyword,
                                     const llvm::APInt &left,
                                     const llvm::APInt &right, bool is_signed,
                                     bool &overflow) {
  using K = rq::Keyword;
  switch (keyword) {
  case K::ADD:
    return is_signed ? left.sadd_ov(right, overflow)
                     : left.uadd_ov(right, overflow);
  case K::SUBTRACT:
    return is_signed ? left.ssub_ov(right, overflow)
                     : left.usub_ov(right, overflow);
  case K::MULTIPLY:
    return is_signed ? left.smul_ov(right, overflow)
                     : left.umul_ov(right, overflow);
  case K::DIVIDE:
    if (right.isZero()) {
      RQ_UNHANDLED_ERROR("integer division by zero");
    }
    return is_signed ? left.sdiv_ov(right, overflow) : left.udiv(right);
  case K::MODULUS:
    if (right.isZero()) {
      RQ_UNHANDLED_ERROR("integer modulus by zero");
    }
    return is_signed ? left.srem(right) : left.urem(right);
  case K::WRAPPING_ADD:
    return left + right;
  case K::WRAPPING_SUBTRACT:
    return left - right;
  case K::WRAPPING_MULTIPLY:
    return left * right;
  case K::SATURATING_ADD:
    return is_signed ? left.sadd_sat(right) : left.uadd_sat(right);
  case K::SATURATING_SUBTRACT:
    return is_signed ? left.ssub_sat(right) : left.usub_sat(right);
  case K::SATURATING_MULTIPLY:
    return is_signed ? left.smul_sat(right) : left.umul_sat(right);
  default:
    RQ_UNREACHABLE();
  }
}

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
    rq::QualifiedType &type = this->_inferIntegerType(scope, argument_ex4);
    rq::Destination dest = rq::Destination::makeTempDestination(type);
    rq::Expression &ex5 = context.copyExpression(argument_ex4);
    rq::RValue value = this->surveyRValue(scope, ex5, dest);
    if (!value.getIsOk()) {
      context.discardExpression(ex5);
      return rq::OutAst::makeError();
    }
    context.logMessage(ex5.getLiteralText());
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
    rq::Deduction deduction =
        this->surveyDeduction(scope, type_ex4, right_ex4, mods);
    if (deduction.getHasError()) {
      return rq::OutAst::makeError();
    }
    rq::QualifiedType &type = deduction.getType();
    rq::Destination dest = rq::Destination::makeVarDestination(type, variable);
    rq::Expression &ex5 = deduction.getEx5();
    rq::RValue value = this->surveyRValue(scope, ex5, dest);
    if (!value.getIsOk()) {
      context.discardExpression(ex5);
      return rq::OutAst::makeError();
    }
    rq::PreEagerVariable &pre = llvm::cast<rq::PreEagerVariable>(variable);
    pre.setType(type);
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
                                         const rq::Expression &type_ex4,
                                         const rq::Expression &ex4,
                                         rq::ModifierFactory &) {
  using K = rq::Keyword;
  using S = rq::SymbolKind;
  rq::Context &context = this->getContext();
  const K keyword = type_ex4.getKeyword();
  if (keyword == K::INFERENCE) {
    rq::QualifiedType &type = this->_inferIntegerType(scope, ex4);
    rq::Expression &ex5 = context.copyExpression(ex4);
    return rq::Deduction::makeType(ex5, type);
  }
  rq::Symbol *type_ptr = nullptr;
  if (keyword == K::INTEGER_LITERAL_TYPE &&
      ex4.getKeyword() == K::INTEGER_LITERAL) {
    type_ptr = &context.acquireSIntType();
  } else if (keyword == K::IDENTIFIER_LITERAL) {
    const rq::Name name{type_ex4.getLiteralText()};
    type_ptr = llvm::dyn_cast_or_null<rq::Symbol>(this->tryLookupBuiltin(name));
  } else {
    type_ptr = llvm::dyn_cast_or_null<rq::Symbol>(
        this->tryLookupBuiltin(rq::Name{keyword}));
  }
  if (type_ptr == nullptr) {
    RQ_UNHANDLED_ERROR("unsupported type in global pre binding");
  }
  rq::Symbol &symbol = rq::dereferencePtr(type_ptr);
  switch (symbol.getSymbolKind()) {
  case S::SINT_TYPE:
  case S::UINT_TYPE:
  case S::SCALED_SINT_TYPE:
  case S::SCALED_UINT_TYPE:
    break;
  default:
    RQ_UNHANDLED_ERROR("unsupported type in global pre binding");
  }
  rq::QualifiedType &type =
      context.acquireQualifiedType(symbol, rq::QualifierFuseFlags::NONE, 0);
  rq::Expression &ex5 = context.copyExpression(ex4);
  return rq::Deduction::makeType(ex5, type);
}

rq::RValue Generator::surveyRValue(rq::SymbolTable &scope, rq::Expression &ex5,
                                   rq::Destination &dest) {
  using K = rq::Keyword;
  rq::Context &context = this->getContext();
  const rq::QualifiedType &type = dest.getType();
  const bool is_signed = type.getType().getIsSigned();
  if (_getIsIntegerMath(ex5.getKeyword())) {
    return this->_surveyIntegerMath(scope, ex5, dest);
  }
  if (ex5.getKeyword() == K::IDENTIFIER_LITERAL) {
    const rq::PreEagerVariable &variable = this->_lookupPreInteger(scope, ex5);
    const rq::QualifiedType &source_type =
        rq::dereferencePtr(variable.getTypePtr());
    if (&source_type != &type) {
      RQ_UNHANDLED_ERROR("implicit numeric conversions are not allowed");
    }
    const rq::SeeMultiHandle handle = variable.getValueHandle();
    const llvm::APInt &source = this->_getInteger(handle);
    this->_setIntegerLiteral(ex5, source, is_signed);
    return rq::RValue::makeBorrowed(ex5, handle);
  }
  if (ex5.getKeyword() != K::INTEGER_LITERAL) {
    RQ_UNHANDLED_ERROR("unsupported compile-time integer expression");
  }
  const unsigned bit_width = context.getDepth(type);
  llvm::APSInt integer(bit_width, !is_signed);
  llvm::StringRef text = ex5.getLiteralText();
  rq::NumericResultCode code = rq::getNumericValue(text, integer);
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

rq::PreEagerVariable &
Generator::_lookupPreInteger(rq::SymbolTable &scope,
                             const rq::Expression &expression) {
  rq::Name name{expression.getLiteralText()};
  for (rq::TableMember &member : scope.lookupList(name)) {
    if (llvm::isa<rq::PreEagerVariable>(member)) {
      return llvm::cast<rq::PreEagerVariable>(member);
    }
  }
  RQ_UNHANDLED_ERROR("expected a previously initialized global pre integer");
}

rq::QualifiedType &Generator::_inferIntegerType(rq::SymbolTable &scope,
                                                const rq::Expression &ex4) {
  rq::QualifiedType *type_ptr = this->_findIntegerType(scope, ex4);
  if (type_ptr != nullptr) {
    return rq::dereferencePtr(type_ptr);
  }
  rq::Context &context = this->getContext();
  return context.acquireQualifiedType(context.acquireSIntType(),
                                      rq::QualifierFuseFlags::NONE, 0);
}

rq::QualifiedType *Generator::_findIntegerType(rq::SymbolTable &scope,
                                               const rq::Expression &ex4) {
  using K = rq::Keyword;
  switch (ex4.getKeyword()) {
  case K::INTEGER_LITERAL:
    return nullptr;
  case K::IDENTIFIER_LITERAL: {
    rq::PreEagerVariable &variable = this->_lookupPreInteger(scope, ex4);
    return &rq::dereferencePtr(variable.getTypePtr());
  }
  default:
    break;
  }
  if (!_getIsIntegerMath(ex4.getKeyword())) {
    RQ_UNHANDLED_ERROR("unsupported compile-time integer expression");
  }
  rq::QualifiedType *type_ptr = nullptr;
  for (const rq::Expression &operand_ex4 : ex4.getBranchSubrange()) {
    rq::QualifiedType *operand_type_ptr =
        this->_findIntegerType(scope, operand_ex4);
    if (operand_type_ptr == nullptr) {
      continue;
    }
    if (type_ptr != nullptr && type_ptr != operand_type_ptr) {
      RQ_UNHANDLED_ERROR("implicit numeric conversions are not allowed");
    }
    type_ptr = operand_type_ptr;
  }
  return type_ptr;
}

rq::RValue Generator::_surveyIntegerMath(rq::SymbolTable &scope,
                                         rq::Expression &ex5,
                                         rq::Destination &dest) {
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
    result = _applyIntegerMath(keyword, result, integer, is_signed, overflow);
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
