#include <rq/context.hpp>
#include <rq/emit_requite.hpp>
#include <rq/expressions.hpp>
#include <rq/literals.hpp>
#include <rq/options.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/SmallString.h>
#include <llvm/Support/raw_ostream.h>

#include <cstdint>

namespace rq {

void RequiteEmitter::emitArithmeticCondition(
    rq::ArithmeticConditionKind condition) {
  using C = rq::ArithmeticConditionKind;
  using K = rq::Keyword;
  switch (condition) {
  case C::NONE:
    return this->emitNullaryExpression(K::WHILST_FOREVER);
  case C::LESS:
    return this->emitNullaryExpression(K::WHILST_LESS);
  case C::LESS_EQUAL:
    return this->emitNullaryExpression(K::WHILST_LESS_EQUAL);
  case C::GREATER:
    return this->emitNullaryExpression(K::WHILST_GREATER);
  case C::GREATER_EQUAL:
    return this->emitNullaryExpression(K::WHILST_GREATER_EQUAL);
  case C::EQUAL:
    return this->emitNullaryExpression(K::WHILST_EQUAL);
  case C::NOT_EQUAL:
    return this->emitNullaryExpression(K::WHILST_NOT_EQUAL);
  }
  RQ_UNREACHABLE();
}

void RequiteEmitter::emitArithmeticStep(rq::ArithmeticStepKind step) {
  using S = rq::ArithmeticStepKind;
  using K = rq::Keyword;
  switch (step) {
  case S::NONE:
    return this->emitNullaryExpression(K::DO_NOTHING);
  case S::ADD:
    return this->emitNullaryExpression(K::DO_ADD);
  case S::SUBTRACT:
    return this->emitNullaryExpression(K::DO_SUBTRACT);
  case S::MULTIPLY:
    return this->emitNullaryExpression(K::DO_MULTIPLY);
  case S::DIVIDE:
    return this->emitNullaryExpression(K::DO_DIVIDE);
  case S::MODULUS:
    return this->emitNullaryExpression(K::DO_MODULUS);
  case S::WRAPPING_ADD:
    return this->emitNullaryExpression(K::DO_WRAPPING_ADD);
  case S::WRAPPING_SUBTRACT:
    return this->emitNullaryExpression(K::DO_WRAPPING_SUBTRACT);
  case S::WRAPPING_MULTIPLY:
    return this->emitNullaryExpression(K::DO_WRAPPING_MULTIPLY);
  case S::SATURATING_ADD:
    return this->emitNullaryExpression(K::DO_SATURATING_ADD);
  case S::SATURATING_SUBTRACT:
    return this->emitNullaryExpression(K::DO_SATURATING_SUBTRACT);
  case S::SATURATING_MULTIPLY:
    return this->emitNullaryExpression(K::DO_SATURATING_MULTIPLY);
  }
  RQ_UNREACHABLE();
}

void RequiteEmitter::emitArithmeticSequenceSubsymbol(
    const rq::ArithmeticSequenceSubsymbol &sequence) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_SEQUENCE)
                    << " ";
  this->emitArithmeticCondition(sequence.getCondition());
  this->getOutput() << ", ";
  this->emitArithmeticStep(sequence.getStep());
  this->getOutput() << "]";
}

void RequiteEmitter::emitTrip(const rq::Trip &trip) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_TRIP);
  for (const rq::Entity &item : trip.getConstItemSubrange()) {
    this->getOutput() << " ";
    this->emitEntity(item);
    this->getOutput() << ",";
  }
  this->getOutput() << "]";
}

void RequiteEmitter::emitUniqueEager(const rq::UniqueEager &declaration) {
  RQ_ASSERT(!declaration.getUniqueName().empty(), "unique name not set");
  this->emitName(rq::Name(declaration.getUniqueName()));
  this->getOutput() << ".[eager].[reflect]";
}

void RequiteEmitter::emitEnumerator(const rq::Enumerator &enumerator) {
  const rq::SymbolTable &container =
      rq::dereferencePtr(enumerator.getContainerPtr());
  this->emitFullPath(container);
  this->getOutput() << ".";
  this->emitName(enumerator.getName());
  this->getOutput() << ".[reflect]";
}

void RequiteEmitter::emitNamespace(const rq::Namespace &namespace_) {
  this->emitFullPath(namespace_);
  this->getOutput() << ".[reflect]";
}

void RequiteEmitter::emitEagerScope(const rq::EagerScope &scope) {
  this->emitModule(rq::dereferencePtr(scope.getModulePtr()));
  this->getOutput() << ".[" << rq::getName(rq::Keyword::SCOPE_WITH_UID) << " "
                    << scope.getUid() << "]";
}

void RequiteEmitter::emitJuxtType(const rq::JuxtType &type) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_JUXT_TYPE);
  for (const rq::QualifiedType &item : type.getConstItemSubrange()) {
    this->getOutput() << " ";
    this->emitQualifiedType(item);
    this->getOutput() << ",";
  }
  this->getOutput() << "]";
}

void RequiteEmitter::emitModifiers(rq::ModifierFuseFlags flags) {
  for (unsigned i = 1; i < rq::getUnderlyingValue(rq::ModifierKind::LAST);
       ++i) {
    const auto modifier = static_cast<rq::ModifierKind>(i);
    const auto flag = rq::getFuseFlags(modifier);
    if (flag != rq::ModifierFuseFlags::NONE) {
      if (rq::getHasAll(flags, flag)) {
        this->getOutput() << rq::getName(modifier) << " ";
      }
    }
  }
}

void RequiteEmitter::emitParameter(const rq::Parameter &parameter) {
  this->emitModifiers(parameter.getModifierFuseFlags() &
                      ~rq::ModifierFuseFlags::LOCATION);
  this->getOutput() << rq::getName(rq::Keyword::LOCATION)
                    << "::" << parameter.getLocation() << " ";
  if (!parameter.getName().getIsEmpty()) {
    this->emitName(parameter.getName());
  }
  this->getOutput() << ":";
  this->emitQualifiedType(parameter.getType());
  if (parameter.getDefaultPtr() == nullptr) {
    return;
  }
  const rq::Entity &default_ = rq::dereferencePtr(parameter.getDefaultPtr());
  this->getOutput() << "=";
  this->emitEntity(default_);
}

void RequiteEmitter::emitModifierTrip(rq::ModifierFuseFlags flags,
                                      unsigned location) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_TRIP);
  for (unsigned i = 1; i < rq::getUnderlyingValue(rq::ModifierKind::LAST);
       ++i) {
    const auto modifier = static_cast<rq::ModifierKind>(i);
    if (modifier == rq::ModifierKind::LOCATION) {
      continue;
    }
    const auto flag = rq::getFuseFlags(modifier);
    if (flag != rq::ModifierFuseFlags::NONE) {
      if (rq::getHasAll(flags, flag)) {
        this->getOutput() << " [" << rq::getName(modifier) << "],";
      }
    }
  }
  this->getOutput() << " " << rq::getName(rq::Keyword::LOCATION)
                    << "::" << location << ",";
  this->getOutput() << "]";
}

void RequiteEmitter::emitParameterArguments(const rq::Parameter &parameter) {
  this->emitName(parameter.getName());
  this->getOutput() << ", ";
  this->emitQualifiedType(parameter.getType());
  this->getOutput() << ", ";
  this->emitModifierTrip(parameter.getModifierFuseFlags(),
                         parameter.getLocation());
}

void RequiteEmitter::emitParameterChain(const rq::Parameter &parameter) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_PARAMETER)
                    << " ";
  this->emitParameterArguments(parameter);
  this->getOutput() << "]";
  for (const rq::Parameter *next_ptr = parameter.getNextPtr();
       next_ptr != nullptr; next_ptr = next_ptr->getNextPtr()) {
    this->getOutput() << ".[" << rq::getName(rq::Keyword::NEXT_AFTER) << " ";
    this->emitParameterArguments(rq::dereferencePtr(next_ptr));
    this->getOutput() << "]";
  }
}

void RequiteEmitter::emitParameters(const rq::ParameterList &parameters) {
  using F = rq::ParameterInfoFlags;
  std::vector<const rq::Parameter *> items;
  for (const rq::Parameter &parameter :
       parameters.getConstParameterSubrange()) {
    items.push_back(&parameter);
  }
  bool nonpositional = false;
  bool locked = false;
  for (std::size_t i = 0; i < items.size(); ++i) {
    const auto flags = items[i]->getParameterFlags();
    if (i != 0)
      this->getOutput() << ", ";
    if (!locked) {
      if (rq::getHasAll(flags, F::LOCKED)) {
        this->getOutput() << "| ";
        locked = true;
      }
    } else if (!nonpositional) {
      if (rq::getHasAll(flags, F::NONPOSITIONAL)) {
        this->getOutput() << "> ";
        nonpositional = true;
      }
    }
    this->emitParameter(*items[i]);
    if (rq::getHasAll(flags, F::POSITIONAL)) {
      if (i + 1 == items.size()) {
        this->getOutput() << " <";
      } else {
        const auto next_flags = items[i + 1]->getParameterFlags();
        if (!rq::getHasAll(next_flags, F::POSITIONAL)) {
          if (!rq::getHasAll(next_flags, F::LOCKED)) {
            this->getOutput() << " <";
          }
        }
      }
    }
  }
}

void RequiteEmitter::emitSignatureType(const rq::SignatureType &type) {
  this->getOutput() << "(";
  this->emitParameters(type);
  this->getOutput() << ") ";
  if (!type.getReturnName().getIsEmpty()) {
    this->emitName(type.getReturnName());
    this->getOutput() << ":";
  }
  this->emitQualifiedType(type.getReturnType());
}

void RequiteEmitter::emitLayoutType(const rq::LayoutType &type) {
  this->getOutput() << "{";
  this->emitParameters(type);
  this->getOutput() << "}";
}

void RequiteEmitter::emitPlacementType(const rq::PlacementType &type) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_PLACEMENT)
                    << " ";
  this->emitProc(type.getProc());
  this->getOutput() << "]";
}

void RequiteEmitter::emitUnidentifiedSynonymType(
    const rq::UnidentifiedSynonymType &type) {
  this->emitSynonymType(type);
}

void RequiteEmitter::emitIdentifiedSynonymType(
    const rq::IdentifiedSynonymType &type) {
  this->emitSynonymType(type);
}

void RequiteEmitter::emitSynonymType(const rq::SynonymType &type) {
  this->emitModule(type.getModule());
  this->getOutput() << ".[" << rq::getName(rq::Keyword::SYNONYM_WITH_UID) << " "
                    << type.getUid() << "]";
}

void RequiteEmitter::emitCompositionType(const rq::CompositionType &type) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_COMPOSITION);
  for (const rq::Interface &interface : type.getConstInterfaceSubrange()) {
    this->getOutput() << " ";
    this->emitInterface(interface);
    this->getOutput() << ",";
  }
  this->getOutput() << "]";
}

void RequiteEmitter::emitLazyOverload(const rq::LazyDeclaration &declaration) {
  this->emitFullPath(declaration);
  this->getOutput() << ".[overload]"; // TODO fix for proc overloads
}

void RequiteEmitter::emitLazyVariableOverload(
    const rq::LazyVariableOverload &overload) {
  this->emitFullPath(overload);
  this->getOutput() << ".[reflect].[overload]";
}

void RequiteEmitter::emitLazyTemplate(const rq::LazyDeclaration &declaration) {
  this->emitFullPath(declaration);
  this->getOutput() << ".[template]"; // TODO fix this to resovle overload
}

void RequiteEmitter::emitPolymorph(const rq::Polymorph &polymorph) {
  this->emitFullPath(rq::dereferencePtr(polymorph.getContainerPtr()));
  this->getOutput() << ".";
  this->emitName(polymorph.getName());
  if (polymorph.getSymbolKind() == rq::SymbolKind::LAZY_VARIABLE_POLYMORPH) {
    this->getOutput() << ".[reflect]";
  }
  this->getOutput() << ".[" << rq::getName(rq::Keyword::POLYMORPH) << "]";
}

void RequiteEmitter::emitProc(const rq::Proc &proc) {
  std::ignore = proc;
  RQ_TODO_IMPLEMENTATION();
}

void RequiteEmitter::emitQualifiedType(const rq::QualifiedType &type) {
  using K = rq::Keyword;
  const rq::QualifierFuseFlags flags = type.getFlags();
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_MUT)) {
    this->emitNullaryExpression(K::NO_MUT);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::MUT)) {
    this->emitNullaryExpression(K::MUT);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::PARTIAL_MUT)) {
    this->emitNullaryExpression(K::PARTIAL_MUT);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_VOLATILE)) {
    this->emitNullaryExpression(K::NO_VOLATILE);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::VOLATILE)) {
    this->emitNullaryExpression(K::VOLATILE);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_ATOMIC)) {
    this->emitNullaryExpression(K::NO_ATOMIC);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::ATOMIC)) {
    this->emitNullaryExpression(K::ATOMIC);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_NULL_TERMINATE)) {
    this->emitNullaryExpression(K::NO_NULL_TERMINATE);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NULL_TERMINATE)) {
    this->emitNullaryExpression(K::NULL_TERMINATE);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_DETACH)) {
    this->emitNullaryExpression(K::NO_DETACH);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::DETACH)) {
    this->emitNullaryExpression(K::DETACH);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_MARGIN)) {
    this->emitNullaryExpression(K::NO_MARGIN);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::MARGIN)) {
    this->emitNullaryExpression(K::MARGIN);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::MARGIN_WITH_ATTACHMENT)) {
    this->emitNullaryExpression(K::MARGIN);
    this->getOutput() << ".." << type.getMargin() << ".[as [USize]]\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_THROWS)) {
    this->emitNullaryExpression(K::NO_THROWS);
    this->getOutput() << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::THROWS)) {
    this->emitNullaryExpression(K::THROWS);
    this->getOutput() << "\\";
  }
  this->emitEntity(type.getType());
}

void RequiteEmitter::emitImport(const rq::Import &import) {
  const rq::Module &module = import.getModule();
  const rq::Module &imported = import.getImported();
  this->emitModule(module);
  std::string import_path_literal =
      rq::emitStringLiteral(imported.getExtensionlessPath());
  this->getOutput() << ".[import " << import_path_literal << ".[of [Utf8]]";
}

void RequiteEmitter::emitWrap(const rq::Wrap &wrap) {
  this->emitEntity(wrap.getSubsymbol());
  this->getOutput() << "@";
  this->emitEntity(wrap.getSymbol());
}

void RequiteEmitter::emitSpecializedArraySubsymbol(
    const rq::SpecializedArraySubsymbol &array) {
  this->getOutput() << "[" << rq::getName(rq::Keyword::INSTANTIATE_ARRAY) << " "
                    << array.getCount() << ".[ [USize]]]";
}

void RequiteEmitter::emitName(rq::Name name) {
  if (name.getIsEmpty()) {
    this->getOutput() << "\"\".[as [Utf8]].[as_identifier]";
    return;
  }
  if (name.getKeyword() != rq::Keyword::NONE) {
    this->emitNullaryExpression(name.getKeyword());
    return;
  }
  std::string name_text = rq::emitStringLiteral(name.getText());
  this->getOutput() << name_text << ".[as [Utf8]].[as_identifier]";
}

void RequiteEmitter::emitFullPath(const rq::SymbolTable &table) {
  if (llvm::isa<rq::Module>(table)) {
    const rq::Module &module = llvm::cast<rq::Module>(table);
    this->emitModule(module);
    return;
  }
  if (llvm::isa<rq::CTable>(table)) {
    this->emitNullaryExpression(rq::Keyword::C);
    return;
  }
  const rq::NamedTable &named = llvm::cast<rq::NamedTable>(table);
  const rq::SymbolTable &container =
      rq::dereferencePtr(named.getContainerPtr());
  this->emitFullPath(container);
  this->getOutput() << ".";
  this->emitName(named.getName());
}

void RequiteEmitter::emitModule(const rq::Module &module) {
  std::string path_string =
      rq::emitStringLiteral(module.getExtensionlessPath());
  this->getOutput() << path_string << ".[of [Utf8]].[module]";
}

void RequiteEmitter::emitRealization(const rq::Realization &realization) {
  const rq::QualifiedType &reciever = realization.getReciever();
  this->emitQualifiedType(reciever);
  this->getOutput() << "==>";
  // const rq::Interface& interface = realization.getInterface();
  // this->emitInterface(interface);
}

void RequiteEmitter::emitConformity(const rq::Conformity &conformity) {
  std::ignore = conformity;
  // const rq::Adapter& adapter = conformity.getAdapter();
  // this->emitAdapter(adpater);
  this->getOutput() << "-->";
  // const rq::Interface& interface = conformity.getInterface();
  // this->emitInterface(interface);
}

void RequiteEmitter::emitAdaption(const rq::Adaption &adaption) {
  std::ignore = adaption;
  this->getOutput() << "[Adaption " << "etc" << "," << "etc" << "]";
}

void RequiteEmitter::emitEntity(const rq::Entity &entity) {
  using S = rq::SymbolKind;
  using K = rq::Keyword;
  if (rq::getIsKeyword(entity.getId())) {
    this->emitExpression(llvm::cast<rq::Expression>(entity), 0);
  } else if (rq::getIsSymbolKind(entity.getId())) {
    switch (entity.getSymbolKind()) {
    case S::SEQUENCE_CONDITION_TYPE:
      this->emitNullaryExpression(K::SEQUENCE_CONDITION_TYPE);
      break;
    case S::SEQUENCE_STEP_TYPE:
      this->emitNullaryExpression(K::SEQUENCE_STEP_TYPE);
      break;
    case S::INTEGER_LITERAL_TYPE:
      this->emitNullaryExpression(K::INTEGER_LITERAL_TYPE);
      break;
    case S::FLOAT_LITERAL_TYPE:
      this->emitNullaryExpression(K::FLOAT_LITERAL_TYPE);
      break;
    case S::STRING_LITERAL_TYPE:
      this->emitNullaryExpression(K::STRING_LITERAL_TYPE);
      break;
    case S::CODEUNIT_LITERAL_TYPE:
      this->emitNullaryExpression(K::CODEUNIT_LITERAL_TYPE);
      break;
    case S::UNKNOWN_TYPE:
      this->emitNullaryExpression(K::UNKNOWN);
      break;
    case S::INFERENCE_TYPE:
      this->emitNullaryExpression(K::INFERENCE);
      break;
    case S::VOID_TYPE:
      this->emitNullaryExpression(K::VOID);
      break;
    case S::NO_RETURN_TYPE:
      this->emitNullaryExpression(K::NO_RETURN);
      break;
    case S::EXPRESSION_TYPE:
      this->emitNullaryExpression(K::EXPRESSION);
      break;
    case S::EXPRESSION_RANGE_TYPE:
      this->emitNullaryExpression(K::EXPRESSION_RANGE_TYPE);
      break;
    case S::SYMBOL_RANGE_TYPE:
      this->emitNullaryExpression(K::SYMBOL_RANGE_TYPE);
      break;
    case S::FITTING_FSINT_TYPE:
      this->emitNullaryExpression(K::FSINT);
      break;
    case S::FITTING_FUINT_TYPE:
      this->emitNullaryExpression(K::FUINT);
      break;
    case S::FITTING_LSINT_TYPE:
      this->emitNullaryExpression(K::LSINT);
      break;
    case S::FITTING_LUINT_TYPE:
      this->emitNullaryExpression(K::LUINT);
      break;
    case S::BOOLEAN_TYPE:
      this->emitNullaryExpression(K::BOOL);
      break;
    case S::HALF_TYPE:
      this->emitNullaryExpression(K::HALF);
      break;
    case S::SINGLE_TYPE:
      this->emitNullaryExpression(K::SINGLE);
      break;
    case S::DOUBLE_TYPE:
      this->emitNullaryExpression(K::DOUBLE);
      break;
    case S::QUADRUPLE_TYPE:
      this->emitNullaryExpression(K::QUADRUPLE);
      break;
    case S::SINT_TYPE:
      this->emitNullaryExpression(K::SINT);
      break;
    case S::UINT_TYPE:
      this->emitNullaryExpression(K::UINT);
      break;
    case S::SSIZE_TYPE:
      this->emitNullaryExpression(K::SSIZE);
      break;
    case S::USIZE_TYPE:
      this->emitNullaryExpression(K::USIZE);
      break;
    case S::SINDEX_TYPE:
      this->emitNullaryExpression(K::SINDEX);
      break;
    case S::UINDEX_TYPE:
      this->emitNullaryExpression(K::UINDEX);
      break;
    case S::CHAR_TYPE:
      this->emitNullaryExpression(K::CHAR);
      break;
    case S::BINARY16_TYPE:
      this->emitNullaryExpression(K::BINARY16);
      break;
    case S::BINARY32_TYPE:
      this->emitNullaryExpression(K::BINARY32);
      break;
    case S::BINARY64_TYPE:
      this->emitNullaryExpression(K::BINARY64);
      break;
    case S::BINARY128_TYPE:
      this->emitNullaryExpression(K::BINARY128);
      break;
    case S::BFLOAT16_TYPE:
      this->emitNullaryExpression(K::BFLOAT16);
      break;
    case S::ASCII_TYPE:
      this->emitNullaryExpression(K::ASCII);
      break;
    case S::UTF8_TYPE:
      this->emitNullaryExpression(K::UTF8);
      break;
    case S::SCALED_SINT_TYPE:
      [[fallthrough]];
    case S::SCALED_UINT_TYPE:
      [[fallthrough]];
    case S::SCALED_FSINT_TYPE:
      [[fallthrough]];
    case S::SCALED_FUINT_TYPE:
      [[fallthrough]];
    case S::SCALED_LSINT_TYPE:
      [[fallthrough]];
    case S::SCALED_LUINT_TYPE: {
      const rq::ScaledPrimitiveType &type =
          llvm::cast<rq::ScaledPrimitiveType>(entity);
      llvm::StringRef name;
      switch (type.getSymbolKind()) {
      case S::SCALED_SINT_TYPE:
        name = rq::getName(K::SINT);
        break;
      case S::SCALED_UINT_TYPE:
        name = rq::getName(K::UINT);
        break;
      case S::SCALED_FSINT_TYPE:
        name = rq::getName(K::FSINT);
        break;
      case S::SCALED_FUINT_TYPE:
        name = rq::getName(K::FUINT);
        break;
      case S::SCALED_LSINT_TYPE:
        name = rq::getName(K::LSINT);
        break;
      case S::SCALED_LUINT_TYPE:
        name = rq::getName(K::LUINT);
        break;
      default:
        RQ_UNREACHABLE();
      }
      this->getOutput() << "[" << name << " " << type.getDepth()
                        << ".[as [USize]]]";
    } break;
    case S::NO_MODIFIER:
      this->emitNullaryExpression(K::NO_MODIFIER);
      break;
    case S::ANCHOR_MODIFIER:
      this->emitNullaryExpression(K::ANCHOR);
      break;
    case S::INITS_MODIFIER:
      this->emitNullaryExpression(K::INITS);
      break;
    case S::RESIDENT_MODIFIER:
      this->emitNullaryExpression(K::RESIDENT);
      break;
    case S::FLANK_MODIFIER:
      this->emitNullaryExpression(K::FLANK);
      break;
    case S::TRANSPARENT_MODIFIER:
      this->emitNullaryExpression(K::TRANSPARENT);
      break;
    case S::OPAQUE_MODIFIER:
      this->emitNullaryExpression(K::OPAQUE);
      break;
    case S::PRIVATE_MODIFIER:
      this->emitNullaryExpression(K::PRIVATE);
      break;
    case S::PUBLIC_MODIFIER:
      this->emitNullaryExpression(K::PUBLIC);
      break;
    case S::INTERNAL_MODIFIER:
      this->emitNullaryExpression(K::INTERNAL);
      break;
    case S::EXPORT_MODIFIER:
      this->emitNullaryExpression(K::EXPORT);
      break;
    case S::MUTABLE_MODIFIER:
      this->emitNullaryExpression(K::MUTABLE);
      break;
    case S::PARTIALLY_MUTABLE_MODIFIER:
      this->emitNullaryExpression(K::PARTIALLY_MUTABLE);
      break;
    case S::CONSTANT_MODIFIER:
      this->emitNullaryExpression(K::CONSTANT);
      break;
    case S::EAGER_MODIFIER:
      this->emitNullaryExpression(K::EAGER);
      break;
    case S::LAZY_MODIFIER:
      this->emitNullaryExpression(K::LAZY);
      break;
    case S::POST_MODIFIER:
      this->emitNullaryExpression(K::POST);
      break;
    case S::PRE_MODIFIER:
      this->emitNullaryExpression(K::PRE);
      break;
    case S::ALIAS_MODIFIER:
      this->emitNullaryExpression(K::ALIAS);
      break;
    case S::ENUMERATOR_MODIFIER:
      this->emitNullaryExpression(K::ENUMERATOR);
      break;
    case S::CONCEPT_MODIFIER:
      this->emitNullaryExpression(K::CONCEPT);
      break;
    case S::SPLIT_MODIFIER:
      this->emitNullaryExpression(K::SPLIT);
      break;
    case S::RUNTIME_MODIFIER:
      this->emitNullaryExpression(K::RUNTIME);
      break;
    case S::COMTIME_MODIFIER:
      this->emitNullaryExpression(K::COMTIME);
      break;
    case S::ANYTIME_MODIFIER:
      this->emitNullaryExpression(K::ANYTIME);
      break;
    case S::PRESET_MODIFIER:
      this->emitNullaryExpression(K::PRESET);
      break;
    case S::SINGLETON_MODIFIER:
      this->emitNullaryExpression(K::SINGLETON);
      break;
    case S::CAPTURE_MODIFIER:
      this->emitNullaryExpression(K::CAPTURE);
      break;
    case S::LINKED_MODIFIER:
      this->emitNullaryExpression(K::LINKED);
      break;
    case S::INLINE_MODIFIER:
      this->emitNullaryExpression(K::INLINE);
      break;
    case S::PURE_MODIFIER:
      this->emitNullaryExpression(K::PURE);
      break;
    case S::IMPURE_MODIFIER:
      this->emitNullaryExpression(K::IMPURE);
      break;
    case S::STANDARD_MANGLE_MODIFIER:
      this->emitNullaryExpression(K::STANDARD_MANGLE);
      break;
    case S::MANGLE_MODIFIER:
      this->emitNullaryExpression(K::MANGLE);
      break;
    case S::PAD_MODIFIER:
      this->emitNullaryExpression(K::PAD);
      break;
    case S::PACK_MODIFIER:
      this->emitNullaryExpression(K::PACK);
      break;
    case S::EQUIVOCAL_MODIFIER:
      this->emitNullaryExpression(K::EQUIVOCAL);
      break;
    case S::LIKELY_MODIFIER:
      this->emitNullaryExpression(K::LIKELY);
      break;
    case S::UNLIKELY_MODIFIER:
      this->emitNullaryExpression(K::UNLIKELY);
      break;
    case S::SUPPORTED_MODIFIER:
      this->emitNullaryExpression(K::SUPPORTED);
      break;
    case S::DEPRECIATED_MODIFIER:
      this->emitNullaryExpression(K::DEPRECIATED);
      break;
    case S::EXPERIMENTAL_MODIFIER:
      this->emitNullaryExpression(K::EXPERIMENTAL);
      break;
    case S::MOVABLE_MODIFIER:
      this->emitNullaryExpression(K::MOVEABLE);
      break;
    case S::COPYABLE_MODIFIER:
      this->emitNullaryExpression(K::COPYABLE);
      break;
    case S::INVARIADIC_MODIFIER:
      this->emitNullaryExpression(K::INVARIADIC);
      break;
    case S::VARIADIC_MODIFIER:
      this->emitNullaryExpression(K::VARIADIC);
      break;
    case S::POLYADIC_MODIFIER:
      this->emitNullaryExpression(K::POLYADIC);
      break;
    case S::BEST_LOCATION_MODIFIER:
      this->emitNullaryExpression(K::BEST_LOCATION);
      break;
    case S::LOCATION_MODIFIER:
      this->emitNullaryExpression(K::LOCATION);
      break;
    case S::TEMPLATE_MODIFIER:
      this->emitNullaryExpression(K::TEMPLATE);
      break;
    case S::OVERLOAD_MODIFIER:
      this->emitNullaryExpression(K::OVERLOAD);
      break;
    case S::CONSTRAINT_MODIFIER:
      this->emitNullaryExpression(K::CONSTRAINT);
      break;
    case S::MANUAL_MODIFIER:
      this->emitNullaryExpression(K::MANUAL);
      break;
    case S::AUTO_MODIFIER:
      this->emitNullaryExpression(K::AUTO);
      break;
    case S::DIRECT_MODIFIER:
      this->emitNullaryExpression(K::DIRECT);
      break;
    case S::VIRTUAL_MODIFIER:
      this->emitNullaryExpression(K::VIRTUAL);
      break;
    case S::REQUIRE_MODIFIER:
      this->emitNullaryExpression(K::REQUIRE);
      break;
    case S::ENSURE_MODIFIER:
      this->emitNullaryExpression(K::ENSURE);
      break;
    case S::NO_MUT_QUALIFIER:
      this->emitNullaryExpression(K::NO_MUT);
      break;
    case S::PARTIAL_MUT_QUALIFIER:
      this->emitNullaryExpression(K::PARTIAL_MUT);
      break;
    case S::MUT_QUALIFIER:
      this->emitNullaryExpression(K::MUT);
      break;
    case S::NO_VOLATILE_QUALIFIER:
      this->emitNullaryExpression(K::NO_VOLATILE);
      break;
    case S::VOLATILE_QUALIFIER:
      this->emitNullaryExpression(K::VOLATILE);
      break;
    case S::NO_ATOMIC_QUALIFIER:
      this->emitNullaryExpression(K::NO_ATOMIC);
      break;
    case S::ATOMIC_QUALIFIER:
      this->emitNullaryExpression(K::ATOMIC);
      break;
    case S::NO_NULL_TERMINATE_QUALIFIER:
      this->emitNullaryExpression(K::NO_NULL_TERMINATE);
      break;
    case S::NULL_TERMINATE_QUALIFIER:
      this->emitNullaryExpression(K::NULL_TERMINATE);
      break;
    case S::NO_MARGIN_QUALIFIER:
      this->emitNullaryExpression(K::NO_MARGIN);
      break;
    case S::MARGIN_QUALIFIER:
      this->emitNullaryExpression(K::MARGIN);
      break;
    case S::NO_DETACH_QUALIFIER:
      this->emitNullaryExpression(K::NO_DETACH);
      break;
    case S::DETACH_QUALIFIER:
      this->emitNullaryExpression(K::DETACH);
      break;
    case S::NO_THROWS_QUALIFIER:
      this->emitNullaryExpression(K::NO_THROWS);
      break;
    case S::THROWS_QUALIFIER:
      this->emitNullaryExpression(K::THROWS);
      break;
    case S::ANY_CONCEPT:
      this->emitNullaryExpression(K::ANY_CONCEPT);
      break;
    case S::TYPE_CONCEPT:
      this->emitNullaryExpression(K::TYPE_CONCEPT);
      break;
    case S::COMTIME_CONCEPT:
      this->emitNullaryExpression(K::COMTIME_CONCEPT);
      break;
    case S::RUNTIME_CONCEPT:
      this->emitNullaryExpression(K::RUNTIME_CONCEPT);
      break;
    case S::ANYTIME_CONCEPT:
      this->emitNullaryExpression(K::ANYTIME_CONCEPT);
      break;
    case S::ITERATOR_CONCEPT:
      this->emitNullaryExpression(K::ITERATOR_CONCEPT);
      break;
    case S::ROUTE_CONCEPT:
      this->emitNullaryExpression(K::ROUTE_CONCEPT);
      break;
    case S::FIGURATIVE_CONCEPT:
      this->emitNullaryExpression(K::FIGURATIVE_CONCEPT);
      break;
    case S::REFLECTION_CONCEPT:
      this->emitNullaryExpression(K::REFLECTION_CONCEPT);
      break;
    case S::PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(K::PRIMITIVE_CONCEPT);
      break;
    case S::FITTING_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(K::FITTING_PRIMITIVE_CONCEPT);
      break;
    case S::PLATFORM_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(K::PLATFORM_PRIMITIVE_CONCEPT);
      break;
    case S::STANDARD_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(K::STANDARD_PRIMITIVE_CONCEPT);
      break;
    case S::SCALED_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(K::SCALED_PRIMITIVE_CONCEPT);
      break;
    case S::SIGNED_CONCEPT:
      this->emitNullaryExpression(K::SIGNED_CONCEPT);
      break;
    case S::UNSIGNED_CONCEPT:
      this->emitNullaryExpression(K::UNSIGNED_CONCEPT);
      break;
    case S::INT_CONCEPT:
      this->emitNullaryExpression(K::INT_CONCEPT);
      break;
    case S::EXACT_INT_CONCEPT:
      this->emitNullaryExpression(K::EXACT_INT_CONCEPT);
      break;
    case S::FAST_INT_CONCEPT:
      this->emitNullaryExpression(K::FAST_INT_CONCEPT);
      break;
    case S::LEAST_INT_CONCEPT:
      this->emitNullaryExpression(K::LEAST_INT_CONCEPT);
      break;
    case S::FLOAT_CONCEPT:
      this->emitNullaryExpression(K::FLOAT_CONCEPT);
      break;
    case S::BINARY_CONCEPT:
      this->emitNullaryExpression(K::BINARY_CONCEPT);
      break;
    case S::BFLOAT_CONCEPT:
      this->emitNullaryExpression(K::BFLOAT_CONCEPT);
      break;
    case S::CONCEPT_CONCEPT:
      this->emitNullaryExpression(K::CONCEPT_CONCEPT);
      break;
    case S::SUBSYMBOL_CONCEPT:
      this->emitNullaryExpression(K::SUBSYMBOL_CONCEPT);
      break;
    case S::ARRAY_CONCEPT:
      this->emitNullaryExpression(K::ARRAY_CONCEPT);
      break;
    case S::REF_CONCEPT:
      this->emitNullaryExpression(K::REF_CONCEPT);
      break;
    case S::PTR_CONCEPT:
      this->emitNullaryExpression(K::PTR_CONCEPT);
      break;
    case S::SLICE_CONCEPT:
      this->emitNullaryExpression(K::SLICE_CONCEPT);
      break;
    case S::SPLIT_CONCEPT:
      this->emitNullaryExpression(K::SPLIT_CONCEPT);
      break;
    case S::MODULE_CONCEPT:
      this->emitNullaryExpression(K::MODULE_CONCEPT);
      break;
    case S::IMPORT_CONCEPT:
      this->emitNullaryExpression(K::IMPORT_CONCEPT);
      break;
    case S::PORTAL_CONCEPT:
      this->emitNullaryExpression(K::PORTAL_CONCEPT);
      break;
    case S::REALIZATION_CONCEPT:
      this->emitNullaryExpression(K::REALIZATION_CONCEPT);
      break;
    case S::CONFORMITY_CONCEPT:
      this->emitNullaryExpression(K::CONFORMITY_CONCEPT);
      break;
    case S::ADAPTION_CONCEPT:
      this->emitNullaryExpression(K::ADAPTION_CONCEPT);
      break;
    case S::TRIP_CONCEPT:
      this->emitNullaryExpression(K::TRIP_CONCEPT);
      break;
    case S::JUXT_CONCEPT:
      this->emitNullaryExpression(K::JUXT_CONCEPT);
      break;
    case S::ARITHMETIC_SEQUENCE_CONCEPT:
      this->emitNullaryExpression(K::ARITHMETIC_SEQUENCE_CONCEPT);
      break;
    case S::ARITHMETIC_INTERVAL_CONCEPT:
      this->emitNullaryExpression(K::ARITHMETIC_INTERVAL_CONCEPT);
      break;
    case S::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT:
      this->emitNullaryExpression(K::INFINITE_ARITHMETIC_SEQUENCE_CONCEPT);
      break;
    case S::FINITE_ARITHMETIC_SEQUENCE_CONCEPT:
      this->emitNullaryExpression(K::FINITE_ARITHMETIC_SEQUENCE_CONCEPT);
      break;
    case S::EAGER_DECLARATION_CONCEPT:
      this->emitNullaryExpression(K::EAGER_DECLARATION_CONCEPT);
      break;
    case S::UNIQUE_EAGER_CONCEPT:
      this->emitNullaryExpression(K::UNIQUE_EAGER_CONCEPT);
      break;
    case S::ANCHOR_CONCEPT:
      this->emitNullaryExpression(K::ANCHOR_CONCEPT);
      break;
    case S::ENUMERATOR_CONCEPT:
      this->emitNullaryExpression(K::ENUMERATOR_CONCEPT);
      break;
    case S::VARIABLE_CONCEPT:
      this->emitNullaryExpression(K::VARIABLE_CONCEPT);
      break;
    case S::EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(K::EAGER_VARIABLE_CONCEPT);
      break;
    case S::POST_EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(K::POST_EAGER_VARIABLE_CONCEPT);
      break;
    case S::PRE_EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(K::PRE_EAGER_VARIABLE_CONCEPT);
      break;
    case S::PARAMETER_CONCEPT:
      this->emitNullaryExpression(K::PARAMETER_CONCEPT);
      break;
    case S::SIGNATURE_PARAMETER_CONCEPT:
      this->emitNullaryExpression(K::SIGNATURE_PARAMETER_CONCEPT);
      break;
    case S::LAYOUT_PARAMETER_CONCEPT:
      this->emitNullaryExpression(K::LAYOUT_PARAMETER_CONCEPT);
      break;
    case S::PARAMETER_LIST_CONCEPT:
      this->emitNullaryExpression(K::PARAMETER_LIST_CONCEPT);
      break;
    case S::SIGNATURE_CONCEPT:
      this->emitNullaryExpression(K::SIGNATURE_CONCEPT);
      break;
    case S::LAYOUT_CONCEPT:
      this->emitNullaryExpression(K::LAYOUT_CONCEPT);
      break;
    case S::PLACEMENT_CONCEPT:
      this->emitNullaryExpression(K::PLACEMENT_CONCEPT);
      break;
    case S::COMPOSITION_CONCEPT:
      this->emitNullaryExpression(K::COMPOSITION_CONCEPT);
      break;
    case S::SYNONYM_CONCEPT:
      this->emitNullaryExpression(K::SYNONYM_CONCEPT);
      break;
    case S::SYMBOL_TABLE_CONCEPT:
      this->emitNullaryExpression(K::SYMBOL_TABLE_CONCEPT);
      break;
    case S::NAMESPACE_CONCEPT:
      this->emitNullaryExpression(K::NAMESPACE_CONCEPT);
      break;
    case S::EAGER_SCOPING_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::EAGER_SCOPING_STATEMENT_CONCEPT);
      break;
    case S::IF_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::IF_STATEMENT_CONCEPT);
      break;
    case S::ELSE_IF_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::ELSE_IF_STATEMENT_CONCEPT);
      break;
    case S::ELSE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::ELSE_STATEMENT_CONCEPT);
      break;
    case S::SWITCH_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::SWITCH_STATEMENT_CONCEPT);
      break;
    case S::CASE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::CASE_STATEMENT_CONCEPT);
      break;
    case S::FOR_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::FOR_STATEMENT_CONCEPT);
      break;
    case S::WHILE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::WHILE_STATEMENT_CONCEPT);
      break;
    case S::SCOPE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(K::SCOPE_STATEMENT_CONCEPT);
      break;
    case S::IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::IMPLEMENTATION_CONCEPT);
      break;
    case S::OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::OVERLOAD_CONCEPT);
      break;
    case S::SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::SPECIALIZATION_CONCEPT);
      break;
    case S::TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::TEMPLATE_CONCEPT);
      break;
    case S::CLASS_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::CLASS_IMPLEMENTATION_CONCEPT);
      break;
    case S::CLASS_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::CLASS_OVERLOAD_CONCEPT);
      break;
    case S::CLASS_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::CLASS_SPECIALIZATION_CONCEPT);
      break;
    case S::CLASS_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::CLASS_TEMPLATE_CONCEPT);
      break;
    case S::ENUM_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::ENUM_IMPLEMENTATION_CONCEPT);
      break;
    case S::ENUM_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::ENUM_OVERLOAD_CONCEPT);
      break;
    case S::ENUM_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::ENUM_SPECIALIZATION_CONCEPT);
      break;
    case S::ENUM_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::ENUM_TEMPLATE_CONCEPT);
      break;
    case S::INTERFACE_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::INTERFACE_IMPLEMENTATION_CONCEPT);
      break;
    case S::INTERFACE_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::INTERFACE_OVERLOAD_CONCEPT);
      break;
    case S::INTERFACE_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::INTERFACE_SPECIALIZATION_CONCEPT);
      break;
    case S::INTERFACE_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::INTERFACE_TEMPLATE_CONCEPT);
      break;
    case S::ADAPTER_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::ADAPTER_IMPLEMENTATION_CONCEPT);
      break;
    case S::ADAPTER_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::ADAPTER_OVERLOAD_CONCEPT);
      break;
    case S::ADAPTER_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::ADAPTER_SPECIALIZATION_CONCEPT);
      break;
    case S::ADAPTER_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::ADAPTER_TEMPLATE_CONCEPT);
      break;
    case S::PROC_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::PROC_IMPLEMENTATION_CONCEPT);
      break;
    case S::PROC_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::PROC_OVERLOAD_CONCEPT);
      break;
    case S::PROC_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::PROC_SPECIALIZATION_CONCEPT);
      break;
    case S::PROC_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::PROC_TEMPLATE_CONCEPT);
      break;
    case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT);
      break;
    case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::LAZY_VARIABLE_OVERLOAD_CONCEPT);
      break;
    case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT);
      break;
    case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::LAZY_VARIABLE_TEMPLATE_CONCEPT);
      break;
    case S::ALIAS_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::ALIAS_IMPLEMENTATION_CONCEPT);
      break;
    case S::ALIAS_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::ALIAS_OVERLOAD_CONCEPT);
      break;
    case S::ALIAS_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::ALIAS_SPECIALIZATION_CONCEPT);
      break;
    case S::ALIAS_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::ALIAS_TEMPLATE_CONCEPT);
      break;
    case S::CONCEPT_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::CONCEPT_IMPLEMENTATION_CONCEPT);
      break;
    case S::CONCEPT_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::CONCEPT_OVERLOAD_CONCEPT);
      break;
    case S::CONCEPT_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::CONCEPT_SPECIALIZATION_CONCEPT);
      break;
    case S::CONCEPT_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::CONCEPT_TEMPLATE_CONCEPT);
      break;
    case S::VARIANT_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(K::VARIANT_IMPLEMENTATION_CONCEPT);
      break;
    case S::VARIANT_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(K::VARIANT_OVERLOAD_CONCEPT);
      break;
    case S::VARIANT_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(K::VARIANT_SPECIALIZATION_CONCEPT);
      break;
    case S::VARIANT_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(K::VARIANT_TEMPLATE_CONCEPT);
      break;
    case S::ATTRIBUTE_CONCEPT:
      this->emitNullaryExpression(K::ATTRIBUTE_CONCEPT);
      break;
    case S::MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::MODIFIER_CONCEPT);
      break;
    case S::ANCHOR_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::ANCHOR_MODIFIER_CONCEPT);
      break;
    case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::FORKED_INITIALIZATION_MODIFIER_CONCEPT);
      break;
    case S::CONTAINER_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::CONTAINER_MODIFIER_CONCEPT);
      break;
    case S::VISIBILITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::VISIBILITY_MODIFIER_CONCEPT);
      break;
    case S::ACCESS_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::ACCESS_MODIFIER_CONCEPT);
      break;
    case S::MUTABILITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::MUTABILITY_MODIFIER_CONCEPT);
      break;
    case S::EVALUATION_TIME_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::EVALUATION_TIME_MODIFIER_CONCEPT);
      break;
    case S::DIALECT_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::DIALECT_MODIFIER_CONCEPT);
      break;
    case S::TENURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::TENURE_MODIFIER_CONCEPT);
      break;
    case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::INITIALIZATION_TIME_MODIFIER_CONCEPT);
      break;
    case S::CLOSURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::CLOSURE_MODIFIER_CONCEPT);
      break;
    case S::LINKAGE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::LINKAGE_MODIFIER_CONCEPT);
      break;
    case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::SIDE_EFFECTS_MODIFIER_CONCEPT);
      break;
    case S::MANGLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::MANGLE_MODIFIER_CONCEPT);
      break;
    case S::PACK_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::PACK_MODIFIER_CONCEPT);
      break;
    case S::BRANCH_TREND_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::BRANCH_TREND_MODIFIER_CONCEPT);
      break;
    case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::SUPPORT_NOTICE_MODIFIER_CONCEPT);
      break;
    case S::MOVABLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::MOVABLE_MODIFIER_CONCEPT);
      break;
    case S::COPYABLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::COPYABLE_MODIFIER_CONCEPT);
      break;
    case S::VARIADIC_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::VARIADIC_MODIFIER_CONCEPT);
      break;
    case S::POLYADIC_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::POLYADIC_MODIFIER_CONCEPT);
      break;
    case S::OFFSET_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::OFFSET_MODIFIER_CONCEPT);
      break;
    case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::LAZY_DECLARATION_MODIFIER_CONCEPT);
      break;
    case S::CONSTRAINT_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::CONSTRAINT_MODIFIER_CONCEPT);
      break;
    case S::DEDUCTION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::DEDUCTION_MODIFIER_CONCEPT);
      break;
    case S::VIRTUALITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::VIRTUALITY_MODIFIER_CONCEPT);
      break;
    case S::REQUIRE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::REQUIRE_MODIFIER_CONCEPT);
      break;
    case S::ENSURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(K::ENSURE_MODIFIER_CONCEPT);
      break;
    case S::QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::QUALIFIER_CONCEPT);
      break;
    case S::MUT_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::MUT_QUALIFIER_CONCEPT);
      break;
    case S::VOLATILE_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::VOLATILE_QUALIFIER_CONCEPT);
      break;
    case S::ATOMIC_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::ATOMIC_QUALIFIER_CONCEPT);
      break;
    case S::NULL_TERMINATE_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::NULL_TERMINATE_QUALIFIER_CONCEPT);
      break;
    case S::DETACH_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::DETACH_QUALIFIER_CONCEPT);
      break;
    case S::MARGIN_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::MARGIN_QUALIFIER_CONCEPT);
      break;
    case S::THROWS_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(K::THROWS_QUALIFIER_CONCEPT);
      break;
    case S::VARIADIC_ARGUMENTS_TYPE:
      this->emitNullaryExpression(K::VARIADIC_ARGUMENTS_TYPE);
      break;
    case S::QUALIFIED_TYPE: {
      const rq::QualifiedType &type = llvm::cast<rq::QualifiedType>(entity);
      this->emitQualifiedType(type);
    } break;
    case S::WRAP: {
      const rq::Wrap &wrap = llvm::cast<rq::Wrap>(entity);
      this->emitWrap(wrap);
    } break;
    case S::ARRAY_SUBSYMBOL: {
      this->emitNullaryExpression(K::INSTANTIATE_ARRAY);
    } break;
    case S::SPECIALIZED_ARRAY_SUBSYMBOL: {
      const rq::SpecializedArraySubsymbol &array =
          llvm::cast<rq::SpecializedArraySubsymbol>(entity);
      this->emitSpecializedArraySubsymbol(array);
    } break;
    case S::REF_SUBSYMBOL:
      this->emitNullaryExpression(K::INSTANTIATE_REF);
      break;
    case S::PTR_SUBSYMBOL:
      this->emitNullaryExpression(K::INSTANTIATE_PTR);
      break;
    case S::SLICE_SUBSYMBOL:
      this->emitNullaryExpression(K::INSTANTIATE_SLICE);
      break;
    case S::SPLIT_SUBSYMBOL:
      this->emitNullaryExpression(K::INSTANTIATE_SPLIT);
      break;
    case S::GENERIC_SUBSYMBOL:
      this->emitNullaryExpression(K::INSTANTIATE_GENERIC);
      break;
    case S::ARITHMETIC_INTERVAL_SUBSYMBOL:
      [[fallthrough]];
    case S::INFINITE_ARITHMETIC_SEQUENCE_SUBSYMBOL:
      [[fallthrough]];
    case S::FINITE_ARITHMETIC_SEQUENCE_SUBSYMBOL: {
      const rq::ArithmeticSequenceSubsymbol &sequence =
          llvm::cast<rq::ArithmeticSequenceSubsymbol>(entity);
      this->emitArithmeticSequenceSubsymbol(sequence);
    } break;
    case S::MODULE: {
      const rq::Module &module = llvm::cast<rq::Module>(entity);
      this->emitModule(module);
    } break;
    case S::IMPORT: {
      const rq::Import &import = llvm::cast<rq::Import>(entity);
      this->emitImport(import);
    } break;
    case S::REALIZATION: {
      const rq::Realization &realization = llvm::cast<rq::Realization>(entity);
      this->emitRealization(realization);
    } break;
    case S::CONFORMITY: {
      const rq::Conformity &conformity = llvm::cast<rq::Conformity>(entity);
      this->emitConformity(conformity);
    } break;
    case S::ADAPTION: {
      const rq::Adaption &adaption = llvm::cast<rq::Adaption>(entity);
      this->emitAdaption(adaption);
    } break;
    case S::JUXT_TYPE: {
      const rq::JuxtType &juxt = llvm::cast<rq::JuxtType>(entity);
      this->emitJuxtType(juxt);
    } break;
    case S::TRIP: {
      const rq::Trip &trip = llvm::cast<rq::Trip>(entity);
      this->emitTrip(trip);
    } break;
    case S::ANCHOR: {
      const rq::UniqueEager &declaration = llvm::cast<rq::UniqueEager>(entity);
      this->emitUniqueEager(declaration);
    } break;
    case S::ENUMERATOR: {
      const rq::Enumerator &enumerator = llvm::cast<rq::Enumerator>(entity);
      this->emitEnumerator(enumerator);
    } break;
    case S::POST_EAGER_VARIABLE:
      [[fallthrough]];
    case S::PRE_EAGER_VARIABLE: {
      const rq::UniqueEager &declaration = llvm::cast<rq::UniqueEager>(entity);
      this->emitUniqueEager(declaration);
    } break;
    case S::PARAMETER:
      this->emitParameterChain(llvm::cast<rq::Parameter>(entity));
      break;
    case S::SIGNATURE_TYPE:
      this->emitSignatureType(llvm::cast<rq::SignatureType>(entity));
      break;
    case S::LAYOUT_TYPE:
      this->emitLayoutType(llvm::cast<rq::LayoutType>(entity));
      break;
    case S::PLACEMENT_TYPE:
      this->emitPlacementType(llvm::cast<rq::PlacementType>(entity));
      break;
    case S::COMPOSITION_TYPE:
      this->emitCompositionType(llvm::cast<rq::CompositionType>(entity));
      break;
    case S::SYNONYM_TYPE:
      this->emitUnidentifiedSynonymType(
          llvm::cast<rq::UnidentifiedSynonymType>(entity));
      break;
    case S::IDENTIFIED_SYNONYM_TYPE:
      this->emitIdentifiedSynonymType(
          llvm::cast<rq::IdentifiedSynonymType>(entity));
      break;
    case S::C_TABLE:
      this->emitNullaryExpression(K::C);
      break;
    case S::NAMESPACE:
      this->emitNamespace(llvm::cast<rq::Namespace>(entity));
      break;
    case S::IF_STATEMENT: {
      const rq::IfStatement &scope = llvm::cast<rq::IfStatement>(entity);
      this->emitIfStatement(scope);
    } break;
    case S::ELSE_IF_STATEMENT: {
      const rq::ElseIfStatement &scope =
          llvm::cast<rq::ElseIfStatement>(entity);
      this->emitElseIfStatement(scope);
    } break;
    case S::ELSE_STATEMENT: {
      const rq::ElseStatement &scope = llvm::cast<rq::ElseStatement>(entity);
      this->emitElseStatement(scope);
    } break;
    case S::SWITCH_STATEMENT: {
      const rq::SwitchStatement &scope =
          llvm::cast<rq::SwitchStatement>(entity);
      this->emitSwitchStatement(scope);
    } break;
    case S::CASE_STATEMENT: {
      const rq::CaseStatement &scope = llvm::cast<rq::CaseStatement>(entity);
      this->emitCaseStatement(scope);
    } break;
    case S::FOR_STATEMENT: {
      const rq::ForStatement &scope = llvm::cast<rq::ForStatement>(entity);
      this->emitForStatement(scope);
    } break;
    case S::WHILE_STATEMENT: {
      const rq::WhileStatement &scope = llvm::cast<rq::WhileStatement>(entity);
      this->emitWhileStatement(scope);
    } break;
    case S::SCOPE_STATEMENT: {
      const rq::ScopeStatement &scope = llvm::cast<rq::ScopeStatement>(entity);
      this->emitScopeStatement(scope);
    } break;
    case S::FOLD_STATEMENT: {
      const rq::FoldStatement &scope = llvm::cast<rq::FoldStatement>(entity);
      this->emitFoldStatement(scope);
    } break;
    case S::CLASS_OVERLOAD: {
      const rq::ClassOverload &overload = llvm::cast<rq::ClassOverload>(entity);
      this->emitClassOverload(overload);
    } break;
    case S::ENUM_OVERLOAD: {
      const rq::EnumOverload &overload = llvm::cast<rq::EnumOverload>(entity);
      this->emitEnumOverload(overload);
    } break;
    case S::INTERFACE_OVERLOAD: {
      const rq::InterfaceOverload &overload =
          llvm::cast<rq::InterfaceOverload>(entity);
      this->emitInterfaceOverload(overload);
    } break;
    case S::ADAPTER_OVERLOAD: {
      const rq::AdapterOverload &overload =
          llvm::cast<rq::AdapterOverload>(entity);
      this->emitAdapterOverload(overload);
    } break;
    case S::PROC_OVERLOAD: {
      const rq::ProcOverload &overload = llvm::cast<rq::ProcOverload>(entity);
      this->emitProcOverload(overload);
    } break;
    case S::LAZY_VARIABLE_OVERLOAD: {
      const rq::LazyVariableOverload &overload =
          llvm::cast<rq::LazyVariableOverload>(entity);
      this->emitLazyVariableOverload(overload);
    } break;
    case S::PORTAL:
      RQ_UNREACHABLE();
    case S::ALIAS_OVERLOAD:
      RQ_UNREACHABLE();
    case S::CONCEPT_OVERLOAD: {
      const rq::ConceptOverload &overload =
          llvm::cast<rq::ConceptOverload>(entity);
      this->emitConceptOverload(overload);
    } break;
    case S::VARIANT_OVERLOAD: {
      const rq::VariantOverload &overload =
          llvm::cast<rq::VariantOverload>(entity);
      this->emitVariantOverload(overload);
    } break;
    case S::CLASS_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::ENUM_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::INTERFACE_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::ADAPTER_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::PROC_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::LAZY_VARIABLE_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::ALIAS_SPECIALIZATION:
      RQ_UNREACHABLE();
    case S::CONCEPT_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::VARIANT_SPECIALIZATION:
      RQ_TODO_IMPLEMENTATION();
    case S::CLASS_TEMPLATE: {
      const rq::ClassTemplate &symbol = llvm::cast<rq::ClassTemplate>(entity);
      this->emitClassTemplate(symbol);
    } break;
    case S::ENUM_TEMPLATE: {
      const rq::EnumTemplate &symbol = llvm::cast<rq::EnumTemplate>(entity);
      this->emitEnumTemplate(symbol);
    } break;
    case S::INTERFACE_TEMPLATE: {
      const rq::InterfaceTemplate &symbol =
          llvm::cast<rq::InterfaceTemplate>(entity);
      this->emitInterfaceTemplate(symbol);
    } break;
    case S::ADAPTER_TEMPLATE: {
      const rq::AdapterTemplate &symbol =
          llvm::cast<rq::AdapterTemplate>(entity);
      this->emitAdapterTemplate(symbol);
    } break;
    case S::PROC_TEMPLATE: {
      const rq::ProcTemplate &symbol = llvm::cast<rq::ProcTemplate>(entity);
      this->emitProcTemplate(symbol);
    } break;
    case S::LAZY_VARIABLE_TEMPLATE: {
      const rq::LazyVariableTemplate &symbol =
          llvm::cast<rq::LazyVariableTemplate>(entity);
      this->emitLazyVariableTemplate(symbol);
    } break;
    case S::ALIAS_TEMPLATE:
      RQ_TODO_IMPLEMENTATION();
    case S::CONCEPT_TEMPLATE: {
      const rq::ConceptTemplate &symbol =
          llvm::cast<rq::ConceptTemplate>(entity);
      this->emitConceptTemplate(symbol);
    } break;
    case S::VARIANT_TEMPLATE: {
      const rq::VariantTemplate &symbol =
          llvm::cast<rq::VariantTemplate>(entity);
      this->emitVariantTemplate(symbol);
    } break;
    case S::CLASS_POLYMORPH:
      [[fallthrough]];
    case S::ENUM_POLYMORPH:
      [[fallthrough]];
    case S::INTERFACE_POLYMORPH:
      [[fallthrough]];
    case S::ADAPTER_POLYMORPH:
      [[fallthrough]];
    case S::PROC_POLYMORPH:
      [[fallthrough]];
    case S::LAZY_VARIABLE_POLYMORPH:
      [[fallthrough]];
    case S::CONCEPT_POLYMORPH:
      [[fallthrough]];
    case S::VARIANT_POLYMORPH: {
      const rq::Polymorph &polymorph = llvm::cast<rq::Polymorph>(entity);
      this->emitPolymorph(polymorph);
    } break;
    case S::ALIAS_POLYMORPH:
      RQ_UNREACHABLE();
    default:
      RQ_TODO_IMPLEMENTATION();
    }
  } else if (rq::getIsValueKind(entity.getId())) {
    switch (entity.getValueKind()) {
    case rq::ValueKind::CONSTANT_ARITHMETIC_CONDITION:
      [[fallthrough]];
    case rq::ValueKind::MUTABLE_ARITHMETIC_CONDITION:
      this->emitArithmeticCondition(
          llvm::cast<rq::ArithmeticCondition>(entity).getKind());
      break;
    case rq::ValueKind::CONSTANT_ARITHMETIC_STEP:
      [[fallthrough]];
    case rq::ValueKind::MUTABLE_ARITHMETIC_STEP:
      this->emitArithmeticStep(
          llvm::cast<rq::ArithmeticStep>(entity).getKind());
      break;
    default:
      RQ_UNREACHABLE();
    }
  } else {
    RQ_UNREACHABLE();
  }
}

void RequiteEmitter::emitNullaryExpression(rq::Keyword keyword) {
  this->getOutput() << "[" << rq::getName(keyword) << "]";
}

void RequiteEmitter::emitIndent(unsigned indent) {
  for (unsigned i = 0; i < indent; i++) {
    this->getOutput() << "  ";
  }
}

void RequiteEmitter::emitExpression(const rq::Expression &top,
                                    unsigned indent) {
  llvm::raw_ostream &fout = this->getOutput();
  if (!rq::getNoComment()) {
    fout << "//";
    if (top.getIsInternal()) {
      fout << " " << top.getName();
    }
    if (!top.getHasSourceText()) {
      fout << " (no position)";
    } else if (top.getSourceTextLength() == 0) {
      rq::SourceLocation location =
          this->getContext().getSourceLocation(top.getLlvmSourceBegin());
      fout << " " << location.file << ":" << location.line << ":"
           << location.column;
    } else {
      rq::SourceRange range = this->getContext().getSourceRange(top);
      fout << " " << range.start.file << ":" << range.start.line << ":"
           << range.start.column << "-";
      if (range.start.file != range.end.file) {
        fout << range.end.file << ":";
      }
      fout << range.end.line << ":" << range.end.column;
    }
    if (top.getIsInserted()) {
      fout << " (inserted)";
    }
    if (top.getHasSituatorError()) {
      fout << " (situator error)";
    }
    fout << "\n";
    this->emitIndent(indent);
  }
  if (top.getIsLiteral()) {
    fout << top.getSourceText();
    return;
  }
  fout << "[" << top.getName();
  if (top.getHasBranch()) {
    fout << '\n';
    for (const rq::Expression &branch : top.getBranchSubrange()) {
      this->emitIndent(indent + 1);
      this->emitExpression(branch, indent + 1);
      if (branch.getIsStatement()) {
        fout << ";\n";
      } else if (branch.getIsTag()) {
        if (branch.getHasNext() ||
            top.getKeyword() == rq::Keyword::MODULE_AST) {
          fout << ",\n";
        } else {
          fout << "\n";
        }
      } else {
        fout << '\n';
      }
    }
    this->emitIndent(indent);
  }
  fout << "]";
}

void RequiteEmitter::emitModuleAst(const rq::Module &module) {
  const rq::Expression *first_ptr = module.getExpressionPtr();
  llvm::raw_ostream &fout = this->getOutput();
  if (first_ptr != nullptr) {
    if (first_ptr->getKeyword() == rq::Keyword::MODULE_AST) {
      this->emitExpression(*first_ptr, 0);
      fout << "\n";
      return;
    }
  }
  llvm::SmallString<128> path = module.getExtensionlessPath();
  switch (module.getFileKind()) {
  case rq::RequiteFileKind::NORMATIVE:
    path += rq::REQUITE_EXTENSION;
    break;
  case rq::RequiteFileKind::DESCRIPTIVE:
    path += rq::DESCRIPTIVE_REQUITE_EXTENSION;
    break;
  case rq::RequiteFileKind::GENERATED:
    path += rq::GENERATED_REQUITE_EXTENSION;
    break;
  }
  fout << "[" << rq::getName(rq::Keyword::MODULE_AST) << "\n";
  this->emitIndent(1);
  fout << rq::emitStringLiteral(path) << ",\n";
  if (first_ptr != nullptr) {
    for (const rq::Expression &branch : first_ptr->getInclusiveNextSubrange()) {
      this->emitIndent(1);
      this->emitExpression(branch, 1);
      if (branch.getIsStatement()) {
        fout << ";\n";
      } else if (branch.getIsTag()) {
        if (branch.getHasNext()) {
          fout << ",\n";
        } else {
          fout << "\n";
        }
      } else {
        fout << "\n";
      }
    }
  }
  fout << "]\n";
}

} // namespace rq
