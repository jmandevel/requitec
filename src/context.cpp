#include <rq/build.hpp>
#include <rq/codeunits.hpp>
#include <rq/context.hpp>
#include <rq/emit.hpp>
#include <rq/entity.hpp>
#include <rq/generate.hpp>
#include <rq/literals.hpp>
#include <rq/options.hpp>
#include <rq/parse.hpp>
#include <rq/situate.hpp>
#include <rq/tokenize.hpp>
#include <rq/tokens.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Format.h>
#include <llvm/Support/Path.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <bit>
#include <optional>
#include <system_error>
#include <utility>

namespace rq {

bool Context::validateSourceText(const rq::ModuleDetail &detail) {
  bool is_ok = true;
  unsigned continue_bytes = 0;
  // continue_min and continue_max are used to prevent overlong encodings.
  // https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/#G27288
  unsigned char continue_min = 0x80;
  unsigned char continue_max = 0xBF;
  llvm::SMLoc extended_char_start;
  for (const char &c : detail.getBuffer()) {
    if (!rq::getIsValid(c)) {
      this->logErrorInvalidUtf8Codeunit(llvm::SMLoc::getFromPointer(&c), c);
      is_ok = false;
    }
    if (rq::getIsExtended(c)) {
      const unsigned new_continue_bytes = rq::getExtendedStartCount(c);
      if (continue_bytes != 0) {
        if (new_continue_bytes != 0) {
          llvm::SMLoc cur_location = llvm::SMLoc::getFromPointer(&c);
          this->logErrorInvalidUtf8Continuation(extended_char_start,
                                                cur_location, c);
          is_ok = false;
          extended_char_start = llvm::SMLoc();
          continue_bytes = 0;
        } else {
          const unsigned char codeunit = std::bit_cast<unsigned char>(c);
          if (codeunit < continue_min || codeunit > continue_max) {
            this->logErrorInvalidUtf8Continuation(
                extended_char_start, llvm::SMLoc::getFromPointer(&c), c);
            is_ok = false;
          }
          continue_bytes--;
          continue_min = 0x80;
          continue_max = 0xBF;
        }
      } else if (new_continue_bytes == 0) {
        const llvm::SMLoc location = llvm::SMLoc::getFromPointer(&c);
        this->logErrorInvalidUtf8Continuation(location, location, c);
        is_ok = false;
      } else {
        extended_char_start = llvm::SMLoc::getFromPointer(&c);
        continue_bytes = new_continue_bytes;
        continue_min = 0x80;
        continue_max = 0xBF;
        switch (std::bit_cast<unsigned char>(c)) {
        case 0xE0:
          continue_min = 0xA0;
          break;
        case 0xED:
          continue_max = 0x9F;
          break;
        case 0xF0:
          continue_min = 0x90;
          break;
        case 0xF4:
          continue_max = 0x8F;
          break;
        default:
          break;
        }
      }
    } else if (continue_bytes != 0) {
      this->logErrorInvalidUtf8Continuation(extended_char_start,
                                            llvm::SMLoc::getFromPointer(&c), c);
      is_ok = false;
      extended_char_start = llvm::SMLoc();
      continue_bytes = 0;
    }
  }
  if (continue_bytes != 0) {
    this->logErrorIncompleteUtf8Sequence(
        extended_char_start,
        llvm::SMLoc::getFromPointer(detail.getBuffer().end()));
    is_ok = false;
  }
  return is_ok;
}

bool Context::tokenizeSourceText(rq::ModuleDetail &detail) {
  rq::Tokenizer tokenizer(*this, detail.getBuffer(), detail.getTokens(),
                          detail.getOriginalBuffer());
  const bool is_ok = tokenizer.tokenizeSourceText(detail);
  return is_ok;
}

void Context::initializeKeywordMap() {
  RQ_ASSERT(this->_keyword_map.empty(), "keyword map not empty");
  for (unsigned keyword_i = 0; keyword_i < rq::KEYWORD_COUNT; keyword_i++) {
    const rq::Keyword keyword = static_cast<rq::Keyword>(keyword_i);
    std::string_view name = rq::getName(keyword);
    this->_keyword_map.insert({name, keyword});
  }
}

rq::SourceLocation Context::getSourceLocation(llvm::SMLoc llvm_location) {
  const unsigned buffer_i =
      this->_llvm_source_mgr.FindBufferContainingLoc(llvm_location);
  const auto [line, column] =
      this->_llvm_source_mgr.getLineAndColumn(llvm_location, buffer_i);
  rq::SourceLocation source_location = {};
  source_location.file =
      this->_llvm_source_mgr.getMemoryBuffer(buffer_i)->getBufferIdentifier();
  source_location.line = line;
  source_location.column = column;
  return source_location;
}

rq::Keyword Context::getKeyword(llvm::Twine name) {
  RQ_ASSERT(!this->_keyword_map.empty(), "keyword map not initialized");
  llvm::SmallString<64> buffer;
  auto it = this->_keyword_map.find(name.toStringRef(buffer));
  if (it == this->_keyword_map.end()) {
    return rq::Keyword::NONE;
  }
  return it->getValue();
}

[[nodiscard]] rq::Keyword Context::getBuiltinKeyword(rq::Name name) {
  if (name.getKeyword() == rq::Keyword::NONE) {
    const rq::Keyword keyword = this->getKeyword(name.getText());
    return keyword;
  }
  return name.getKeyword();
}

rq::SourceRange Context::getSourceRange(const rq::Expression &expression) {
  rq::SourceRange source_range = {};
  source_range.start = this->getSourceLocation(expression.getLlvmSourceBegin());
  source_range.end = this->getSourceLocation(expression.getLlvmSourceEnd());
  return source_range;
}

std::string Context::getSourceLocationString(const rq::Expression &expression) {
  if (!expression.getHasSourceText()) {
    return "(no position)";
  }
  std::string result;
  llvm::raw_string_ostream out(result);
  const rq::SourceLocation start =
      this->getSourceLocation(expression.getLlvmSourceBegin());
  out << start.line << ':' << start.column;
  if (expression.getSourceTextLength() != 0) {
    const rq::SourceLocation end =
        this->getSourceLocation(expression.getLlvmSourceEnd());
    out << '-' << end.line << ':' << end.column;
  }
  return result;
}

std::error_code Context::canonicalizePath(llvm::SmallVectorImpl<char> &path) {
  std::error_code ec = llvm::sys::fs::make_absolute(path);
  if (ec) {
    return ec;
  }
  ec = llvm::sys::fs::real_path(path, path, false);
  if (ec) {
    return ec;
  }
  llvm::sys::path::remove_dots(path, /*remove_dot_dot=*/true);
  llvm::sys::path::native(path);
  return ec;
}

llvm::ErrorOr<llvm::MemoryBufferRef>
Context::loadRequiteFileBuffer(llvm::StringRef path) {
  RQ_ASSERT(!path.empty(), "path is empty");
  llvm::ErrorOr<std::unique_ptr<llvm::MemoryBuffer>> buffer_eo =
      llvm::MemoryBuffer::getFile(path, /*IsText=*/true,
                                  /*RequiresNullTerminator=*/true,
                                  /*IsVolatile=*/false, std::nullopt);
  if (buffer_eo) {
    llvm::MemoryBufferRef ref = buffer_eo.get().get()->getMemBufferRef();
    std::ignore = this->_llvm_source_mgr.AddNewSourceBuffer(
        std::move(buffer_eo.get()), llvm::SMLoc());
    return ref;
  }
  return buffer_eo.getError();
}

bool Context::loadSourceModule() {
  RQ_ASSERT(!this->getHasSourceModule(), "already has source module");
  llvm::SmallString<128> input_path = rq::getInputFilePath();
  llvm::StringRef file_extension = llvm::sys::path::extension(input_path);
  rq::RequiteFileKind file_kind = rq::RequiteFileKind::NORMATIVE;
  if (file_extension == rq::DESCRIPTIVE_REQUITE_EXTENSION) {
    file_kind = rq::RequiteFileKind::DESCRIPTIVE;
  } else if (file_extension == rq::GENERATED_REQUITE_EXTENSION) {
    file_kind = rq::RequiteFileKind::GENERATED;
  } else if (file_extension != rq::REQUITE_EXTENSION) {
    this->logErrorSourceFileNoRqExtension(input_path);
    return false;
  }
  std::error_code ec = this->canonicalizePath(input_path);
  if (ec) {
    this->logErrorFailedToCanonicalizePath(input_path, ec);
    return false;
  }
  llvm::ErrorOr<llvm::MemoryBufferRef> buffer_eo =
      this->loadRequiteFileBuffer(input_path);
  if (!buffer_eo) {
    this->logErrorFailedToLoadSourceFileBuffer(input_path,
                                               buffer_eo.getError());
    return false;
  }
  llvm::sys::path::replace_extension(input_path, "");
  llvm::StringRef final_path = this->saveString(input_path);
  rq::ModuleDetail detail(rq::ModuleKind::SOURCE, file_kind, final_path,
                          buffer_eo.get().getBuffer());
  if (!this->validateSourceText(detail)) {
    return false;
  }
  const bool tokens_ok = this->tokenizeSourceText(detail);
  if (rq::getEmitMode() == rq::EMIT_TOKENS) {
    if (!this->emitTokens(rq::getOutputFilePath(), detail.getTokens())) {
      return false;
    }
    return tokens_ok;
  }
  if (!tokens_ok) {
    return false;
  }
  this->initializeKeywordMap();
  const bool parsed_ok = this->parseRequite(detail);
  rq::Module &source_module = this->acquireModule(std::move(detail));
  if (rq::getEmitMode() == rq::EMIT_PARSED) {
    if (!this->emitRequite(rq::getOutputFilePath(), source_module)) {
      return false;
    }
    return parsed_ok;
  }
  if (!parsed_ok || !this->situateRequite(source_module)) {
    return false;
  }
  if (rq::getEmitMode() == rq::EMIT_SITUATED) {
    return this->emitRequite(rq::getOutputFilePath(), source_module);
  }
  this->_source_module_ptr = &source_module;
  return true;
}

rq::Module *Context::loadImportModule(const rq::Expression &expression,
                                      llvm::StringRef import_string,
                                      const rq::Module &importer) {
  llvm::SmallString<128> found_path;
  bool file_found = false;
  rq::RequiteFileKind file_kind = rq::RequiteFileKind::NORMATIVE;
  for (const std::string &dir : rq::getImportDirectories()) {
    for (const auto candidate_kind :
         {rq::RequiteFileKind::NORMATIVE, rq::RequiteFileKind::DESCRIPTIVE,
          rq::RequiteFileKind::GENERATED}) {
      if (importer.getFileKind() == rq::RequiteFileKind::GENERATED) {
        if (candidate_kind != rq::RequiteFileKind::GENERATED) {
          continue;
        }
      } else {
        if (candidate_kind == rq::RequiteFileKind::GENERATED) {
          continue;
        }
      }
      llvm::StringRef extension;
      switch (candidate_kind) {
      case rq::RequiteFileKind::NORMATIVE:
        extension = rq::REQUITE_EXTENSION;
        break;
      case rq::RequiteFileKind::DESCRIPTIVE:
        extension = rq::DESCRIPTIVE_REQUITE_EXTENSION;
        break;
      case rq::RequiteFileKind::GENERATED:
        extension = rq::GENERATED_REQUITE_EXTENSION;
        break;
      }
      llvm::SmallString<128> candidate_path(dir);
      llvm::sys::path::append(candidate_path, import_string, extension);
      if (!llvm::sys::fs::exists(candidate_path)) {
        candidate_path = dir;
        llvm::sys::path::append(candidate_path, import_string);
        candidate_path += extension;
      }
      if (llvm::sys::fs::exists(candidate_path)) {
        found_path = candidate_path;
        file_kind = candidate_kind;
        file_found = true;
        break;
      }
    }
    if (file_found) {
      break;
    }
  }
  if (!file_found) {
    this->logErrorImportFileNotFound(expression, import_string);
    return nullptr;
  }
  std::error_code ec = this->canonicalizePath(found_path);
  if (ec) {
    this->logErrorFailedToCanonicializeImportPath(expression, ec);
    return nullptr;
  }
  llvm::SmallString<128> extensionless_path = found_path;
  llvm::sys::path::replace_extension(extensionless_path, "");
  auto found_it = this->_module_map.find(found_path);
  if (found_it != this->_module_map.end()) {
    return found_it->second;
  }
  llvm::ErrorOr<llvm::MemoryBufferRef> buffer_eo =
      this->loadRequiteFileBuffer(found_path);
  if (!buffer_eo) {
    this->logErrorFailedToLoadImportFileBuffer(expression, ec);
    return nullptr;
  }
  llvm::StringRef final_path = this->saveString(extensionless_path);
  rq::ModuleDetail detail(rq::ModuleKind::IMPORT, file_kind, final_path,
                          buffer_eo.get().getBuffer());
  if (!this->validateSourceText(detail)) {
    return nullptr;
  }
  if (!this->tokenizeSourceText(detail)) {
    return nullptr;
  }
  if (!this->parseRequite(detail)) {
    return nullptr;
  }
  rq::Module &import_module = this->acquireModule(std::move(detail));
  if (!this->situateRequite(import_module)) {
    return nullptr;
  }
  this->_module_map.insert(
      std::pair<llvm::StringRef, rq::Module *>(found_path, &import_module));
  return &import_module;
}

bool Context::initializeLlvm() {
  this->_llvm_context_uptr = std::make_unique<llvm::LLVMContext>();
  this->_llvm_module_uptr = std::make_unique<llvm::Module>(
      this->getSourceModule().getExtensionlessPath(), this->getLlvmContext());
  this->_llvm_ir_builder_uptr =
      std::make_unique<llvm::IRBuilder<>>(this->getLlvmContext());
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmParser();
  llvm::InitializeNativeTargetAsmPrinter();
  std::string triple_text = llvm::sys::getDefaultTargetTriple();
  std::string error;
  llvm::Triple triple = llvm::Triple(triple_text);
  const llvm::Target *target_ptr =
      llvm::TargetRegistry::lookupTarget(triple, error);
  if (target_ptr == nullptr) {
    this->logErrorFailedToFindLlvmTarget(triple_text, error);
    return false;
  }
  llvm::TargetOptions options;
  this->_llvm_target_machine_ptr =
      rq::dereferencePtr(target_ptr)
          .createTargetMachine(triple, "generic", "", options,
                               llvm::Reloc::PIC_);
  llvm::TargetMachine &target_machine = this->getLlvmTargetMachine();
  llvm::Module &module = this->getLlvmModule();
  module.setTargetTriple(target_machine.getTargetTriple());
  module.setDataLayout(target_machine.createDataLayout());
  return true;
}

bool Context::run() {
  if (!this->loadSourceModule()) {
    return false;
  }
  const rq::Emit emit_mode = rq::getEmitMode();
  if (emit_mode == rq::EMIT_TOKENS || emit_mode == rq::EMIT_PARSED ||
      emit_mode == rq::EMIT_SITUATED) {
    return true;
  }
  if (!this->getHasSourceModule()) {
    return false;
  }
  if (!this->initializeLlvm()) {
    return false;
  }
  if (!this->generateSourceModule()) {
    return false;
  }
  if (rq::getEmitMode() == rq::EMIT_GENERATED) {
    return this->emitRequite(rq::getOutputFilePath(), this->getSourceModule());
  }
  if (!this->buildLlvmIr()) {
    return false;
  }
  if (rq::getEmitMode() == rq::EMIT_IR) {
    if (!this->emitLlvmIr(rq::getOutputFilePath())) {
      return false;
    }
    return true;
  }
  if (rq::getEmitMode() == rq::EMIT_ASSEMBLY) {
    if (!this->emitAssembly(rq::getOutputFilePath())) {
      return false;
    }
    return true;
  }
  if (rq::getEmitMode() == rq::EMIT_OBJECT) {
    if (!this->emitObject(rq::getOutputFilePath())) {
      return false;
    }
    return true;
  }
  return true;
}

bool Context::parseRequite(rq::ModuleDetail &detail) {
  rq::RequiteParser parser(*this, detail.getTokens(), detail.getBuffer(),
                           detail.getFileKind(),
                           detail.getOriginalBuffer().data() != nullptr);
  rq::Expression *root_ptr = parser.parseExpressions();
  detail.setOrChangeExpression(root_ptr);
  return parser.getIsOk();
}

bool Context::situateRequite(rq::Module &module) {
  rq::Situator situator(*this);
  return situator.situateModule(module);
}

bool Context::generateSourceModule() {
  rq::Generator generator(*this);
  const bool is_ok = generator.generateSourceModule();
  return is_ok;
}

bool Context::buildLlvmIr() { RQ_TODO_IMPLEMENTATION(); }

bool Context::emitRequite(llvm::StringRef path, const rq::Module &module) {
  std::error_code ec;
  llvm::raw_fd_ostream output(path, ec, llvm::sys::fs::OF_Text);
  if (ec) {
    this->logErrorFailedToOpenOutputFile(path, ec);
    return false;
  }
  rq::RequiteEmitter emitter{*this, output};
  if (rq::getEmitMode() == rq::EMIT_GENERATED) {
    emitter.emitModuleGeneratedAst(module);
  } else {
    emitter.emitModuleLoadedAst(module);
  }
  output.close();
  return true;
}

bool Context::emitTokens(llvm::StringRef path,
                         llvm::ArrayRef<rq::Token> tokens) {
  std::error_code ec;
  llvm::raw_fd_ostream fout(path, ec, llvm::sys::fs::OF_Text);
  if (ec) {
    this->logErrorFailedToOpenOutputFile(path, ec);
    return false;
  }
  for (const rq::Token &token : tokens) {
    rq::SourceLocation location = {};
    if (token.getSourceTextPtr() != nullptr) {
      location = this->getSourceLocation(token.getLlvmSourceBegin());
    }
    llvm::StringRef text = token.getSourceText();
    fout << token.getName() << ",";
    fout << location.line << ",";
    fout << location.column << ",";
    fout << token.getSourceTextLength() << ",";
    fout << "\"";
    for (const char c : text) {
      fout << rq::getCsvQuotedValueText(c);
    }
    if (&token != &tokens.back()) {
      fout << "\",\n";
    } else {
      fout << "\"";
    }
  }
  fout.close();
  return true;
}

bool Context::emitLlvmIr(llvm::StringRef path) {
  std::error_code ec;
  llvm::raw_fd_ostream fout(path, ec, llvm::sys::fs::OF_Text);
  if (ec) {
    this->logErrorFailedToOpenIntermediateFile(path, ec);
    return false;
  }
  this->getLlvmModule().print(fout, nullptr);
  fout.close();
  return true;
}

bool Context::emitAssembly(llvm::StringRef path) {
  std::error_code ec;
  llvm::raw_fd_ostream fout(path, ec, llvm::sys::fs::OF_Text);
  if (ec) {
    this->logErrorFailedToOpenIntermediateFile(path, ec);
    return false;
  }
  llvm::legacy::PassManager pass;
  const auto file_type = llvm::CodeGenFileType::AssemblyFile;
  llvm::TargetMachine &target_machine = this->getLlvmTargetMachine();
  if (target_machine.addPassesToEmitFile(pass, fout, nullptr, file_type)) {
    this->logErrorFailedToAddPassesToEmitFile(path);
    return false;
  }
  pass.run(this->getLlvmModule());
  fout.flush();
  return true;
}

bool Context::emitObject(llvm::StringRef path) {
  std::error_code ec;
  llvm::raw_fd_ostream fout(path, ec, llvm::sys::fs::OF_Text);
  if (ec) {
    this->logErrorFailedToOpenIntermediateFile(path, ec);
    return false;
  }
  llvm::legacy::PassManager pass;
  const auto file_type = llvm::CodeGenFileType::ObjectFile;
  llvm::TargetMachine &target_machine = this->getLlvmTargetMachine();
  if (target_machine.addPassesToEmitFile(pass, fout, nullptr, file_type)) {
    this->logErrorFailedToAddPassesToEmitFile(path);
    return false;
  }
  pass.run(this->getLlvmModule());
  fout.flush();
  return true;
}

[[nodiscard]] llvm::Type *Context::getLlvmTypePtr(const rq::Symbol &symbol) {
  using S = rq::SymbolKind;
  switch (symbol.getSymbolKind()) {
  case S::QUALIFIED_TYPE: {
    const rq::QualifiedType &type = llvm::cast<rq::QualifiedType>(symbol);
    return this->getLlvmTypePtr(type.getType());
  }
  case S::SINT_TYPE:
  case S::UINT_TYPE:
  case S::SSIZE_TYPE:
    [[fallthrough]];
  case S::USIZE_TYPE: {
    const llvm::DataLayout &layout = this->getLlvmModule().getDataLayout();
    return layout.getIntPtrType(this->getLlvmContext());
  }
  case S::SINDEX_TYPE:
    [[fallthrough]];
  case S::UINDEX_TYPE:
    return this->getLlvmModule().getDataLayout().getIndexType(
        this->getLlvmContext(), 0);
  case S::SCALED_FSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_FUINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LSINT_TYPE:
    [[fallthrough]];
  case S::SCALED_LUINT_TYPE: {
    const unsigned depth =
        llvm::cast<rq::ScaledPrimitiveType>(symbol).getDepth();
    const llvm::DataLayout &layout = this->getLlvmModule().getDataLayout();
    if (llvm::Type *native =
            layout.getSmallestLegalIntType(this->getLlvmContext(), depth)) {
      return native;
    }
    [[fallthrough]];
  }
  case S::SCALED_SINT_TYPE:
    [[fallthrough]];
  case S::SCALED_UINT_TYPE: {
    const rq::ScaledPrimitiveType &type =
        llvm::cast<rq::ScaledPrimitiveType>(symbol);
    return llvm::IntegerType::get(this->getLlvmContext(), type.getDepth());
  }
  default:
    RQ_TODO_IMPLEMENTATION();
  }
}

[[nodiscard]] unsigned Context::getByteDepth() const { return 8; }

[[nodiscard]] unsigned Context::getMaxAlign() const {
  const llvm::Module &module = this->getLlvmModule();
  const llvm::Triple &target = module.getTargetTriple();
  const llvm::DataLayout &layout = module.getDataLayout();
  if (target.isX86() && target.isWindowsMSVCEnvironment()) {
    // https://learn.microsoft.com/en-us/cpp/build/x64-software-conventions?view=msvc-180#x64-type-and-storage-layout
    return static_cast<unsigned>(
        layout.getABITypeAlign(llvm::Type::getDoubleTy(module.getContext()))
            .value());
  }
  if (target.isX86() && target.isOSDarwin()) {
    // https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms
    return static_cast<unsigned>(
        layout.getABITypeAlign(llvm::Type::getX86_FP80Ty(module.getContext()))
            .value());
  }
  if (target.isX86() && target.isOSLinux() && target.isGNUEnvironment()) {
    // https://gcc.gnu.org/onlinedocs/gcc/x86-Options.html#index-malign-double
    if (target.isX86_32()) {
      return 16;
    }
    return static_cast<unsigned>(
        layout.getABITypeAlign(llvm::Type::getX86_FP80Ty(module.getContext()))
            .value());
  }
  RQ_TODO_IMPLEMENTATION();
}

[[nodiscard]] unsigned Context::getDefaultIntegerDepth() const {
  return this->getLlvmModule().getDataLayout().getPointerSizeInBits();
}

[[nodiscard]] unsigned Context::getDepth(const rq::Symbol &symbol) {
  llvm::Type *llvm_ty_ptr = this->getLlvmTypePtr(symbol);
  if (llvm_ty_ptr == nullptr) {
    return 0;
  }
  llvm::Type &llvm_ty = rq::dereferencePtr(llvm_ty_ptr);
  const llvm::DataLayout &layout = this->getLlvmModule().getDataLayout();
  return static_cast<unsigned>(
      layout.getTypeSizeInBits(&llvm_ty).getFixedValue());
}

[[nodiscard]] bool Context::getIsSret(const rq::Symbol &symbol) {
  return this->getDepth(symbol) > this->getDefaultIntegerDepth();
}

void Context::logErrorInvalidUtf8Codeunit(llvm::SMLoc location, char c) {
  this->logMessage(location, rq::LogType::ERROR,
                   llvm::Twine("invalid utf-8 codeunit \"") +
                       rq::getUtf8Name(c) + "\"",
                   {}, {});
}

void Context::logErrorInvalidUtf8Continuation(llvm::SMLoc start,
                                              llvm::SMLoc cur, char c) {
  this->logMessage(cur, rq::LogType::ERROR,
                   llvm::Twine("invalid utf-8 continuation codeunit \"") +
                       rq::getUtf8Name(c) + "\"",
                   {llvm::SMRange(start, cur)}, {});
}

void Context::logErrorIncompleteUtf8Sequence(llvm::SMLoc start,
                                             llvm::SMLoc end) {
  this->logMessage(end, rq::LogType::ERROR,
                   "incomplete utf-8 sequence before end of file",
                   {llvm::SMRange(start, end)}, {});
}

void Context::logWarningOriginalSourceUnavailable(llvm::StringRef buffer,
                                                  llvm::Twine reason) {
  this->logMessage(llvm::SMLoc::getFromPointer(buffer.data()),
                   rq::LogType::WARN,
                   reason + "; using intermediate source path instead", {}, {});
}

void Context::logErrorSourceFileNoRqExtension(llvm::StringRef path) {
  this->logMessage(
      llvm::Twine(
          "error: source file must have a .rq, .drq, or .grq extension\n") +
      llvm::Twine("\tpath: ") + path);
}

void Context::logErrorFailedToCanonicalizePath(llvm::StringRef path,
                                               const std::error_code &ec) {
  this->logMessage(
      llvm::Twine("error: failed to canonicalize source file path\n") +
      llvm::Twine("\tpath: ") + path + llvm::Twine("\n\treason: ") +
      ec.message());
}

void Context::logErrorFailedToLoadSourceFileBuffer(llvm::StringRef path,
                                                   const std::error_code &ec) {
  this->logMessage(
      llvm::Twine("error: failed to load source file buffer\n\tpath: ") + path +
      llvm::Twine("\n\treason:") + ec.message());
}

void Context::logErrorImportFileNotFound(const rq::Expression &expression,
                                         llvm::StringRef import_string) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::NOTE,
                   llvm::Twine("error: could not locate import file \"") +
                       import_string + "\" in any import directory\n",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorFailedToCanonicializeImportPath(
    const rq::Expression &expression, const std::error_code &ec) {
  this->logMessage(
      expression.getLlvmSourceBegin(), rq::LogType::NOTE,
      llvm::Twine("error: failed to canonicalize import file path\n") +
          llvm::Twine("\treason:") + ec.message(),
      {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorFailedToLoadImportFileBuffer(
    const rq::Expression &expression, const std::error_code &ec) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::NOTE,
                   llvm::Twine("error: failed to load import file buffer\n") +
                       llvm::Twine("\treason:") + ec.message(),
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorFailedToFindLlvmTarget(llvm::StringRef target_triple,
                                             llvm::StringRef error) {
  this->logMessage(
      llvm::Twine("error: failed to find llvm target.\n\ttriple: ") +
      target_triple + llvm::Twine("\n\terror: ") + error);
}

void Context::logErrorFailedToOpenOutputFile(llvm::StringRef path,
                                             const std::error_code &ec) {
  this->logMessage(
      llvm::Twine("error: failed to open output file for writing\n") +
      llvm::Twine("\tpath: ") + path + llvm::Twine("\n\treason: ") +
      ec.message() + "\n");
}

void Context::logErrorFailedToOpenIntermediateFile(llvm::StringRef path,
                                                   const std::error_code &ec) {
  this->logMessage(
      llvm::Twine("error: failed to open intermediate file for writing\n") +
      llvm::Twine("\tpath: ") + path + llvm::Twine("\n\treason: ") +
      ec.message() + "\n");
}

void Context::logErrorFailedToAddPassesToEmitFile(llvm::StringRef path) {
  this->logMessage(
      llvm::Twine("error: failed to add passes to emit file\n\tpath: ") + path);
}

void Context::logErrorUnexpectedEof(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "unexpected eof", {}, {});
}

void Context::logErrorFoundErrorToken(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("found ") + token.getDescription(),
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorLiteralTooLong(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "literal text exceeds 65535 bytes",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorUnexpectedToken(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("found unexpected ") + token.getDescription(),
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedIdentifierLiteral(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "expected identifier literal", {token.getLlvmSourceRange()},
                   {});
}

void Context::logErrorNotKeyword(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(token.getSourceText()) + " is not keyword",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorKeywordNotAllowedInFile(const rq::Token &token,
                                              rq::Keyword keyword) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getName(keyword)) +
                       " is not allowed in this kind of source file",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorInternalUseOnlyKeyword(const rq::Token &token,
                                             rq::Keyword keyword) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getName(keyword)) +
                       " is for internal use only",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorUnmatchedRightToken(const rq::Token &left_token,
                                          const rq::Token &right_token) {
  this->logMessage(right_token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(right_token.getDescription()) +
                       " does not match previous left grouping token",
                   {right_token.getLlvmSourceRange()}, {});
  this->logMessage(left_token.getLlvmSourceBegin(), rq::LogType::NOTE,
                   llvm::Twine("previous left grouping token is ") +
                       left_token.getDescription(),
                   {left_token.getLlvmSourceRange()}, {});
}

void Context::logErrorSoloRightToken(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(token.getDescription()) +
                       " does not follow a left grouping token",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorUnterminatedStringLiteral(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "unterminated string literal", {token.getLlvmSourceRange()},
                   {});
}

void Context::logErrorUnmatchedLeftToken(const rq::Token &token) {
  this->logMessage(token.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(token.getDescription()) + " has no match",
                   {token.getLlvmSourceRange()}, {});
}

void Context::logErrorMustHaveParameterMark(rq::Situation situation,
                                            const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getDescription(situation)) + " " +
                       expression.getName() + " must have parameter mark",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorIsFirst(const rq::Expression &mark) {
  this->logMessage(mark.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(mark.getName()) + " is first",
                   {mark.getLlvmSourceRange()}, {});
}

void Context::logErrorIsLast(const rq::Expression &mark) {
  this->logMessage(mark.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(mark.getName()) + " is last",
                   {mark.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedCommaSeparator(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceEnd(), rq::LogType::ERROR,
                   "expected comma separator after expression",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedSeparatorOrRightBracket(const rq::Token &token) {
  this->logMessage(
      token.getLlvmSourceBegin(), rq::LogType::ERROR,
      "expected separator or right bracket after statement or expression",
      {token.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedSemicolonSeparator(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceEnd(), rq::LogType::ERROR,
                   "expected semicolon separator after statement",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorExpressionShouldNeverOccur(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(expression.getName()) +
                       " expression should never occur.",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorDuplicateParameterMark(const rq::Expression &mark) {
  this->logMessage(mark.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("duplicate ") + mark.getName(),
                   {mark.getLlvmSourceRange()}, {});
}

void Context::logErrorDuplicateModifier(const rq::Expression &modifier) {
  this->logMessage(modifier.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("duplicate ") + modifier.getName(),
                   {modifier.getLlvmSourceRange()}, {});
}

void Context::logErrorNonpositionalBeginAfterPositionalEnd(
    const rq::Expression &named_begin) {
  this->logMessage(named_begin.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "nonpositional begin after positional end",
                   {named_begin.getLlvmSourceRange()}, {});
}

void Context::logErrorNonpositionalBeginAfterLockedBegin(
    const rq::Expression &named_begin) {
  this->logMessage(named_begin.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "nonpositional begin after locked begin",
                   {named_begin.getLlvmSourceRange()}, {});
}

void Context::logErrorPositionalEndAfterLockedBegin(
    const rq::Expression &named_begin) {
  this->logMessage(named_begin.getLlvmSourceBegin(), rq::LogType::ERROR,
                   "positional end after locked begin",
                   {named_begin.getLlvmSourceRange()}, {});
}

void Context::logErrorNotExactBranchCount(rq::Situation situation,
                                          const rq::Expression &expression,
                                          unsigned count) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getDescription(situation)) + " " +
                       expression.getName() + " must have exactly " +
                       llvm::Twine(count) + " branches",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorNotAtLeastBranchCount(rq::Situation situation,
                                            const rq::Expression &expression,
                                            unsigned count) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getDescription(situation)) + " " +
                       expression.getName() + " must have at least " +
                       llvm::Twine(count) + " branches",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorTooManyBranchCount(rq::Situation situation,
                                         const rq::Expression &expression,
                                         unsigned max_count) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(rq::getDescription(situation)) + " " +
                       expression.getName() + " must not have more than " +
                       llvm::Twine(max_count) + " branches",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorUnexpectedNextBranch(const rq::Expression &next) {
  this->logMessage(next.getLlvmSourceBegin(), rq::LogType::ERROR,
                   next.getName() + " is unexpected after previous branch",
                   {next.getLlvmSourceRange()}, {});
}

void Context::logErrorInvalidBranchSituation(rq::Situation situation,
                                             const rq::Expression &branch) {
  this->logMessage(branch.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine(branch.getName()) + " can not be " +
                       rq::getDescription(situation),
                   {branch.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedTagBranch(const rq::Expression &expresison) {
  this->logMessage(expresison.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expresison.getName() + " is missing comma terminated branch",
                   {expresison.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedTagExpression(const rq::Expression &expresison) {
  this->logMessage(expresison.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expresison.getName() + " is missing comma terminator",
                   {expresison.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedStatementExpression(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is missing semicolon terminator",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedChainExpression(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " has terminator",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorUnexpectedTagExpressionInChain(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is a tag expression in a chain",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorExpectedStartingChainlinkExpression(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() +
                       " is not starting chainlink expression",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorInvalidModifier(const rq::Expression &unascribed,
                                      const rq::Expression &instantiation_ex,
                                      rq::ModifierKind modifier) {
  this->logMessage(instantiation_ex.getLlvmSourceBegin(), rq::LogType::ERROR,
                   rq::getName(modifier) +
                       " is is not a valid modifier for expression " +
                       unascribed.getName(),
                   {instantiation_ex.getLlvmSourceRange()}, {});
}

void Context::logErrorFailedToAscribeExpression(
    const rq::Expression &unascribed, const rq::Expression &modifier) {
  this->logMessage(modifier.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("failed to ascribe ") + modifier.getName() +
                       " to " + unascribed.getName(),
                   {modifier.getLlvmSourceRange()}, {});
}

void Context::logErrorNotSymbol(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is not symbol",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorNotLabel(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is not label",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorNotInTop(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " must be in top",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorUnableToEvaluateName(const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is not evaluatable name",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorUnableToEvaluateUtf8Cstr(
    const rq::Expression &expression) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   expression.getName() + " is not evaluatable utf8 cstr",
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorFailedToImportModule(const rq::Expression &expression,
                                           llvm::StringRef path) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("failed to import ") + path,
                   {expression.getLlvmSourceRange()}, {});
}

void Context::logErrorNumeric(const rq::Expression &expression,
                              rq::NumericResultCode code) {
  this->logMessage(expression.getLlvmSourceBegin(), rq::LogType::ERROR,
                   llvm::Twine("error parsing numeric literal: ") +
                       rq::getDescription(code),
                   {expression.getLlvmSourceRange()}, {});
}

[[nodiscard]] const llvm::fltSemantics &
Context::getLlvmFltSemantics(rq::SymbolKind kind) {
  // TODO pick best float type for platform with platform float types
  using K = rq::SymbolKind;
  switch (kind) {
  case K::HALF_TYPE:
    return llvm::APFloat::IEEEhalf();
  case K::SINGLE_TYPE:
    return llvm::APFloat::IEEEsingle();
  case K::DOUBLE_TYPE:
    return llvm::APFloat::IEEEdouble();
  case K::QUADRUPLE_TYPE:
    return llvm::APFloat::IEEEquad();
  case K::BINARY16_TYPE:
    return llvm::APFloat::IEEEhalf();
  case K::BINARY32_TYPE:
    return llvm::APFloat::IEEEsingle();
  case K::BINARY64_TYPE:
    return llvm::APFloat::IEEEdouble();
  case K::BINARY128_TYPE:
    return llvm::APFloat::IEEEquad();
  case K::BFLOAT16_TYPE:
    return llvm::APFloat::BFloat();
  default:
    break;
  }
  RQ_UNREACHABLE();
}

rq::Expression &Context::acquireExpression() {
  if (this->_free_expression_ptr == nullptr) {
    rq::Expression &new_expression = this->allocateValue<rq::Expression>();
    return new_expression;
  }
  rq::Expression &unused_expression =
      rq::dereferencePtr(this->_free_expression_ptr);
  this->_free_expression_ptr =
      static_cast<rq::Expression *>(unused_expression._branch_ptr);
  unused_expression._branch_ptr = nullptr;
  return unused_expression;
}

void Context::discardExpressionForest(rq::Expression *first_ptr) {
  // must not use subrange because discarding as we go.
  while (first_ptr != nullptr) {
    rq::Expression &expression = rq::dereferencePtr(first_ptr);
    first_ptr = expression.popNextPtr();
    if (expression.getHasBranch()) {
      this->discardExpressionForest(expression.popBranchPtr());
    }
    this->discardExpression(expression);
  }
}

rq::Expression &Context::copyExpression(const rq::Expression &expression) {
  rq::Expression &new_expression = this->acquireExpression();
  new_expression.setKeyword(expression.getKeyword());
  new_expression.setFuseFlags(expression.getFuseFlags());
  new_expression.setIsGenerated();
  new_expression._source_ptr = expression._source_ptr;
  new_expression._source_text_length = expression._source_text_length;
  if (expression.getKeyword() == rq::Keyword::TEMPORARY_LITERAL) {
    new_expression.setTemporaryIndex(expression.getTemporaryI());
  } else if (expression.getIsLiteral()) {
    new_expression._branch_ptr = expression._branch_ptr;
    new_expression._literal_branch_text_length =
        expression._literal_branch_text_length;
  } else if (expression.getHasBranch()) {
    rq::ForestFactory branches;
    for (const rq::Expression &branch : expression.getBranchSubrange()) {
      rq::Expression &new_branch = this->copyExpression(branch);
      branches.appendTree(new_branch);
    }
    new_expression.setBranch(branches.getFirstPtr());
  }
  return new_expression;
}

} // namespace rq
