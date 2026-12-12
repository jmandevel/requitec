#include <rq/expressions.hpp>
#include <rq/forest-factory.hpp>

namespace rq {

void ForestFactory::appendTree(rq::Expression &branch) {
  [[unlikely]] if (!this->getHasExpression()) {
    this->setExpression(branch);
    this->setLast(branch);
    return;
  }
  rq::Expression &last = this->getLast();
  last.setNext(branch);
  this->setLast(branch);
}

} // namespace rq
