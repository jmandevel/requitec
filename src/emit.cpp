#include <rq/context.hpp>
#include <rq/expressions.hpp>
#include <rq/literals.hpp>
#include <rq/options.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>
#include <rq/value.hpp>

#include <llvm/ADT/SmallString.h>
#include <llvm/Support/raw_ostream.h>

namespace rq {

void Context::emitWhilst(llvm::raw_ostream &out, rq::WhilstKind condition) {
  using K = rq::Keyword;
  this->emitNullaryExpression(out, K::WHILST_TYPE);
  out << "." << rq::getName(condition);
}

void Context::emitDo(llvm::raw_ostream &out, rq::DoKind step) {
  using K = rq::Keyword;
  this->emitNullaryExpression(out, K::DO_TYPE);
  out << "." << rq::getName(step);
}

void Context::emitSequenceSubsymbol(llvm::raw_ostream &out,
                                    const rq::SequenceSubsymbol &sequence) {
  out << rq::getName(rq::Keyword::INSTANTIATE_SEQUENCE_TYPE) << "{";
  this->emitWhilst(out, sequence.getCondition());
  out << ", ";
  this->emitDo(out, sequence.getStep());
  out << "}";
}

void Context::emitTrip(llvm::raw_ostream &out, const rq::Trip &trip) {
  out << "[" << rq::getName(rq::Keyword::INSTANTIATE_TRIP);
  for (const rq::Entity &item : trip.getConstItemSubrange()) {
    out << " ";
    this->emitEntity(out, item);
    out << ",";
  }
  out << "]";
}

void Context::emitEnumerator(llvm::raw_ostream &out,
                             const rq::Enumerator &enumerator) {
  const rq::SymbolTable &container =
      rq::dereferencePtr(enumerator.getContainerPtr());
  this->emitFullPath(out, container);
  out << ".";
  this->emitName(out, enumerator.getName());
  out << ".[reflect]";
}

void Context::emitNamespace(llvm::raw_ostream &out,
                            const rq::Namespace &namespace_) {
  this->emitFullPath(out, namespace_);
  out << ".[reflect]";
}

void Context::emitEagerScope(llvm::raw_ostream &out,
                             const rq::EagerScope &scope) {
  std::ignore = out;
  std::ignore = scope;
  RQ_TODO_IMPLEMENTATION();
}

void Context::emitJuxtType(llvm::raw_ostream &out, const rq::JuxtType &type) {
  out << "[" << rq::getName(rq::Keyword::INSTANTIATE_JUXT_TYPE);
  for (const rq::QualifiedType &item : type.getConstItemSubrange()) {
    out << " ";
    this->emitQualifiedType(out, item);
    out << ",";
  }
  out << "]";
}

void Context::emitModifiers(llvm::raw_ostream &out,
                            rq::ModifierFuseFlags flags) {
  for (unsigned i = 1; i < rq::getUnderlyingValue(rq::ModifierKind::LAST);
       ++i) {
    const auto modifier = static_cast<rq::ModifierKind>(i);
    if (rq::getHasModifier(flags, modifier)) {
      out << rq::getName(modifier) << " ";
    }
  }
}

void Context::emitParameter(llvm::raw_ostream &out,
                            const rq::Parameter &parameter) {
  rq::ModifierFuseFlags flags = parameter.getModifierFuseFlags();
  rq::clearModifierCategory(flags, rq::ModifierCategory::OFFSET);
  this->emitModifiers(out, flags);
  out << rq::getName(rq::Keyword::LOCATION) << "::" << parameter.getLocation()
      << " ";
  if (!parameter.getName().getIsEmpty()) {
    this->emitName(out, parameter.getName());
  }
  out << ":";
  this->emitQualifiedType(out, parameter.getType());
  if (parameter.getDefaultPtr() == nullptr) {
    return;
  }
  const rq::Entity &default_ = rq::dereferencePtr(parameter.getDefaultPtr());
  out << "=";
  this->emitEntity(out, default_);
}

void Context::emitModifierTrip(llvm::raw_ostream &out,
                               rq::ModifierFuseFlags flags, unsigned location) {
  out << "[" << rq::getName(rq::Keyword::INSTANTIATE_TRIP);
  for (unsigned i = 1; i < rq::getUnderlyingValue(rq::ModifierKind::LAST);
       ++i) {
    const auto modifier = static_cast<rq::ModifierKind>(i);
    if (modifier == rq::ModifierKind::LOCATION) {
      continue;
    }
    if (rq::getHasModifier(flags, modifier)) {
      out << " [" << rq::getName(modifier) << "],";
    }
  }
  out << " " << rq::getName(rq::Keyword::LOCATION) << "::" << location << ",";
  out << "]";
}

void Context::emitParameterArguments(llvm::raw_ostream &out,
                                     const rq::Parameter &parameter) {
  this->emitName(out, parameter.getName());
  out << ", ";
  this->emitQualifiedType(out, parameter.getType());
  out << ", ";
  this->emitModifierTrip(out, parameter.getModifierFuseFlags(),
                         parameter.getLocation());
}

void Context::emitParameterChain(llvm::raw_ostream &out,
                                 const rq::Parameter &parameter) {
  out << "[" << rq::getName(rq::Keyword::INSTANTIATE_PARAMETER) << " ";
  this->emitParameterArguments(out, parameter);
  out << "]";
  for (const rq::Parameter *next_ptr = parameter.getNextPtr();
       next_ptr != nullptr; next_ptr = next_ptr->getNextPtr()) {
    out << ".[" << rq::getName(rq::Keyword::NEXT_AFTER) << " ";
    this->emitParameterArguments(out, rq::dereferencePtr(next_ptr));
    out << "]";
  }
}

void Context::emitParameters(llvm::raw_ostream &out,
                             const rq::ParameterList &parameters) {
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
      out << ", ";
    if (!locked) {
      if (rq::getHasAll(flags, F::LOCKED)) {
        out << "| ";
        locked = true;
      }
    } else if (!nonpositional) {
      if (rq::getHasAll(flags, F::NONPOSITIONAL)) {
        out << "> ";
        nonpositional = true;
      }
    }
    this->emitParameter(out, *items[i]);
    if (rq::getHasAll(flags, F::POSITIONAL)) {
      if (i + 1 == items.size()) {
        out << " <";
      } else {
        const auto next_flags = items[i + 1]->getParameterFlags();
        if (!rq::getHasAll(next_flags, F::POSITIONAL)) {
          if (!rq::getHasAll(next_flags, F::LOCKED)) {
            out << " <";
          }
        }
      }
    }
  }
}

void Context::emitSignatureType(llvm::raw_ostream &out,
                                const rq::SignatureType &type) {
  out << "(";
  this->emitParameters(out, type);
  out << ") ";
  if (!type.getReturnName().getIsEmpty()) {
    this->emitName(out, type.getReturnName());
  }
  out << ":";
  this->emitQualifiedType(out, type.getReturnType());
  if (const auto *receiver_ptr = type.getReceiverPtr()) {
    const rq::SignatureParameter &receiver = rq::dereferencePtr(receiver_ptr);
    out << " => ";
    if (!receiver.getName().getIsEmpty()) {
      this->emitName(out, receiver.getName());
    }
    out << ":";
    this->emitQualifiedType(out, receiver.getType());
  }
}

void Context::emitLayoutType(llvm::raw_ostream &out,
                             const rq::LayoutType &type) {
  out << "{";
  this->emitParameters(out, type);
  out << "}";
}

void Context::emitPlacementType(llvm::raw_ostream &out,
                                const rq::PlacementType &type) {
  out << "[" << rq::getName(rq::Keyword::INSTANTIATE_PLACEMENT) << " ";
  this->emitProc(out, type.getProc());
  out << "]";
}

void Context::emitUnidentifiedSynonymType(
    llvm::raw_ostream &out, const rq::UnidentifiedSynonymType &type) {
  this->emitSynonymType(out, type);
}

void Context::emitIdentifiedSynonymType(llvm::raw_ostream &out,
                                        const rq::IdentifiedSynonymType &type) {
  this->emitSynonymType(out, type);
}

void Context::emitSynonymType(llvm::raw_ostream &out,
                              const rq::SynonymType &type) {
  this->emitModule(out, type.getModule());
  out << ".[" << rq::getName(rq::Keyword::SYNONYM_WITH_UID) << " "
      << type.getUid() << "]";
}

void Context::emitLazyOverload(llvm::raw_ostream &out,
                               const rq::LazyDeclaration &declaration) {
  this->emitFullPath(out, declaration);
  out << ".[overload]"; // TODO fix for proc overloads
}

void Context::emitLazyVariableOverload(
    llvm::raw_ostream &out, const rq::LazyVariableOverload &overload) {
  this->emitFullPath(out, overload);
  out << ".[reflect].[overload]";
}

void Context::emitLazyTemplate(llvm::raw_ostream &out,
                               const rq::LazyDeclaration &declaration) {
  this->emitFullPath(out, declaration);
  out << ".[template]"; // TODO fix this to resovle overload
}

void Context::emitPolymorph(llvm::raw_ostream &out,
                            const rq::Polymorph &polymorph) {
  this->emitFullPath(out, rq::dereferencePtr(polymorph.getContainerPtr()));
  out << ".";
  this->emitName(out, polymorph.getName());
  if (polymorph.getSymbolKind() == rq::SymbolKind::LAZY_VARIABLE_POLYMORPH) {
    out << ".[reflect]";
  }
  out << ".[" << rq::getName(rq::Keyword::POLYMORPH) << "]";
}

void Context::emitProc(llvm::raw_ostream &out, const rq::Proc &proc) {
  std::ignore = out;
  std::ignore = proc;
  RQ_TODO_IMPLEMENTATION();
}

void Context::emitQualifiedType(llvm::raw_ostream &out,
                                const rq::QualifiedType &type) {
  using K = rq::Keyword;
  const rq::QualifierFuseFlags flags = type.getFlags();
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_MUT)) {
    this->emitNullaryExpression(out, K::NO_MUT);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::MUT)) {
    this->emitNullaryExpression(out, K::MUT);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::PARTIAL_MUT)) {
    this->emitNullaryExpression(out, K::PARTIAL_MUT);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_BOUND)) {
    this->emitNullaryExpression(out, K::NO_BOUND);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::BOUND)) {
    this->emitNullaryExpression(out, K::BOUND);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::BOUND_WITH_ATTACHMENT)) {
    this->emitNullaryExpression(out, K::BOUND);
    out << ".." << type.getBound() << ".[as [USize]]\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_ALIGN)) {
    this->emitNullaryExpression(out, K::NO_ALIGN);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::ALIGN)) {
    this->emitNullaryExpression(out, K::ALIGN);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::ALIGN_WITH_ATTACHMENT)) {
    this->emitNullaryExpression(out, K::ALIGN);
    out << ".." << type.getAlignment() << ".[as [USize]]\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_UNINIT)) {
    this->emitNullaryExpression(out, K::NO_UNINIT);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::UNINIT)) {
    this->emitNullaryExpression(out, K::UNINIT);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::NO_TEXTUAL)) {
    this->emitNullaryExpression(out, K::NO_TEXTUAL);
    out << "\\";
  }
  if (rq::getHasAll(flags, rq::QualifierFuseFlags::TEXTUAL)) {
    this->emitNullaryExpression(out, K::TEXTUAL);
    out << "\\";
  }
  this->emitEntity(out, type.getType());
}

void Context::emitImport(llvm::raw_ostream &out, const rq::Import &import) {
  const rq::Module &module = import.getModule();
  const rq::Module &imported = import.getImported();
  this->emitModule(out, module);
  std::string import_path_literal =
      rq::emitStringLiteral(imported.getExtensionlessPath());
  out << ".[import " << import_path_literal << ".[of [Utf8]]";
}

void Context::emitWrap(llvm::raw_ostream &out, const rq::Wrap &wrap) {
  this->emitEntity(out, wrap.getWrapper());
  out << "@";
  this->emitEntity(out, wrap.getWrapped());
}

void Context::emitSpecializedArraySubsymbol(
    llvm::raw_ostream &out, const rq::SpecializedArraySubsymbol &array) {
  using K = rq::Keyword;
  out << "[" << rq::getName(K::SPECIALIZE) << " ";
  this->emitNullaryExpression(out, K::INSTANTIATE_ARRAY);
  out << ", " << array.getCount() << "]";
}

void Context::emitName(llvm::raw_ostream &out, rq::Name name) {
  if (name.getIsEmpty()) {
    out << "\"\".[as [Utf8]].[as_identifier]";
    return;
  }
  if (name.getKeyword() != rq::Keyword::NONE) {
    this->emitNullaryExpression(out, name.getKeyword());
    return;
  }
  std::string name_text = rq::emitStringLiteral(name.getText());
  out << name_text << ".[as [Utf8]].[as_identifier]";
}

void Context::emitFullPath(llvm::raw_ostream &out,
                           const rq::SymbolTable &table) {
  if (llvm::isa<rq::Module>(table)) {
    const rq::Module &module = llvm::cast<rq::Module>(table);
    this->emitModule(out, module);
    return;
  }
  if (llvm::isa<rq::CTable>(table)) {
    this->emitNullaryExpression(out, rq::Keyword::C);
    return;
  }
  const rq::NamedTable &named = llvm::cast<rq::NamedTable>(table);
  const rq::SymbolTable &container =
      rq::dereferencePtr(named.getContainerPtr());
  this->emitFullPath(out, container);
  out << ".";
  this->emitName(out, named.getName());
}

void Context::emitModule(llvm::raw_ostream &out, const rq::Module &module) {
  std::string path_string =
      rq::emitStringLiteral(module.getExtensionlessPath());
  out << path_string << ".[of [Utf8]].[module]";
}

void Context::emitRealization(llvm::raw_ostream &out,
                              const rq::Realization &realization) {
  const rq::QualifiedType &reciever = realization.getReciever();
  this->emitQualifiedType(out, reciever);
  out << "==>";
  // const rq::Interface& interface = realization.getInterface();
  // this->emitInterface(out, interface);
}

void Context::emitConformity(llvm::raw_ostream &out,
                             const rq::Conformity &conformity) {
  std::ignore = conformity;
  // const rq::Adapter& adapter = conformity.getAdapter();
  // this->emitAdapter(out, adpater);
  out << "-->";
  // const rq::Interface& interface = conformity.getInterface();
  // this->emitInterface(out, interface);
}

void Context::emitEntity(llvm::raw_ostream &out, const rq::Entity &entity) {
  using S = rq::SymbolKind;
  using K = rq::Keyword;
  if (rq::getIsKeyword(entity.getId())) {
    this->emitExpression(out, llvm::cast<rq::Expression>(entity));
  } else if (rq::getIsSymbolKind(entity.getId())) {
    switch (entity.getSymbolKind()) {
    case S::WHILST_TYPE:
      this->emitNullaryExpression(out, K::WHILST_TYPE);
      break;
    case S::DO_TYPE:
      this->emitNullaryExpression(out, K::DO_TYPE);
      break;
    case S::INTEGER_LITERAL_TYPE:
      this->emitNullaryExpression(out, K::INTEGER_LITERAL_TYPE);
      break;
    case S::FLOAT_LITERAL_TYPE:
      this->emitNullaryExpression(out, K::FLOAT_LITERAL_TYPE);
      break;
    case S::STRING_LITERAL_TYPE:
      this->emitNullaryExpression(out, K::STRING_LITERAL_TYPE);
      break;
    case S::GLYPH_LITERAL_TYPE:
      this->emitNullaryExpression(out, K::GLYPH_LITERAL_TYPE);
      break;
    case S::UNINIT_TYPE:
      this->emitNullaryExpression(out, K::UNINIT_TYPE);
      break;
    case S::INDETERMINATE_TYPE:
      this->emitNullaryExpression(out, K::INDETERMINATE_TYPE);
      break;
    case S::UNKNOWN_TYPE:
      this->emitNullaryExpression(out, K::UNKNOWN);
      break;
    case S::INFERENCE_TYPE:
      this->emitNullaryExpression(out, K::INFERENCE);
      break;
    case S::VOID_TYPE:
      this->emitNullaryExpression(out, K::VOID);
      break;
    case S::NO_RETURN_TYPE:
      this->emitNullaryExpression(out, K::NO_RETURN);
      break;
    case S::EXPRESSION_TYPE:
      this->emitNullaryExpression(out, K::EXPRESSION);
      break;
    case S::EXPRESSION_RANGE_TYPE:
      this->emitNullaryExpression(out, K::EXPRESSION_RANGE_TYPE);
      break;
    case S::SYMBOL_RANGE_TYPE:
      this->emitNullaryExpression(out, K::SYMBOL_RANGE_TYPE);
      break;
    case S::FITTING_FSINT_TYPE:
      this->emitNullaryExpression(out, K::FSINT);
      break;
    case S::FITTING_FUINT_TYPE:
      this->emitNullaryExpression(out, K::FUINT);
      break;
    case S::FITTING_LSINT_TYPE:
      this->emitNullaryExpression(out, K::LSINT);
      break;
    case S::FITTING_LUINT_TYPE:
      this->emitNullaryExpression(out, K::LUINT);
      break;
    case S::BOOLEAN_TYPE:
      this->emitNullaryExpression(out, K::BOOL);
      break;
    case S::FLOAT_TYPE:
      this->emitNullaryExpression(out, K::FLOAT);
      break;
    case S::HALF_TYPE:
      this->emitNullaryExpression(out, K::HALF);
      break;
    case S::SINGLE_TYPE:
      this->emitNullaryExpression(out, K::SINGLE);
      break;
    case S::DOUBLE_TYPE:
      this->emitNullaryExpression(out, K::DOUBLE);
      break;
    case S::QUADRUPLE_TYPE:
      this->emitNullaryExpression(out, K::QUADRUPLE);
      break;
    case S::SINT_TYPE:
      this->emitNullaryExpression(out, K::SINT);
      break;
    case S::UINT_TYPE:
      this->emitNullaryExpression(out, K::UINT);
      break;
    case S::SSIZE_TYPE:
      this->emitNullaryExpression(out, K::SSIZE);
      break;
    case S::USIZE_TYPE:
      this->emitNullaryExpression(out, K::USIZE);
      break;
    case S::SINDEX_TYPE:
      this->emitNullaryExpression(out, K::SINDEX);
      break;
    case S::UINDEX_TYPE:
      this->emitNullaryExpression(out, K::UINDEX);
      break;
    case S::CHAR_TYPE:
      this->emitNullaryExpression(out, K::CHAR);
      break;
    case S::BINARY16_TYPE:
      this->emitNullaryExpression(out, K::BINARY16);
      break;
    case S::BINARY32_TYPE:
      this->emitNullaryExpression(out, K::BINARY32);
      break;
    case S::BINARY64_TYPE:
      this->emitNullaryExpression(out, K::BINARY64);
      break;
    case S::BINARY128_TYPE:
      this->emitNullaryExpression(out, K::BINARY128);
      break;
    case S::BFLOAT16_TYPE:
      this->emitNullaryExpression(out, K::BFLOAT16);
      break;
    case S::ASCII_TYPE:
      this->emitNullaryExpression(out, K::ASCII);
      break;
    case S::UTF8_TYPE:
      this->emitNullaryExpression(out, K::UTF8);
      break;
    case S::UTF32_TYPE:
      this->emitNullaryExpression(out, K::UTF32);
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
      out << "[" << name << " " << type.getDepth() << ".[as [USize]]]";
    } break;
    case S::NO_MODIFIER:
      this->emitNullaryExpression(out, K::NO_MODIFIER);
      break;
    case S::ANCHOR_MODIFIER:
      this->emitNullaryExpression(out, K::ANCHOR);
      break;
    case S::INITS_MODIFIER:
      this->emitNullaryExpression(out, K::INITS);
      break;
    case S::FLANK_MODIFIER:
      this->emitNullaryExpression(out, K::FLANK);
      break;
    case S::OPAQUE_MODIFIER:
      this->emitNullaryExpression(out, K::OPAQUE);
      break;
    case S::PUBLIC_MODIFIER:
      this->emitNullaryExpression(out, K::PUBLIC);
      break;
    case S::EXPORT_MODIFIER:
      this->emitNullaryExpression(out, K::EXPORT);
      break;
    case S::PARTIALLY_MUTABLE_MODIFIER:
      this->emitNullaryExpression(out, K::PARTIALLY_MUTABLE);
      break;
    case S::EAGER_MODIFIER:
      this->emitNullaryExpression(out, K::EAGER);
      break;
    case S::LAZY_MODIFIER:
      this->emitNullaryExpression(out, K::LAZY);
      break;
    case S::POST_MODIFIER:
      this->emitNullaryExpression(out, K::POST);
      break;
    case S::PRE_MODIFIER:
      this->emitNullaryExpression(out, K::PRE);
      break;
    case S::ALIAS_MODIFIER:
      this->emitNullaryExpression(out, K::ALIAS);
      break;
    case S::ENUMERATOR_MODIFIER:
      this->emitNullaryExpression(out, K::ENUMERATOR);
      break;
    case S::CONCEPT_MODIFIER:
      this->emitNullaryExpression(out, K::CONCEPT);
      break;
    case S::RUNTIME_MODIFIER:
      this->emitNullaryExpression(out, K::RUNTIME);
      break;
    case S::COMTIME_MODIFIER:
      this->emitNullaryExpression(out, K::COMTIME);
      break;
    case S::ANYTIME_MODIFIER:
      this->emitNullaryExpression(out, K::ANYTIME);
      break;
    case S::STARTUP_MODIFIER:
      this->emitNullaryExpression(out, K::STARTUP);
      break;
    case S::SINGLETON_MODIFIER:
      this->emitNullaryExpression(out, K::SINGLETON);
      break;
    case S::CAPTURE_MODIFIER:
      this->emitNullaryExpression(out, K::CAPTURE);
      break;
    case S::INLINE_MODIFIER:
      this->emitNullaryExpression(out, K::INLINE);
      break;
    case S::PURE_MODIFIER:
      this->emitNullaryExpression(out, K::PURE);
      break;
    case S::MANGLE_MODIFIER:
      this->emitNullaryExpression(out, K::MANGLE);
      break;
    case S::PACK_MODIFIER:
      this->emitNullaryExpression(out, K::PACK);
      break;
    case S::LIKELY_MODIFIER:
      this->emitNullaryExpression(out, K::LIKELY);
      break;
    case S::UNLIKELY_MODIFIER:
      this->emitNullaryExpression(out, K::UNLIKELY);
      break;
    case S::DEPRECIATED_MODIFIER:
      this->emitNullaryExpression(out, K::DEPRECIATED);
      break;
    case S::EXPERIMENTAL_MODIFIER:
      this->emitNullaryExpression(out, K::EXPERIMENTAL);
      break;
    case S::MOVABLE_MODIFIER:
      this->emitNullaryExpression(out, K::MOVEABLE);
      break;
    case S::COPYABLE_MODIFIER:
      this->emitNullaryExpression(out, K::COPYABLE);
      break;
    case S::VARIADIC_MODIFIER:
      this->emitNullaryExpression(out, K::VARIADIC);
      break;
    case S::POLYADIC_MODIFIER:
      this->emitNullaryExpression(out, K::POLYADIC);
      break;
    case S::LOCATION_MODIFIER:
      this->emitNullaryExpression(out, K::LOCATION);
      break;
    case S::TEMPLATE_MODIFIER:
      this->emitNullaryExpression(out, K::TEMPLATE);
      break;
    case S::CONSTRAINT_MODIFIER:
      this->emitNullaryExpression(out, K::CONSTRAINT);
      break;
    case S::AUTO_MODIFIER:
      this->emitNullaryExpression(out, K::AUTO);
      break;
    case S::VIRTUAL_MODIFIER:
      this->emitNullaryExpression(out, K::VIRTUAL);
      break;
    case S::REQUIRE_MODIFIER:
      this->emitNullaryExpression(out, K::REQUIRE);
      break;
    case S::ENSURE_MODIFIER:
      this->emitNullaryExpression(out, K::ENSURE);
      break;
    case S::INHERENT_ELEMENT_COUNT_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_ELEMENT_COUNT);
      break;
    case S::INHERENT_AT_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_AT);
      break;
    case S::INHERENT_SLICE_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_SLICE);
      break;
    case S::INHERENT_DESTROY_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_DESTROY);
      break;
    case S::INHERENT_PEEK_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_PEEK);
      break;
    case S::INHERENT_CONSUME_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_CONSUME);
      break;
    case S::INHERENT_PROBE_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_PROBE);
      break;
    case S::INHERENT_ITERATE_MODIFIER:
      this->emitNullaryExpression(out, K::INHERENT_ITERATE);
      break;
    case S::NO_MUT_QUALIFIER:
      this->emitNullaryExpression(out, K::NO_MUT);
      break;
    case S::PARTIAL_MUT_QUALIFIER:
      this->emitNullaryExpression(out, K::PARTIAL_MUT);
      break;
    case S::MUT_QUALIFIER:
      this->emitNullaryExpression(out, K::MUT);
      break;
    case S::NO_BOUND_QUALIFIER:
      this->emitNullaryExpression(out, K::NO_BOUND);
      break;
    case S::BOUND_QUALIFIER:
      this->emitNullaryExpression(out, K::BOUND);
      break;
    case S::NO_ALIGN_QUALIFIER:
      this->emitNullaryExpression(out, K::NO_ALIGN);
      break;
    case S::ALIGN_QUALIFIER:
      this->emitNullaryExpression(out, K::ALIGN);
      break;
    case S::NO_UNINIT_QUALIFIER:
      this->emitNullaryExpression(out, K::NO_UNINIT);
      break;
    case S::UNINIT_QUALIFIER:
      this->emitNullaryExpression(out, K::UNINIT);
      break;
    case S::NO_TEXTUAL_QUALIFIER:
      this->emitNullaryExpression(out, K::NO_TEXTUAL);
      break;
    case S::TEXTUAL_QUALIFIER:
      this->emitNullaryExpression(out, K::TEXTUAL);
      break;
    case S::ANY_CONCEPT:
      this->emitNullaryExpression(out, K::ANY_CONCEPT);
      break;
    case S::TYPE_CONCEPT:
      this->emitNullaryExpression(out, K::TYPE_CONCEPT);
      break;
    case S::COMTIME_CONCEPT:
      this->emitNullaryExpression(out, K::COMTIME_CONCEPT);
      break;
    case S::RUNTIME_CONCEPT:
      this->emitNullaryExpression(out, K::RUNTIME_CONCEPT);
      break;
    case S::ANYTIME_CONCEPT:
      this->emitNullaryExpression(out, K::ANYTIME_CONCEPT);
      break;
    case S::ITERATOR_CONCEPT:
      this->emitNullaryExpression(out, K::ITERATOR_CONCEPT);
      break;
    case S::ROUTE_CONCEPT:
      this->emitNullaryExpression(out, K::ROUTE_CONCEPT);
      break;
    case S::FIGURATIVE_CONCEPT:
      this->emitNullaryExpression(out, K::FIGURATIVE_CONCEPT);
      break;
    case S::REFLECTION_CONCEPT:
      this->emitNullaryExpression(out, K::REFLECTION_CONCEPT);
      break;
    case S::PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(out, K::PRIMITIVE_CONCEPT);
      break;
    case S::FITTING_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(out, K::FITTING_PRIMITIVE_CONCEPT);
      break;
    case S::PLATFORM_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(out, K::PLATFORM_PRIMITIVE_CONCEPT);
      break;
    case S::STANDARD_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(out, K::STANDARD_PRIMITIVE_CONCEPT);
      break;
    case S::SCALED_PRIMITIVE_CONCEPT:
      this->emitNullaryExpression(out, K::SCALED_PRIMITIVE_CONCEPT);
      break;
    case S::SIGNED_CONCEPT:
      this->emitNullaryExpression(out, K::SIGNED_CONCEPT);
      break;
    case S::UNSIGNED_CONCEPT:
      this->emitNullaryExpression(out, K::UNSIGNED_CONCEPT);
      break;
    case S::INT_CONCEPT:
      this->emitNullaryExpression(out, K::INT_CONCEPT);
      break;
    case S::EXACT_INT_CONCEPT:
      this->emitNullaryExpression(out, K::EXACT_INT_CONCEPT);
      break;
    case S::FAST_INT_CONCEPT:
      this->emitNullaryExpression(out, K::FAST_INT_CONCEPT);
      break;
    case S::LEAST_INT_CONCEPT:
      this->emitNullaryExpression(out, K::LEAST_INT_CONCEPT);
      break;
    case S::FLOAT_CONCEPT:
      this->emitNullaryExpression(out, K::FLOAT_CONCEPT);
      break;
    case S::BINARY_CONCEPT:
      this->emitNullaryExpression(out, K::BINARY_CONCEPT);
      break;
    case S::BFLOAT_CONCEPT:
      this->emitNullaryExpression(out, K::BFLOAT_CONCEPT);
      break;
    case S::GLYPH_CONCEPT:
      this->emitNullaryExpression(out, K::GLYPH_CONCEPT);
      break;
    case S::CONCEPT_CONCEPT:
      this->emitNullaryExpression(out, K::CONCEPT_CONCEPT);
      break;
    case S::SUBSYMBOL_CONCEPT:
      this->emitNullaryExpression(out, K::SUBSYMBOL_CONCEPT);
      break;
    case S::ARRAY_CONCEPT:
      this->emitNullaryExpression(out, K::ARRAY_CONCEPT);
      break;
    case S::STACK_ARRAY_CONCEPT:
      this->emitNullaryExpression(out, K::STACK_ARRAY_CONCEPT);
      break;
    case S::REF_CONCEPT:
      this->emitNullaryExpression(out, K::REF_CONCEPT);
      break;
    case S::PTR_CONCEPT:
      this->emitNullaryExpression(out, K::PTR_CONCEPT);
      break;
    case S::SLICE_CONCEPT:
      this->emitNullaryExpression(out, K::SLICE_CONCEPT);
      break;
    case S::SPLIT_CONCEPT:
      this->emitNullaryExpression(out, K::SPLIT_CONCEPT);
      break;
    case S::COMPOSITION_CONCEPT:
      this->emitNullaryExpression(out, K::COMPOSITION_CONCEPT);
      break;
    case S::ADAPTION_CONCEPT:
      this->emitNullaryExpression(out, K::ADAPTION_CONCEPT);
      break;
    case S::MODULE_CONCEPT:
      this->emitNullaryExpression(out, K::MODULE_CONCEPT);
      break;
    case S::IMPORT_CONCEPT:
      this->emitNullaryExpression(out, K::IMPORT_CONCEPT);
      break;
    case S::PORTAL_CONCEPT:
      this->emitNullaryExpression(out, K::PORTAL_CONCEPT);
      break;
    case S::REALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::REALIZATION_CONCEPT);
      break;
    case S::CONFORMITY_CONCEPT:
      this->emitNullaryExpression(out, K::CONFORMITY_CONCEPT);
      break;
    case S::TRIP_CONCEPT:
      this->emitNullaryExpression(out, K::TRIP_CONCEPT);
      break;
    case S::JUXT_CONCEPT:
      this->emitNullaryExpression(out, K::JUXT_CONCEPT);
      break;
    case S::SEQUENCE_CONCEPT:
      this->emitNullaryExpression(out, K::SEQUENCE_CONCEPT);
      break;
    case S::INTERVAL_CONCEPT:
      this->emitNullaryExpression(out, K::INTERVAL_CONCEPT);
      break;
    case S::INFINITE_SEQUENCE_CONCEPT:
      this->emitNullaryExpression(out, K::INFINITE_SEQUENCE_CONCEPT);
      break;
    case S::FINITE_SEQUENCE_CONCEPT:
      this->emitNullaryExpression(out, K::FINITE_SEQUENCE_CONCEPT);
      break;
    case S::EAGER_DECLARATION_CONCEPT:
      this->emitNullaryExpression(out, K::EAGER_DECLARATION_CONCEPT);
      break;
    case S::ANCHOR_CONCEPT:
      this->emitNullaryExpression(out, K::ANCHOR_CONCEPT);
      break;
    case S::ENUMERATOR_CONCEPT:
      this->emitNullaryExpression(out, K::ENUMERATOR_CONCEPT);
      break;
    case S::VARIABLE_CONCEPT:
      this->emitNullaryExpression(out, K::VARIABLE_CONCEPT);
      break;
    case S::EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(out, K::EAGER_VARIABLE_CONCEPT);
      break;
    case S::POST_EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(out, K::POST_EAGER_VARIABLE_CONCEPT);
      break;
    case S::PRE_EAGER_VARIABLE_CONCEPT:
      this->emitNullaryExpression(out, K::PRE_EAGER_VARIABLE_CONCEPT);
      break;
    case S::PARAMETER_CONCEPT:
      this->emitNullaryExpression(out, K::PARAMETER_CONCEPT);
      break;
    case S::SIGNATURE_PARAMETER_CONCEPT:
      this->emitNullaryExpression(out, K::SIGNATURE_PARAMETER_CONCEPT);
      break;
    case S::LAYOUT_PARAMETER_CONCEPT:
      this->emitNullaryExpression(out, K::LAYOUT_PARAMETER_CONCEPT);
      break;
    case S::PARAMETER_LIST_CONCEPT:
      this->emitNullaryExpression(out, K::PARAMETER_LIST_CONCEPT);
      break;
    case S::SIGNATURE_CONCEPT:
      this->emitNullaryExpression(out, K::SIGNATURE_CONCEPT);
      break;
    case S::LAYOUT_CONCEPT:
      this->emitNullaryExpression(out, K::LAYOUT_CONCEPT);
      break;
    case S::PLACEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::PLACEMENT_CONCEPT);
      break;
    case S::SYNONYM_CONCEPT:
      this->emitNullaryExpression(out, K::SYNONYM_CONCEPT);
      break;
    case S::SYMBOL_TABLE_CONCEPT:
      this->emitNullaryExpression(out, K::SYMBOL_TABLE_CONCEPT);
      break;
    case S::NAMESPACE_CONCEPT:
      this->emitNullaryExpression(out, K::NAMESPACE_CONCEPT);
      break;
    case S::EAGER_SCOPING_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::EAGER_SCOPING_STATEMENT_CONCEPT);
      break;
    case S::IF_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::IF_STATEMENT_CONCEPT);
      break;
    case S::ELSE_IF_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::ELSE_IF_STATEMENT_CONCEPT);
      break;
    case S::ELSE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::ELSE_STATEMENT_CONCEPT);
      break;
    case S::SWITCH_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::SWITCH_STATEMENT_CONCEPT);
      break;
    case S::CASE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::CASE_STATEMENT_CONCEPT);
      break;
    case S::FOR_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::FOR_STATEMENT_CONCEPT);
      break;
    case S::WHILE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::WHILE_STATEMENT_CONCEPT);
      break;
    case S::SCOPE_STATEMENT_CONCEPT:
      this->emitNullaryExpression(out, K::SCOPE_STATEMENT_CONCEPT);
      break;
    case S::IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::IMPLEMENTATION_CONCEPT);
      break;
    case S::OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::OVERLOAD_CONCEPT);
      break;
    case S::SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::SPECIALIZATION_CONCEPT);
      break;
    case S::TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::TEMPLATE_CONCEPT);
      break;
    case S::CLASS_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::CLASS_IMPLEMENTATION_CONCEPT);
      break;
    case S::CLASS_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::CLASS_OVERLOAD_CONCEPT);
      break;
    case S::CLASS_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::CLASS_SPECIALIZATION_CONCEPT);
      break;
    case S::CLASS_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::CLASS_TEMPLATE_CONCEPT);
      break;
    case S::ENUM_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::ENUM_IMPLEMENTATION_CONCEPT);
      break;
    case S::ENUM_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::ENUM_OVERLOAD_CONCEPT);
      break;
    case S::ENUM_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::ENUM_SPECIALIZATION_CONCEPT);
      break;
    case S::ENUM_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::ENUM_TEMPLATE_CONCEPT);
      break;
    case S::INTERFACE_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::INTERFACE_IMPLEMENTATION_CONCEPT);
      break;
    case S::INTERFACE_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::INTERFACE_OVERLOAD_CONCEPT);
      break;
    case S::INTERFACE_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::INTERFACE_SPECIALIZATION_CONCEPT);
      break;
    case S::INTERFACE_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::INTERFACE_TEMPLATE_CONCEPT);
      break;
    case S::ADAPTER_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::ADAPTER_IMPLEMENTATION_CONCEPT);
      break;
    case S::ADAPTER_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::ADAPTER_OVERLOAD_CONCEPT);
      break;
    case S::ADAPTER_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::ADAPTER_SPECIALIZATION_CONCEPT);
      break;
    case S::ADAPTER_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::ADAPTER_TEMPLATE_CONCEPT);
      break;
    case S::PROC_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::PROC_IMPLEMENTATION_CONCEPT);
      break;
    case S::PROC_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::PROC_OVERLOAD_CONCEPT);
      break;
    case S::PROC_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::PROC_SPECIALIZATION_CONCEPT);
      break;
    case S::PROC_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::PROC_TEMPLATE_CONCEPT);
      break;
    case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT);
      break;
    case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::LAZY_VARIABLE_OVERLOAD_CONCEPT);
      break;
    case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::LAZY_VARIABLE_SPECIALIZATION_CONCEPT);
      break;
    case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::LAZY_VARIABLE_TEMPLATE_CONCEPT);
      break;
    case S::ALIAS_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::ALIAS_IMPLEMENTATION_CONCEPT);
      break;
    case S::ALIAS_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::ALIAS_OVERLOAD_CONCEPT);
      break;
    case S::ALIAS_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::ALIAS_SPECIALIZATION_CONCEPT);
      break;
    case S::ALIAS_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::ALIAS_TEMPLATE_CONCEPT);
      break;
    case S::CONCEPT_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::CONCEPT_IMPLEMENTATION_CONCEPT);
      break;
    case S::CONCEPT_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::CONCEPT_OVERLOAD_CONCEPT);
      break;
    case S::CONCEPT_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::CONCEPT_SPECIALIZATION_CONCEPT);
      break;
    case S::CONCEPT_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::CONCEPT_TEMPLATE_CONCEPT);
      break;
    case S::VARIANT_IMPLEMENTATION_CONCEPT:
      this->emitNullaryExpression(out, K::VARIANT_IMPLEMENTATION_CONCEPT);
      break;
    case S::VARIANT_OVERLOAD_CONCEPT:
      this->emitNullaryExpression(out, K::VARIANT_OVERLOAD_CONCEPT);
      break;
    case S::VARIANT_SPECIALIZATION_CONCEPT:
      this->emitNullaryExpression(out, K::VARIANT_SPECIALIZATION_CONCEPT);
      break;
    case S::VARIANT_TEMPLATE_CONCEPT:
      this->emitNullaryExpression(out, K::VARIANT_TEMPLATE_CONCEPT);
      break;
    case S::ATTRIBUTE_CONCEPT:
      this->emitNullaryExpression(out, K::ATTRIBUTE_CONCEPT);
      break;
    case S::MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::MODIFIER_CONCEPT);
      break;
    case S::ANCHOR_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::ANCHOR_MODIFIER_CONCEPT);
      break;
    case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out,
                                  K::FORKED_INITIALIZATION_MODIFIER_CONCEPT);
      break;
    case S::CONTAINER_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::CONTAINER_MODIFIER_CONCEPT);
      break;
    case S::VISIBILITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::VISIBILITY_MODIFIER_CONCEPT);
      break;
    case S::ACCESS_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::ACCESS_MODIFIER_CONCEPT);
      break;
    case S::MUTABILITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::MUTABILITY_MODIFIER_CONCEPT);
      break;
    case S::EVALUATION_TIME_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::EVALUATION_TIME_MODIFIER_CONCEPT);
      break;
    case S::DIALECT_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::DIALECT_MODIFIER_CONCEPT);
      break;
    case S::TENURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::TENURE_MODIFIER_CONCEPT);
      break;
    case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::INITIALIZATION_TIME_MODIFIER_CONCEPT);
      break;
    case S::CLOSURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::CLOSURE_MODIFIER_CONCEPT);
      break;
    case S::LINKAGE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::LINKAGE_MODIFIER_CONCEPT);
      break;
    case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::SIDE_EFFECTS_MODIFIER_CONCEPT);
      break;
    case S::MANGLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::MANGLE_MODIFIER_CONCEPT);
      break;
    case S::PACK_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::PACK_MODIFIER_CONCEPT);
      break;
    case S::BRANCH_TREND_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::BRANCH_TREND_MODIFIER_CONCEPT);
      break;
    case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::SUPPORT_NOTICE_MODIFIER_CONCEPT);
      break;
    case S::MOVABLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::MOVABLE_MODIFIER_CONCEPT);
      break;
    case S::COPYABLE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::COPYABLE_MODIFIER_CONCEPT);
      break;
    case S::VARIADIC_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::VARIADIC_MODIFIER_CONCEPT);
      break;
    case S::POLYADIC_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::POLYADIC_MODIFIER_CONCEPT);
      break;
    case S::OFFSET_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::OFFSET_MODIFIER_CONCEPT);
      break;
    case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::LAZY_DECLARATION_MODIFIER_CONCEPT);
      break;
    case S::CONSTRAINT_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::CONSTRAINT_MODIFIER_CONCEPT);
      break;
    case S::DEDUCTION_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::DEDUCTION_MODIFIER_CONCEPT);
      break;
    case S::VIRTUALITY_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::VIRTUALITY_MODIFIER_CONCEPT);
      break;
    case S::REQUIRE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::REQUIRE_MODIFIER_CONCEPT);
      break;
    case S::ENSURE_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::ENSURE_MODIFIER_CONCEPT);
      break;
    case S::INHERENT_MODIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::INHERENT_MODIFIER_CONCEPT);
      break;
    case S::QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::QUALIFIER_CONCEPT);
      break;
    case S::MUT_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::MUT_QUALIFIER_CONCEPT);
      break;

    case S::BOUND_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::BOUND_QUALIFIER_CONCEPT);
      break;
    case S::ALIGN_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::ALIGN_QUALIFIER_CONCEPT);
      break;
    case S::UNINIT_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::UNINIT_QUALIFIER_CONCEPT);
      break;
    case S::TEXTUAL_QUALIFIER_CONCEPT:
      this->emitNullaryExpression(out, K::TEXTUAL_QUALIFIER_CONCEPT);
      break;
    case S::VARIADIC_ARGUMENTS_TYPE:
      this->emitNullaryExpression(out, K::VARIADIC_ARGUMENTS_TYPE);
      break;
    case S::QUALIFIED_TYPE: {
      const rq::QualifiedType &type = llvm::cast<rq::QualifiedType>(entity);
      this->emitQualifiedType(out, type);
    } break;
    case S::WRAP: {
      const rq::Wrap &wrap = llvm::cast<rq::Wrap>(entity);
      this->emitWrap(out, wrap);
    } break;
    case S::ARRAY_SUBSYMBOL: {
      this->emitNullaryExpression(out, K::INSTANTIATE_ARRAY);
    } break;
    case S::SPECIALIZED_ARRAY_SUBSYMBOL: {
      const rq::SpecializedArraySubsymbol &array =
          llvm::cast<rq::SpecializedArraySubsymbol>(entity);
      this->emitSpecializedArraySubsymbol(out, array);
    } break;
    case S::STACK_ARRAY_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_STACK_ARRAY);
      break;
    case S::REF_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_REF);
      break;
    case S::PTR_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_PTR);
      break;
    case S::SLICE_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_SLICE);
      break;
    case S::SPLIT_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_SPLIT);
      break;
    case S::GENERIC_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_GENERIC);
      break;
    case S::COMPOSITION_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_COMPOSITION);
      break;
    case S::ADAPTION_SUBSYMBOL:
      this->emitNullaryExpression(out, K::INSTANTIATE_ADAPTION);
      break;
    case S::SPECIALIZED_ADAPTION_SUBSYMBOL: {
      const rq::SpecializedAdaptionSubsymbol &adaption =
          llvm::cast<rq::SpecializedAdaptionSubsymbol>(entity);
      out << "[" << rq::getName(K::SPECIALIZE) << " ";
      this->emitNullaryExpression(out, K::INSTANTIATE_ADAPTION);
      out << ", ";
      this->emitEntity(out, adaption.getAdaptedType());
      out << "]";
    } break;
    case S::INTERVAL_SUBSYMBOL:
      [[fallthrough]];
    case S::INFINITE_SEQUENCE_SUBSYMBOL:
      [[fallthrough]];
    case S::FINITE_SEQUENCE_SUBSYMBOL: {
      const rq::SequenceSubsymbol &sequence =
          llvm::cast<rq::SequenceSubsymbol>(entity);
      this->emitSequenceSubsymbol(out, sequence);
    } break;
    case S::MODULE: {
      const rq::Module &module = llvm::cast<rq::Module>(entity);
      this->emitModule(out, module);
    } break;
    case S::IMPORT: {
      const rq::Import &import = llvm::cast<rq::Import>(entity);
      this->emitImport(out, import);
    } break;
    case S::REALIZATION: {
      const rq::Realization &realization = llvm::cast<rq::Realization>(entity);
      this->emitRealization(out, realization);
    } break;
    case S::CONFORMITY: {
      const rq::Conformity &conformity = llvm::cast<rq::Conformity>(entity);
      this->emitConformity(out, conformity);
    } break;
    case S::JUXT_TYPE: {
      const rq::JuxtType &juxt = llvm::cast<rq::JuxtType>(entity);
      this->emitJuxtType(out, juxt);
    } break;
    case S::TRIP: {
      const rq::Trip &trip = llvm::cast<rq::Trip>(entity);
      this->emitTrip(out, trip);
    } break;
    case S::ENUMERATOR: {
      const rq::Enumerator &enumerator = llvm::cast<rq::Enumerator>(entity);
      this->emitEnumerator(out, enumerator);
    } break;
    case S::ANCHOR:
      RQ_UNREACHABLE();
    case S::POST_EAGER_VARIABLE:
      RQ_UNREACHABLE();
    case S::PRE_EAGER_VARIABLE:
      RQ_UNREACHABLE();
    case S::SIGNATURE_PARAMETER:
      [[fallthrough]];
    case S::LAYOUT_PARAMETER:
      this->emitParameterChain(out, llvm::cast<rq::Parameter>(entity));
      break;
    case S::SIGNATURE_TYPE:
      this->emitSignatureType(out, llvm::cast<rq::SignatureType>(entity));
      break;
    case S::LAYOUT_TYPE:
      this->emitLayoutType(out, llvm::cast<rq::LayoutType>(entity));
      break;
    case S::PLACEMENT_TYPE:
      this->emitPlacementType(out, llvm::cast<rq::PlacementType>(entity));
      break;
    case S::SYNONYM_TYPE:
      this->emitUnidentifiedSynonymType(
          out, llvm::cast<rq::UnidentifiedSynonymType>(entity));
      break;
    case S::IDENTIFIED_SYNONYM_TYPE:
      this->emitIdentifiedSynonymType(
          out, llvm::cast<rq::IdentifiedSynonymType>(entity));
      break;
    case S::C_TABLE:
      this->emitNullaryExpression(out, K::C);
      break;
    case S::NAMESPACE:
      this->emitNamespace(out, llvm::cast<rq::Namespace>(entity));
      break;
    case S::IF_STATEMENT: {
      const rq::IfStatement &scope = llvm::cast<rq::IfStatement>(entity);
      this->emitIfStatement(out, scope);
    } break;
    case S::ELSE_IF_STATEMENT: {
      const rq::ElseIfStatement &scope =
          llvm::cast<rq::ElseIfStatement>(entity);
      this->emitElseIfStatement(out, scope);
    } break;
    case S::ELSE_STATEMENT: {
      const rq::ElseStatement &scope = llvm::cast<rq::ElseStatement>(entity);
      this->emitElseStatement(out, scope);
    } break;
    case S::SWITCH_STATEMENT: {
      const rq::SwitchStatement &scope =
          llvm::cast<rq::SwitchStatement>(entity);
      this->emitSwitchStatement(out, scope);
    } break;
    case S::CASE_STATEMENT: {
      const rq::CaseStatement &scope = llvm::cast<rq::CaseStatement>(entity);
      this->emitCaseStatement(out, scope);
    } break;
    case S::FOR_STATEMENT: {
      const rq::ForStatement &scope = llvm::cast<rq::ForStatement>(entity);
      this->emitForStatement(out, scope);
    } break;
    case S::WHILE_STATEMENT: {
      const rq::WhileStatement &scope = llvm::cast<rq::WhileStatement>(entity);
      this->emitWhileStatement(out, scope);
    } break;
    case S::SCOPE_STATEMENT: {
      const rq::ScopeStatement &scope = llvm::cast<rq::ScopeStatement>(entity);
      this->emitScopeStatement(out, scope);
    } break;
    case S::FOLD_STATEMENT: {
      const rq::FoldStatement &scope = llvm::cast<rq::FoldStatement>(entity);
      this->emitFoldStatement(out, scope);
    } break;
    case S::CLASS_OVERLOAD: {
      const rq::ClassOverload &overload = llvm::cast<rq::ClassOverload>(entity);
      this->emitClassOverload(out, overload);
    } break;
    case S::ENUM_OVERLOAD: {
      const rq::EnumOverload &overload = llvm::cast<rq::EnumOverload>(entity);
      this->emitEnumOverload(out, overload);
    } break;
    case S::INTERFACE_OVERLOAD: {
      const rq::InterfaceOverload &overload =
          llvm::cast<rq::InterfaceOverload>(entity);
      this->emitInterfaceOverload(out, overload);
    } break;
    case S::ADAPTER_OVERLOAD: {
      const rq::AdapterOverload &overload =
          llvm::cast<rq::AdapterOverload>(entity);
      this->emitAdapterOverload(out, overload);
    } break;
    case S::PROC_OVERLOAD: {
      const rq::ProcOverload &overload = llvm::cast<rq::ProcOverload>(entity);
      this->emitProcOverload(out, overload);
    } break;
    case S::LAZY_VARIABLE_OVERLOAD: {
      const rq::LazyVariableOverload &overload =
          llvm::cast<rq::LazyVariableOverload>(entity);
      this->emitLazyVariableOverload(out, overload);
    } break;
    case S::PORTAL:
      RQ_UNREACHABLE();
    case S::ALIAS_OVERLOAD:
      RQ_UNREACHABLE();
    case S::CONCEPT_OVERLOAD: {
      const rq::ConceptOverload &overload =
          llvm::cast<rq::ConceptOverload>(entity);
      this->emitConceptOverload(out, overload);
    } break;
    case S::VARIANT_OVERLOAD: {
      const rq::VariantOverload &overload =
          llvm::cast<rq::VariantOverload>(entity);
      this->emitVariantOverload(out, overload);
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
      this->emitClassTemplate(out, symbol);
    } break;
    case S::ENUM_TEMPLATE: {
      const rq::EnumTemplate &symbol = llvm::cast<rq::EnumTemplate>(entity);
      this->emitEnumTemplate(out, symbol);
    } break;
    case S::INTERFACE_TEMPLATE: {
      const rq::InterfaceTemplate &symbol =
          llvm::cast<rq::InterfaceTemplate>(entity);
      this->emitInterfaceTemplate(out, symbol);
    } break;
    case S::ADAPTER_TEMPLATE: {
      const rq::AdapterTemplate &symbol =
          llvm::cast<rq::AdapterTemplate>(entity);
      this->emitAdapterTemplate(out, symbol);
    } break;
    case S::PROC_TEMPLATE: {
      const rq::ProcTemplate &symbol = llvm::cast<rq::ProcTemplate>(entity);
      this->emitProcTemplate(out, symbol);
    } break;
    case S::LAZY_VARIABLE_TEMPLATE: {
      const rq::LazyVariableTemplate &symbol =
          llvm::cast<rq::LazyVariableTemplate>(entity);
      this->emitLazyVariableTemplate(out, symbol);
    } break;
    case S::ALIAS_TEMPLATE:
      RQ_TODO_IMPLEMENTATION();
    case S::CONCEPT_TEMPLATE: {
      const rq::ConceptTemplate &symbol =
          llvm::cast<rq::ConceptTemplate>(entity);
      this->emitConceptTemplate(out, symbol);
    } break;
    case S::VARIANT_TEMPLATE: {
      const rq::VariantTemplate &symbol =
          llvm::cast<rq::VariantTemplate>(entity);
      this->emitVariantTemplate(out, symbol);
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
      this->emitPolymorph(out, polymorph);
    } break;
    case S::ALIAS_POLYMORPH:
      RQ_UNREACHABLE();
    default:
      RQ_TODO_IMPLEMENTATION();
    }
  } else if (rq::getIsConstantKind(entity.getId())) {
    switch (entity.getConstantKind()) {

    default:
      RQ_UNREACHABLE();
    }
  } else {
    RQ_UNREACHABLE();
  }
}

void Context::emitIfStatement(llvm::raw_ostream &out,
                              const rq::IfStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitElseIfStatement(llvm::raw_ostream &out,
                                  const rq::ElseIfStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitElseStatement(llvm::raw_ostream &out,
                                const rq::ElseStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitSwitchStatement(llvm::raw_ostream &out,
                                  const rq::SwitchStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitCaseStatement(llvm::raw_ostream &out,
                                const rq::CaseStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitForStatement(llvm::raw_ostream &out,
                               const rq::ForStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitWhileStatement(llvm::raw_ostream &out,
                                 const rq::WhileStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitScopeStatement(llvm::raw_ostream &out,
                                 const rq::ScopeStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitFoldStatement(llvm::raw_ostream &out,
                                const rq::FoldStatement &scope) {
  this->emitEagerScope(out, scope);
}

void Context::emitClassOverload(llvm::raw_ostream &out,
                                const rq::ClassOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitEnumOverload(llvm::raw_ostream &out,
                               const rq::EnumOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitInterfaceOverload(llvm::raw_ostream &out,
                                    const rq::InterfaceOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitAdapterOverload(llvm::raw_ostream &out,
                                  const rq::AdapterOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitProcOverload(llvm::raw_ostream &out,
                               const rq::ProcOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitConceptOverload(llvm::raw_ostream &out,
                                  const rq::ConceptOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitVariantOverload(llvm::raw_ostream &out,
                                  const rq::VariantOverload &overload) {
  this->emitLazyOverload(out, overload);
}

void Context::emitClassTemplate(llvm::raw_ostream &out,
                                const rq::ClassTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitEnumTemplate(llvm::raw_ostream &out,
                               const rq::EnumTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitInterfaceTemplate(llvm::raw_ostream &out,
                                    const rq::InterfaceTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitAdapterTemplate(llvm::raw_ostream &out,
                                  const rq::AdapterTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitProcTemplate(llvm::raw_ostream &out,
                               const rq::ProcTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitLazyVariableTemplate(llvm::raw_ostream &out,
                                       const rq::LazyVariableTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitConceptTemplate(llvm::raw_ostream &out,
                                  const rq::ConceptTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitVariantTemplate(llvm::raw_ostream &out,
                                  const rq::VariantTemplate &symbol) {
  this->emitLazyTemplate(out, symbol);
}

void Context::emitInterface(llvm::raw_ostream &out,
                            const rq::Interface &interface) {
  this->emitFullPath(out, interface);
}

void Context::emitNullaryExpression(llvm::raw_ostream &out,
                                    rq::Keyword keyword) {
  out << "[" << rq::getName(keyword) << "]";
}

void Context::emitIndent(llvm::raw_ostream &out, unsigned indent) {
  for (unsigned i = 0; i < indent; i++) {
    out << "  ";
  }
}

void Context::emitSourceLocation(llvm::raw_ostream &out,
                                 const rq::Expression &expression,
                                 bool with_file) {
  if (!expression.getHasSourceText()) {
    out << "(no position)";
    return;
  }
  const rq::SourceLocation start =
      this->getSourceLocation(expression.getLlvmSourceBegin());
  if (with_file) {
    out << start.file << ":";
  }
  out << start.line << ':' << start.column;
  if (expression.getSourceTextLength() != 0) {
    const rq::SourceLocation end =
        this->getSourceLocation(expression.getLlvmSourceEnd());
    out << '-' << end.line << ':' << end.column;
  }
}

void Context::emitExpression(llvm::raw_ostream &out, const rq::Expression &top,
                             rq::EmitExpressionFlags flags, unsigned indent) {
  using F = rq::EmitExpressionFlags;
  const bool multiline = rq::getHasAll(flags, F::MULTILINE);
  if (!rq::getHasAll(flags, F::INDENT)) {
    indent = 0;
  }
  this->emitIndent(out, indent);
  if (multiline && !rq::getNoComment()) {
    out << "#! ";
    this->emitSourceLocation(out, top);
    if (top.getIsInternal()) {
      out << " " << top.getName();
    }
    if (top.getIsInserted()) {
      out << " (inserted)";
    }
    if (top.getHasSituatorError()) {
      out << " (error)";
    }
    out << '\n';
    this->emitIndent(out, indent);
  }
  if (top.getIsLiteral()) {
    const llvm::StringRef text =
        top.getIsTextLiteral() ? top.getLiteralText() : top.getSourceText();
    if (multiline) {
      out << text;
    } else {
      for (char c : text) {
        switch (c) {
        case '\n':
          out << "\\n";
          break;
        case '\r':
          out << "\\r";
          break;
        case '\v':
          out << "\\v";
          break;
        default:
          out << c;
          break;
        }
      }
    }
    return;
  }
  out << '[' << top.getName();
  for (const rq::Expression &branch : top.getBranchSubrange()) {
    out << (multiline ? '\n' : ' ');
    this->emitExpression(out, branch, flags, multiline ? indent + 1 : 0);
    if (branch.getIsStatement()) {
      out << ';';
    } else if (branch.getIsTag() && branch.getHasNext()) {
      out << ',';
    }
  }
  if (multiline && top.getHasBranch()) {
    out << '\n';
    this->emitIndent(out, indent);
  }
  out << ']';
}

void Context::emitStoreValue(llvm::raw_ostream &out, const rq::Store &store) {
  using S = rq::SymbolKind;
  const rq::QualifiedType &qtype = store.getQtype();
  const rq::Symbol &type = qtype.getType();
  switch (type.getSymbolKind()) {
  case S::NONE:
    RQ_UNREACHABLE();

  // PARTIAL TYPES
  case S::INTEGER_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::FLOAT_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::STRING_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::GLYPH_LITERAL_TYPE:
    RQ_UNREACHABLE();
  case S::RANDOM_SYMBOL_TYPE:
    RQ_UNREACHABLE();
  case S::UNINIT_TYPE:
    RQ_UNREACHABLE();
  case S::INDETERMINATE_TYPE:
    RQ_UNREACHABLE();

  // SEQUENCE TYPES
  case S::WHILST_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::DO_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // FIGURATIVE
  case S::UNKNOWN_TYPE:
    RQ_UNREACHABLE();
  case S::INFERENCE_TYPE:
    RQ_UNREACHABLE();
  case S::VOID_TYPE:
    RQ_UNREACHABLE();
  case S::NO_RETURN_TYPE:
    RQ_UNREACHABLE();

  // REFLECTION TYPES
  case S::EXPRESSION_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::EXPRESSION_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SYMBOL_RANGE_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // FITTING PRIMITIVE TYPES
  case S::FITTING_FSINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::FITTING_FUINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::FITTING_LSINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::FITTING_LUINT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // PLATFORM PRIMITIVE TYPES
  case S::BOOLEAN_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::FLOAT_TYPE: {
    const rq::Value *value_ptr = store.getValuePtr(0);
    if (value_ptr == nullptr) {
      out << "removed";
      return;
    }
    const rq::Value &value = rq::dereferencePtr(value_ptr);
    if (std::holds_alternative<rq::UnsetValue>(value)) {
      out << "unset";
      return;
    }
    const rq::ApFloatValue &float_ = std::get<rq::ApFloatValue>(value);
    llvm::SmallString<16> text{};
    float_.llvm_float.toString(text);
    out << text;
    return;
  }
  case S::HALF_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SINGLE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::DOUBLE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::QUADRUPLE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SINT_TYPE: {
    const rq::Value *value_ptr = store.getValuePtr(0);
    if (value_ptr == nullptr) {
      out << "removed";
      return;
    }
    const rq::Value &value = rq::dereferencePtr(value_ptr);
    if (std::holds_alternative<rq::UnsetValue>(value)) {
      out << "unset";
      return;
    }
    const rq::ApIntValue &int_ = std::get<rq::ApIntValue>(value);
    llvm::SmallString<16> text{};
    int_.llvm_int.toString(text, 10, type.getIsSigned());
    out << text;
    return;
  }
  case S::UINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SSIZE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::USIZE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SINDEX_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::UINDEX_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::CHAR_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // STANDARD PRIMITIVE TYPE
  case S::BINARY16_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::BINARY32_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::BINARY64_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::BINARY128_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::BFLOAT16_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::ASCII_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::UTF8_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::UTF32_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // SCALED PRIMITIVE TYPES
  case S::SCALED_SINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_UINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_FSINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_FUINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_LSINT_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_LUINT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // MODIFIERS
  case S::NO_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ANCHOR_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INITS_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::FLANK_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::OPAQUE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PUBLIC_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::EXPORT_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PARTIALLY_MUTABLE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::EAGER_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::POST_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PRE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUMERATOR_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::RUNTIME_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::COMTIME_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ANYTIME_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::STARTUP_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::SINGLETON_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::CAPTURE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INLINE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PURE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::MANGLE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PACK_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::LIKELY_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::UNLIKELY_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::DEPRECIATED_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::EXPERIMENTAL_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::MOVABLE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::COPYABLE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIADIC_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::POLYADIC_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::LOCATION_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::TEMPLATE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::CONSTRAINT_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::AUTO_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::VIRTUAL_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::REQUIRE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ENSURE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_ELEMENT_COUNT_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_AT_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_SLICE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_DESTROY_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_PEEK_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_CONSUME_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_PROBE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_ITERATE_MODIFIER:
    RQ_TODO_IMPLEMENTATION();

  // QUALIFIERS
  case S::NO_MUT_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::PARTIAL_MUT_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::MUT_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::NO_BOUND_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::BOUND_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::NO_ALIGN_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIGN_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::NO_UNINIT_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::UNINIT_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::NO_TEXTUAL_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::TEXTUAL_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();

  // ATTACHED ATTRIBUTES
  case S::ATTACHED_MODIFIER:
    RQ_TODO_IMPLEMENTATION();
  case S::ATTACHED_QUALIFIER:
    RQ_TODO_IMPLEMENTATION();

  // BUILTIN CONCEPTS
  case S::ANY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::TYPE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::COMTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::RUNTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ANYTIME_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ITERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ROUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FIGURATIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::REFLECTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FITTING_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PLATFORM_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::STANDARD_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SCALED_PRIMITIVE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::UNSIGNED_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::EXACT_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LEAST_INT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::BINARY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::BFLOAT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::GLYPH_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SUBSYMBOL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ARRAY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::STACK_ARRAY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::REF_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PTR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SLICE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SPLIT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::COMPOSITION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MODULE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::IMPORT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PORTAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::REALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONFORMITY_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::TRIP_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::JUXT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERVAL_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INFINITE_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FINITE_SEQUENCE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::EAGER_DECLARATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ANCHOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUMERATOR_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::POST_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PRE_EAGER_VARIABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SIGNATURE_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_PARAMETER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PARAMETER_LIST_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SIGNATURE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PLACEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SYNONYM_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SYMBOL_TABLE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::NAMESPACE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::EAGER_SCOPING_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_IF_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SWITCH_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CASE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FOR_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::WHILE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SCOPE_STATEMENT_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CLASS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CLASS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CLASS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CLASS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_IMPLEMENTATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_OVERLOAD_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_SPECIALIZATION_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_TEMPLATE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ATTRIBUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ANCHOR_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::FORKED_INITIALIZATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONTAINER_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VISIBILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ACCESS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MUTABILITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::EVALUATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::DIALECT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::TENURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INITIALIZATION_TIME_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CLOSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LINKAGE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SIDE_EFFECTS_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MANGLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::PACK_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::BRANCH_TREND_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::SUPPORT_NOTICE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MOVABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::COPYABLE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::POLYADIC_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::OFFSET_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_DECLARATION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::CONSTRAINT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::DEDUCTION_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::VIRTUALITY_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::REQUIRE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ENSURE_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::INHERENT_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::MUT_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::BOUND_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIGN_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::UNINIT_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::TEXTUAL_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ATTACHED_ATTRIBUTE_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ATTACHED_MODIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();
  case S::ATTACHED_QUALIFIER_CONCEPT:
    RQ_TODO_IMPLEMENTATION();

  // VARIADIC ARGUMENTS
  case S::VARIADIC_ARGUMENTS_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // QUALIFIED TYPE
  case S::QUALIFIED_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // WRAP
  case S::WRAP:
    RQ_TODO_IMPLEMENTATION();

  // SUBSYMBOLS
  case S::ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPECIALIZED_ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::STACK_ARRAY_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::REF_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::PTR_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SLICE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPLIT_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::GENERIC_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::COMPOSITION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::SPECIALIZED_ADAPTION_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERVAL_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::INFINITE_SEQUENCE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();
  case S::FINITE_SEQUENCE_SUBSYMBOL:
    RQ_TODO_IMPLEMENTATION();

  // MODULES
  case S::MODULE:
    RQ_TODO_IMPLEMENTATION();

  // IMPORTS
  case S::IMPORT:
    RQ_TODO_IMPLEMENTATION();

  // REALIZATION
  case S::REALIZATION:
    RQ_TODO_IMPLEMENTATION();

  // CONFORMITY
  case S::CONFORMITY:
    RQ_TODO_IMPLEMENTATION();

  // JUXT LIST
  case S::JUXT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // TRIP
  case S::TRIP:
    RQ_TODO_IMPLEMENTATION();

  // EAGER DECLARATIONS
  case S::ANCHOR:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUMERATOR:
    RQ_TODO_IMPLEMENTATION();
  case S::POST_EAGER_VARIABLE:
    RQ_TODO_IMPLEMENTATION();
  case S::PRE_EAGER_VARIABLE:
    RQ_TODO_IMPLEMENTATION();

  // PARAMETERS
  case S::SIGNATURE_PARAMETER:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_PARAMETER:
    RQ_TODO_IMPLEMENTATION();

  // PARAMETER LISTS
  case S::SIGNATURE_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::LAYOUT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // PLACEMENTS
  case S::PLACEMENT_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // SYNONYMS
  case S::SYNONYM_TYPE:
    RQ_TODO_IMPLEMENTATION();
  case S::IDENTIFIED_SYNONYM_TYPE:
    RQ_TODO_IMPLEMENTATION();

  // SYMBOL TABLES
  case S::C_TABLE:
    RQ_TODO_IMPLEMENTATION();
  case S::NAMESPACE:
    RQ_TODO_IMPLEMENTATION();

  // EAGER SCOPING STATEMENTS
  case S::IF_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_IF_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::ELSE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::SWITCH_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::CASE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::FOR_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::WHILE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::SCOPE_STATEMENT:
    RQ_TODO_IMPLEMENTATION();
  case S::FOLD_STATEMENT:
    RQ_TODO_IMPLEMENTATION();

  // OVERLOADS
  case S::CLASS_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::PORTAL:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_OVERLOAD:
    RQ_TODO_IMPLEMENTATION();

  // SPECIALIZATIONS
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
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_SPECIALIZATION:
    RQ_TODO_IMPLEMENTATION();

  // TEMPLATES
  case S::CLASS_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_TEMPLATE:
    RQ_TODO_IMPLEMENTATION();

  // POLYMORPHS
  case S::CLASS_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ENUM_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::INTERFACE_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ADAPTER_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::PROC_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::LAZY_VARIABLE_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::ALIAS_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::CONCEPT_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();
  case S::VARIANT_POLYMORPH:
    RQ_TODO_IMPLEMENTATION();

  case S::LAST:
    RQ_TODO_IMPLEMENTATION();
  }
  RQ_UNREACHABLE();
}

void Context::emitModuleLoadedAst(llvm::raw_ostream &out,
                                  const rq::Module &module) {
  this->emitModuleAst(out, module, module.getExpressionPtr());
}

void Context::emitModuleGeneratedAst(llvm::raw_ostream &out,
                                     const rq::Module &module) {
  const rq::Expression *first_ptr = module.getGeneratedExpressionPtr();
  if (first_ptr != nullptr) {
    this->emitModuleAst(out, module, first_ptr);
  }
}

void Context::emitModuleAst(llvm::raw_ostream &out, const rq::Module &module,
                            const rq::Expression *first_ptr) {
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
  out << "#! " << rq::emitStringLiteral(path) << "\n";
  if (first_ptr != nullptr) {
    for (const rq::Expression &branch : first_ptr->getInclusiveNextSubrange()) {
      this->emitExpression(out, branch);
      if (branch.getIsStatement()) {
        out << ";\n";
      } else if (branch.getIsTag()) {
        if (branch.getHasNext()) {
          out << ",\n";
        } else {
          out << "\n";
        }
      } else {
        out << "\n";
      }
    }
  }
}

} // namespace rq
