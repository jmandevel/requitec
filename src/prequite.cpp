#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/pre-value.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

namespace rq {

void Generator::enterScope(rq::SymbolTable &scope) {
  std::ignore = scope;
  RQ_TODO_IMPLEMENTATION();
}

void Generator::leaveScope(rq::SymbolTable &scope) {
  std::ignore = scope;
  RQ_TODO_IMPLEMENTATION();
}

void Generator::destroyPreValue(rq::PreMultiHandle handle,
                                rq::QualifiedType &type) {
  std::ignore = handle;
  std::ignore = type;
  RQ_TODO_IMPLEMENTATION();
}

} // namespace rq
