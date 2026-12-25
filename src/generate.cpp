#include <rq/context.hpp>
#include <rq/generate.hpp>

namespace rq {

bool Generator::generateSourceModule() {
  rq::Module &module = this->getContext().getSourceModule();
  return this->surveyModule(module);
}

} // namespace rq
