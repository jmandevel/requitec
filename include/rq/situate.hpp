#pragma once

#include <rq/expressions.hpp>
#include <rq/utility.hpp>

namespace rq {

struct Context;
struct Module;

struct Situator final {
  using Self = rq::Situator;

  rq::Context *_context_ptr;

  explicit RQ_ALWAYS_INLINE Situator(rq::Context &context)
      : _context_ptr(&context) {}

  [[nodiscard]] RQ_ALWAYS_INLINE rq::Context &getContext() {
    return rq::dereferencePtr(this->_context_ptr);
  }

  [[nodiscard]] bool situateModule(rq::Module &module);

  [[nodiscard]] bool situateTree(rq::Module &module, rq::Situation situation,
                                 rq::Expression &expression);

  [[nodiscard]] bool situateTagBranch(rq::Module &module,
                                      rq::Situation branch_situation,
                                      rq::Expression &branch);

  [[nodiscard]] bool situateStatementBranch(rq::Module &module,
                                            rq::Situation situation,
                                            rq::Expression &branch);

  [[nodiscard]] bool situateChainBranch(rq::Module &module,
                                        rq::Situation situation,
                                        rq::Expression &branch);

  [[nodiscard]] bool situateNullary(rq::Situation situation,
                                    rq::Expression &expression);

  [[nodiscard]] bool situateNullaryOrUnaryTag(rq::Module &module,
                                              rq::Situation situation,
                                              rq::Expression &expression,
                                              rq::Situation branch0_situation);

  [[nodiscard]] bool situateUnaryTag(rq::Module &module,
                                     rq::Situation situation,
                                     rq::Expression &expression,
                                     rq::Situation branch0_situation);

  [[nodiscard]] bool situateUnaryOrBinaryTag(rq::Module &module,
                                             rq::Situation situation,
                                             rq::Expression &expression,
                                             rq::Situation branch0_situation,
                                             rq::Situation branch1_situation);

  [[nodiscard]] bool situateBinaryTag(rq::Module &module,
                                      rq::Situation situation,
                                      rq::Expression &expression,
                                      rq::Situation branch0_situation,
                                      rq::Situation branch1_situation);

  [[nodiscard]] bool situateBinaryOrTernaryTag(rq::Module &module,
                                               rq::Situation situation,
                                               rq::Expression &expression,
                                               rq::Situation branch0_situation,
                                               rq::Situation branch1_situation,
                                               rq::Situation branch2_situation);

  [[nodiscard]] bool situateTernaryTag(rq::Module &module,
                                       rq::Situation situation,
                                       rq::Expression &expression,
                                       rq::Situation branch0_situation,
                                       rq::Situation branch1_situation,
                                       rq::Situation branch2_situation);

  [[nodiscard]] bool situateNaryTag(rq::Module &module, rq::Situation situation,
                                    rq::Expression &expression,
                                    unsigned minimum_branch_count,
                                    rq::Situation branchn_situation);

  [[nodiscard]] bool situateNaryDifferentFirstTag(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Situation branch0_situation,
      rq::Situation branchn_situation);

  [[nodiscard]] bool situateNaryDifferentFirstAndLastTag(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      unsigned minimum_branch_count, rq::Situation branch0_situation,
      rq::Situation branchn_situation, rq::Situation last_situation);

  [[nodiscard]] bool situateNaryDifferentFirstParamterBranches(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      rq::Situation branch0_situation);

  [[nodiscard]] bool situateNaryParameterBranches(rq::Module &module,
                                                  rq::Situation situation,
                                                  rq::Expression &expression);

  [[nodiscard]] bool situateNaryFromFirstParameterBranches(
      rq::Module &module, rq::Situation situation, rq::Expression &expression,
      rq::Expression &first_parameter);

  [[nodiscard]] bool situateStatement(rq::Module &module,
                                      rq::Expression &expression);

  [[nodiscard]] bool
  situateNameStatementTagStatement(rq::Module &module, rq::Situation situation,
                                   rq::Expression &expression);

  [[nodiscard]] bool situateNameStatementTag(rq::Module &module,
                                             rq::Situation situation,
                                             rq::Expression &expression);

  [[nodiscard]] bool situateStatementTagStatement(rq::Module &module,
                                                  rq::Situation situation,
                                                  rq::Expression &expression);

  [[nodiscard]] bool
  situateStatementMultiTagStatement(rq::Module &module, rq::Situation situation,
                                    rq::Expression &expression,
                                    rq::Situation tag_situation);

  [[nodiscard]] bool situateArmStatement(rq::Module &module,
                                         rq::Situation situation,
                                         rq::Expression &expression);

  [[nodiscard]] bool situateForStatement(rq::Module &module,
                                         rq::Situation situation,
                                         rq::Expression &expression);

  [[nodiscard]] bool stiuateNameStatement(rq::Module &module,
                                          rq::Situation situation,
                                          rq::Expression &expression,
                                          rq::Situation name_situation);

  [[nodiscard]] bool situateStatementSequenceBranch(rq::Module &module,
                                                    rq::Expression &branch,
                                                    rq::ChainKind &chain);

  [[nodiscard]] bool
  situateStatementBranchesBeforeTag(rq::Module &module, rq::Expression &first,
                                    rq::Expression *&tag_ptr);

  [[nodiscard]] bool situateStatementBranches(rq::Module &module,
                                              rq::Expression *first_ptr);
};

} // namespace rq
