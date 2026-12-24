#include <rq/context.hpp>
#include <rq/generate.hpp>
#include <rq/symbols.hpp>
#include <rq/utility.hpp>

namespace rq {

[[nodiscard]] bool Generator::evaluateStore(rq::SymbolTable &host,
                                            rq::Expression &expression,
                                            rq::QualifiedType &qtype,
                                            rq::MultiHandleValue dest) {}

[[nodiscard]] bool Generator::evaluateReduce(rq::SymbolTable &host,
                                             rq::Expression &expression,
                                             rq::QualifiedType &qtype) {}

[[nodiscard]] rq::QualifiedType *
Generator::evaluateQtype(rq::SymbolTable &host, rq::Expression &expression) {
  rq::QualifiedType &qtype = this->getContext().acquireRandomSymbolQtype();
  if (!this->evaluateReduce(host, expression)) {
  }
}

} // namespace rq
