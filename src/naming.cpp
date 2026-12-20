#include <rq/entity.hpp>
#include <rq/generate.hpp>
#include <rq/utility.hpp>

namespace rq {

[[nodiscard]] rq::Name Generator::nameSymbol(const rq::Expression &identifier) {
  if (identifier.getKeyword() == rq::Keyword::AS_IDENTIFIER_OF) {
    RQ_TODO_IMPLEMENTATION();
  }
  RQ_ASSERT(identifier.getKeyword() == rq::Keyword::IDENTIFIER_LITERAL,
            "not identifier literal");)
  return rq::Name(identifier.getLiteralText());
}

} // namespace rq
