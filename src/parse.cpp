#include <rq/context.hpp>
#include <rq/entity.hpp>
#include <rq/parse.hpp>
#include <rq/tokens.hpp>
#include <rq/utility.hpp>

namespace rq {

void PrecedenceFactory::parseUnary(const rq::Token &token,
                                   rq::Keyword keyword) {
  rq::Expression &expression = this->getContext().acquireExpression();
  expression.setIsLoaded();
  expression.setKeyword(keyword);
  if (!this->trySetOriginalSource(expression)) {
    expression.setSource(token);
  }
  this->appendBranch(expression);
  this->_expression_ptr = &expression;
  this->_last_ptr = nullptr;
}

void PrecedenceFactory::parseAscribe(llvm::StringRef initial_source,
                                     rq::Keyword keyword) {
  if (this->getHasExpression()) {
    rq::Expression &old_expression = this->getExpression();
    if (old_expression.getKeyword() != keyword) {
      rq::Expression &new_expression = this->getContext().acquireExpression();
      new_expression.setIsLoaded();
      new_expression.setKeyword(keyword);
      if (!this->trySetOriginalSource(new_expression)) {
        new_expression.setSource(old_expression);
      }
      this->appendBranch(new_expression);
      if (!this->getHasOuter()) {
        this->_outer_ptr = &new_expression;
      }
      this->_expression_ptr = &new_expression;
      this->_last_ptr = nullptr;
    }
    return;
  }
  rq::Expression &expression = this->getContext().acquireExpression();
  expression.setKeyword(keyword);
  if (this->getHasLast()) {
    rq::Expression &last = this->getLast();
    last.setIsTag();
    if (!this->trySetOriginalSource(expression)) {
      expression.setSource(last);
    }
    expression.setBranch(last);
  } else {
    if (!this->trySetOriginalSource(expression)) {
      if (initial_source.empty()) {
        expression.setSourceAt(initial_source.data());
      } else {
        expression.setSource(initial_source);
      }
    }
  }
  if (!this->getHasOuter()) {
    this->_outer_ptr = &expression;
  }
  this->_expression_ptr = &expression;
}

void PrecedenceFactory::parseBinary(const rq::Token &token,
                                    rq::Keyword keyword) {
  this->appendRecent();
  this->parseOuterBinary(token, keyword);
}

void PrecedenceFactory::parseOuterBinary(const rq::Token &token,
                                         rq::Keyword keyword) {
  rq::Expression &expression = this->getContext().acquireExpression();
  expression.setIsLoaded();
  expression.setKeyword(keyword);
  if (!this->trySetOriginalSource(expression)) {
    if (this->getUsesOriginalSource()) {
      expression.setSource(this->getOuter());
    } else {
      expression.setSource(this->getOuter(), token);
    }
  }
  rq::Expression &outer = this->getOuter();
  outer.setIsTag();
  expression.setBranch(outer);
  this->_expression_ptr = &expression;
  this->_last_ptr = this->_outer_ptr;
  this->_outer_ptr = &expression;
}

void PrecedenceFactory::parseNary(const rq::Token &token, rq::Keyword keyword) {
  if (this->getHasExpression()) {
    rq::Expression &existing_expression = this->getExpression();
    if (existing_expression.getKeyword() == keyword) {
      // the existing expression already has this keyword, so we can keep
      // appending to this one
      this->appendRecent();
      return;
    }
  }
  this->parseBinary(token, keyword);
}

void PrecedenceFactory::parseSequenceBranch(const rq::Token &token,
                                            rq::Keyword keyword,
                                            rq::Expression &rvalue) {
  this->parseNary(token, rq::Keyword::INSTANTIATE_SEQUENCE);
  rq::Expression &step = this->getContext().acquireExpression();
  step.setIsLoaded();
  step.setKeyword(keyword);
  if (!this->trySetOriginalSource(step)) {
    if (this->getUsesOriginalSource()) {
      step.setSource(token);
    } else {
      step.setSource(token, rvalue);
    }
  }
  rvalue.setIsTag();
  step.setBranch(rvalue);
  this->setRecent(step);
}

void PrecedenceFactory::appendBranch(rq::Expression &branch) {
  if (!this->getHasOuter()) {
    this->_outer_ptr = &branch;
  }
  if (this->getHasLast()) {
    this->getLast().setNext(branch);
  }
  if (this->getHasExpression()) {
    rq::Expression &expression = this->getExpression();
    branch.setIsTag();
    if (!this->getHasLast()) {
      expression.setBranch(branch);
    }
    if (!this->getUsesOriginalSource()) {
      expression.extendSourceOver(branch);
    }
  }
  this->_last_ptr = &branch;
}

void PrecedenceFactory::appendAscribed(rq::Expression &subject) {
  using K = rq::Keyword;
  if (!this->getHasExpression() || !this->getHasLast()) {
    this->appendBranch(subject);
    return;
  }
  rq::Expression &expression = this->getExpression();
  const K keyword = expression.getKeyword();
  if (keyword != K::ASCRIBE_MODIFIER && keyword != K::ASCRIBE_QUALIFIER) {
    this->appendBranch(subject);
    return;
  }
  subject.setIsTag();
  subject.setNext(expression.replaceBranchPtr(subject));
  if (!this->getUsesOriginalSource()) {
    expression.extendSourceOver(subject);
  }
}

void PrecedenceFactory::appendNullaryModifier(const rq::Token &token,
                                              rq::Keyword keyword) {
  rq::Expression &expression = this->getContext().acquireExpression();
  expression.setIsLoaded();
  expression.setKeyword(keyword);
  if (!this->trySetOriginalSource(expression)) {
    expression.setSource(token);
  }
  this->appendBranch(expression);
}

void PrecedenceFactory::setRecent(rq::Expression &branch) {
  rq::assignSingleValue(this->_recent_ptr, &branch);
}

void PrecedenceFactory::setOnlyRecent(rq::Expression &branch) {
  this->_outer_ptr = nullptr;
  this->_expression_ptr = nullptr;
  this->_last_ptr = nullptr;
  this->_recent_ptr = &branch;
}

void PrecedenceFactory::appendRecent() {
  this->appendBranch(this->getRecent());
  this->_recent_ptr = nullptr;
}

bool TokenRanger::getIsToken(rq::TokenKind kind) const {
  if (this->getIsDone()) {
    return false;
  }
  const bool is_token = this->getToken().getKind() == kind;
  return is_token;
}

// NOTE:
//  This is (mostly) a recursive descent parser.

rq::Expression *RequiteParser::parseExpressions() {
  rq::ParseBranchesResult result = this->parseBranches(rq::TokenKind::NONE);
  return result.getFirstBranchPtr();
}

rq::Expression &RequiteParser::parseUnexpectedEof() {
  rq::Expression &error = this->getContext().acquireExpression();
  error.setIsLoaded();
  error.setIsInserted();
  error.setKeyword(rq::Keyword::ERROR);
  if (!this->trySetOriginalSource(error)) {
    error.setSourceAt(this->getSourceText().end());
  }
  this->setNotOk();
  this->getContext().logErrorUnexpectedEof(error);
  return error;
}

// MODIFIERS
rq::Expression &RequiteParser::parsePrecedence13() {
  rq::PrecedenceFactory precedence_factory(*this);
  while (!this->getRanger().getIsDone()) {
    rq::Expression &expression = this->parsePrecedence12();
    if (this->getRanger().getIsDone()) {
      precedence_factory.appendAscribed(expression);
      return precedence_factory.getOuter();
    }
    const rq::Token after_token = this->getRanger().getToken();
    if (after_token.getIsInferenceTerminator() ||
        expression.getCanBeChainLink()) {
      precedence_factory.appendAscribed(expression);
      return precedence_factory.getOuter();
    }
    precedence_factory.parseAscribe(expression.getSourceText(),
                                    rq::Keyword::ASCRIBE_MODIFIER);
    precedence_factory.appendBranch(expression);
  }
  precedence_factory.appendAscribed(this->parseUnexpectedEof());
  return precedence_factory.getOuter();
}

// ASSIGNMENTS
rq::Expression &RequiteParser::parsePrecedence12() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence11());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::ASSIGN);
      precedence_factory.setRecent(this->parsePrecedence11());
      continue;
    case rq::TokenKind::WHAT_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::INDETERMINATE_ASSIGN);
      precedence_factory.setRecent(this->parsePrecedence11());
      continue;
    case rq::TokenKind::THICK_ARROW_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token,
                                     rq::Keyword::INSTANTIATE_EXTENSION_TYPE);
      precedence_factory.setRecent(this->parsePrecedence11());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// BINDINGS
rq::Expression &RequiteParser::parsePrecedence11() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence10());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::COLON_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::BINDING);
      precedence_factory.setRecent(this->parsePrecedence10());
      continue;
    case rq::TokenKind::LESS_COLON_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::UPBINDING);
      precedence_factory.setRecent(this->parsePrecedence10());
      continue;
    case rq::TokenKind::DOUBLE_BACKSLASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::RVALUE_LABEL);
      precedence_factory.setRecent(this->parsePrecedence10());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// RANGES
rq::Expression &RequiteParser::parsePrecedence10() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence9());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::DOT_PLUS_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_ADD, this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_DASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_SUBTRACT, this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_STAR_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_MULTIPLY, this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_SLASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_DIVIDE, this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_MODULUS, this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_PLUS_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_WRAPPING_ADD,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_DASH_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_WRAPPING_SUBTRACT,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_STAR_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_WRAPPING_MULTIPLY,
          this->parsePrecedence8());
      continue;
    case rq::TokenKind::DOT_PLUS_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_SATURATING_ADD,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_DASH_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_SATURATING_SUBTRACT,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_STAR_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_STEP_SATURATING_MULTIPLY,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_LESS_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_LESS_EQUAL,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_LESS_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_LESS,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_GREATER_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_GREATER_EQUAL,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_GREATER_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_GREATER,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_DOUBLE_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_EQUAL,
          this->parsePrecedence9());
      continue;
    case rq::TokenKind::DOT_BANG_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseSequenceBranch(
          token, rq::Keyword::SEQUENCE_CONDITION_NOT_EQUAL,
          this->parsePrecedence9());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// NARY LOGICAL
rq::Expression &RequiteParser::parsePrecedence9() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence8());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::DOUBLE_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::LOGICAL_OR);
      precedence_factory.setRecent(this->parsePrecedence8());
      continue;
    case rq::TokenKind::DOUBLE_AMBERSAND_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::LOGICAL_AND);
      precedence_factory.setRecent(this->parsePrecedence8());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// NARY COMPARISON
rq::Expression &RequiteParser::parsePrecedence8() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence7());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::GREATER_OPERATOR: {
      if (this->getRanger().getIsDone(1)) {
        precedence_factory.appendRecent();
        return precedence_factory.getOuter();
      }
      const rq::Token next_token = this->getRanger().getToken(1);
      if (next_token.getIsRightGrouping() ||
          next_token.getKind() == rq::TokenKind::COMMA_SEPARATOR) {
        precedence_factory.appendRecent();
        return precedence_factory.getOuter();
      }
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::GREATER);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    }
    case rq::TokenKind::GREATER_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::GREATER_EQUAL);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    case rq::TokenKind::LESS_OPERATOR: {
      if (this->getRanger().getIsDone(1)) {
        precedence_factory.appendRecent();
        return precedence_factory.getOuter();
      }
      const rq::Token next_token = this->getRanger().getToken(1);
      if (next_token.getIsRightGrouping() ||
          next_token.getKind() == rq::TokenKind::COMMA_SEPARATOR) {
        precedence_factory.appendRecent();
        return precedence_factory.getOuter();
      }
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::LESS);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    }
    case rq::TokenKind::LESS_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::LESS_EQUAL);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    case rq::TokenKind::DOUBLE_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::EQUAL);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    case rq::TokenKind::BANG_EQUAL_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::NOT_EQUAL);
      precedence_factory.setRecent(this->parsePrecedence7());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// NARY ADDITIVE ARITHMETIC
rq::Expression &RequiteParser::parsePrecedence7() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence6());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::PLUS_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::ADD);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::DASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::SUBTRACT);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::PLUS_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::WRAPPING_ADD);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::DASH_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::WRAPPING_SUBTRACT);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::PLUS_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::SATURATING_ADD);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::DASH_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::SATURATING_SUBTRACT);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::PLUS_GREATER_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::INSTANTIATE_JUXT);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    case rq::TokenKind::STAR_GREATER_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::CONCATENATE);
      precedence_factory.setRecent(this->parsePrecedence6());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// NARY MULTIPLICATIVE ARITHMETIC
rq::Expression &RequiteParser::parsePrecedence6() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence5());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::STAR_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::MULTIPLY);
      precedence_factory.setRecent(this->parsePrecedence5());
      continue;
    case rq::TokenKind::SLASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::DIVIDE);
      precedence_factory.setRecent(this->parsePrecedence5());
      continue;
    case rq::TokenKind::PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::MODULUS);
      precedence_factory.setRecent(this->parsePrecedence5());
      continue;
    case rq::TokenKind::STAR_PERCENT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::WRAPPING_MULTIPLY);
      precedence_factory.setRecent(this->parsePrecedence5());
      continue;
    case rq::TokenKind::STAR_PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::SATURATING_MULTIPLY);
      precedence_factory.setRecent(this->parsePrecedence5());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// NARY AND BINARY BITWISE
rq::Expression &RequiteParser::parsePrecedence5() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence4());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::DOUBLE_GREATER_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::BITWISE_SHIFT_RIGHT);
      precedence_factory.setRecent(this->parsePrecedence4());
      continue;
    case rq::TokenKind::DOUBLE_LESS_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::BITWISE_SHIFT_LEFT);
      precedence_factory.setRecent(this->parsePrecedence4());
      continue;
    case rq::TokenKind::PIPE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::BITWISE_OR);
      precedence_factory.setRecent(this->parsePrecedence4());
      continue;
    case rq::TokenKind::AMPERSAND_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::BITWISE_AND);
      precedence_factory.setRecent(this->parsePrecedence4());
      continue;
    case rq::TokenKind::CAROT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::BITWISE_XOR);
      precedence_factory.setRecent(this->parsePrecedence4());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// EARLY UNARY OPERATORS
rq::Expression &RequiteParser::parsePrecedence4() {
  rq::PrecedenceFactory precedence_factory(*this);
  while (!this->getRanger().getIsDone()) {
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::BANG_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseUnary(token, rq::Keyword::LOGICAL_COMPLEMENT);
      continue;
    case rq::TokenKind::DASH_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseUnary(token, rq::Keyword::NEGATE);
      continue;
    case rq::TokenKind::TILDE_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseUnary(token, rq::Keyword::BITWISE_COMPLEMENT);
      continue;
    default:
      precedence_factory.appendBranch(this->parsePrecedence3());
      return precedence_factory.getOuter();
    }
  }
  precedence_factory.appendBranch(this->parseUnexpectedEof());
  return precedence_factory.getOuter();
}

// INFERENCING OPERATORS
rq::Expression &RequiteParser::parsePrecedence3() {
  rq::PrecedenceFactory precedence_factory(*this);
  while (!this->getRanger().getIsDone()) {
    const rq::Token token = this->getRanger().getToken();
    const rq::TokenKind kind = token.getKind();
    if (rq::getIsInferenceTerminator(kind)) {
      rq::Expression &inference = this->getContext().acquireExpression();
      inference.setIsLoaded();
      inference.setIsInserted();
      inference.setIsTag();
      inference.setKeyword(rq::Keyword::INFERENCE);
      if (!this->trySetOriginalSource(inference)) {
        inference.setSourceBefore(token);
      }
      precedence_factory.appendAscribed(inference);
      return precedence_factory.getOuter();
    }
    rq::Expression &expression = this->parsePrecedence2();
    if (expression.getCanBeChainLink()) {
      precedence_factory.appendAscribed(expression);
      return precedence_factory.getOuter();
    }
    if (this->getRanger().getIsDone()) {
      precedence_factory.appendAscribed(expression);
      return precedence_factory.getOuter();
    }
    const rq::Token post_token = this->getRanger().getToken();
    switch (post_token.getKind()) {
    case rq::TokenKind::BACKSLASH_OPERATOR: {
      this->getRanger().incrementToken(1);
      precedence_factory.parseAscribe(post_token.getSourceText(),
                                      rq::Keyword::ASCRIBE_QUALIFIER);
      precedence_factory.appendBranch(expression);
      continue;
    }
    case rq::TokenKind::AT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.appendAscribed(expression);
      precedence_factory.parseOuterBinary(post_token,
                                          rq::Keyword::INSTANTIATE_WRAP);
      continue;
    case rq::TokenKind::DOUBLE_THICK_ARROW_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.appendAscribed(expression);
      precedence_factory.parseOuterBinary(post_token,
                                          rq::Keyword::INSTANTIATE_CONFORMITY);
      continue;
    case rq::TokenKind::DOUBLE_ARROW_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.appendAscribed(expression);
      precedence_factory.parseOuterBinary(post_token,
                                          rq::Keyword::INSTANTIATE_REALIZATION);
      continue;
    default:
      precedence_factory.appendAscribed(expression);
      return precedence_factory.getOuter();
    }
  }
  precedence_factory.appendAscribed(this->parseUnexpectedEof());
  return precedence_factory.getOuter();
}

// MODIFIER AND QUALIFIER ATTACHMENTS
rq::Expression &RequiteParser::parsePrecedence2() {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence1());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::DOUBLE_COLON_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(
          token, rq::Keyword::INSTANTIATE_MODIFIER_ATTACHMENT);
      precedence_factory.setRecent(this->parsePrecedence1());
      continue;
    case rq::TokenKind::DOUBLE_DOT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(
          token, rq::Keyword::INSTANTIATE_QUALIFIER_ATTACHMENT);
      precedence_factory.setRecent(this->parsePrecedence1());
      continue;
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// DOT, ARROW, AND CALL OPERATORS
rq::Expression &RequiteParser::parsePrecedence1(bool extension_target) {
  rq::PrecedenceFactory precedence_factory(*this);
  precedence_factory.setRecent(this->parsePrecedence0());
  while (!this->getRanger().getIsDone()) {
    if (precedence_factory.getRecent().getCanBeChainLink()) {
      break;
    }
    const rq::Token token = this->getRanger().getToken();
    switch (token.getKind()) {
    case rq::TokenKind::ARROW_OPERATOR:
      if (extension_target) {
        break;
      }
      this->getRanger().incrementToken(1);
      precedence_factory.parseBinary(token, rq::Keyword::EXTEND);
      precedence_factory.setRecent(this->parsePrecedence1(true));
      continue;
    case rq::TokenKind::DOT_OPERATOR:
      this->getRanger().incrementToken(1);
      precedence_factory.parseNary(token, rq::Keyword::TRAIN);
      precedence_factory.setRecent(this->parsePrecedence0());
      continue;
    case rq::TokenKind::LEFT_PARENTHESIS_GROUPING: {
      if (extension_target) {
        break;
      }
      this->getRanger().incrementToken(1);
      precedence_factory.appendRecent();
      rq::Expression &callee = precedence_factory.getOuter();
      callee.setIsTag();
      rq::Expression &call = this->getContext().acquireExpression();
      call.setIsLoaded();
      call.setKeyword(rq::Keyword::CALL);
      call.setBranch(callee);
      rq::ParseBranchesResult result =
          this->parseBranches(rq::TokenKind::RIGHT_PARENTHESIS_GROUPING);
      callee.setNext(result.getFirstBranchPtr());
      if (!precedence_factory.trySetOriginalSource(call)) {
        if (this->getUsesOriginalSource()) {
          call.setSource(callee);
        } else {
          call.setSource(callee, result.getLastToken());
        }
      }
      precedence_factory.setOnlyRecent(call);
      continue;
    }
    case rq::TokenKind::LEFT_BRACE_GROUPING: {
      this->getRanger().incrementToken(1);
      precedence_factory.appendRecent();
      rq::Expression &target = precedence_factory.getOuter();
      target.setIsTag();
      rq::Expression &instantiation = this->getContext().acquireExpression();
      instantiation.setIsLoaded();
      instantiation.setKeyword(rq::Keyword::SPECIALIZE);
      instantiation.setBranch(target);
      rq::ParseBranchesResult result =
          this->parseBranches(rq::TokenKind::RIGHT_BRACE_GROUPING);
      target.setNext(result.getFirstBranchPtr());
      if (!precedence_factory.trySetOriginalSource(instantiation)) {
        if (this->getUsesOriginalSource()) {
          instantiation.setSource(target);
        } else {
          instantiation.setSource(target, result.getLastToken());
        }
      }
      precedence_factory.setOnlyRecent(instantiation);
      continue;
    }
    default:
      break;
    }
    break;
  }
  precedence_factory.appendRecent();
  return precedence_factory.getOuter();
}

// BASE NODES
rq::Expression &RequiteParser::parsePrecedence0() {
  if (this->getRanger().getIsDone()) {
    return this->parseUnexpectedEof();
  }
  const rq::Token token = this->getRanger().getToken();
  switch (token.getKind()) {
  case rq::TokenKind::LEFT_BRACKET_GROUPING:
    return this->parseEnclosedBracketExpression();
  case rq::TokenKind::LEFT_PARENTHESIS_GROUPING:
    return this->parseEnclosedParenthesisExpression();
  case rq::TokenKind::LEFT_BRACE_GROUPING:
    return this->parseEnclosedBraceExpression();
  case rq::TokenKind::IDENTIFIER_LITERAL:
    return this->parseLiteralOrMark(rq::Keyword::IDENTIFIER_LITERAL);
  case rq::TokenKind::GLYPH_LITERAL:
    return this->parseLiteralOrMark(rq::Keyword::GLYPH_LITERAL);
  case rq::TokenKind::STRING_LITERAL:
    return this->parseLiteralOrMark(rq::Keyword::STRING_LITERAL);
  case rq::TokenKind::INTEGER_LITERAL:
    return this->parseLiteralOrMark(rq::Keyword::INTEGER_LITERAL);
  case rq::TokenKind::FLOAT_LITERAL:
    return this->parseLiteralOrMark(rq::Keyword::FLOAT_LITERAL);
  default:
    break;
  }
  llvm::SMRange original_range = this->getRanger().getOriginalSourceRange();
  this->getRanger().incrementToken(1);
  this->getContext().logErrorUnexpectedToken(token);
  this->setNotOk();
  rq::Expression &error = this->getContext().acquireExpression();
  error.setIsLoaded();
  error.setKeyword(rq::Keyword::ERROR);
  if (!this->trySetOriginalSource(error, original_range)) {
    error.setSource(token);
  }
  return error;
}

[[nodiscard]] rq::ParseBranchesResult
RequiteParser::parseBranches(rq::TokenKind end) {
  rq::ForestFactory factory;
  const rq::Token first_token = this->getRanger().getToken();
  if (first_token.getKind() == end) {
    if (end != rq::TokenKind::NONE) {
      this->getRanger().incrementToken(1);
    }
    return rq::ParseBranchesResult(nullptr, first_token, false);
  }
  bool parameter_mark_found = false;
  while (true) {
    const rq::Token next_token = this->getRanger().getToken();
    llvm::SMRange original_range = this->getRanger().getOriginalSourceRange();
    RQ_ASSERT(end == rq::TokenKind::NONE ||
                  next_token.getKind() != rq::TokenKind::NONE,
              "unreachable bracket error");
    if (next_token.getKind() == rq::TokenKind::GREATER_OPERATOR) {
      this->getRanger().incrementToken(1);
      parameter_mark_found = true;
      rq::Expression &mark = this->getContext().acquireExpression();
      mark.setIsLoaded();
      if (!this->trySetOriginalSource(mark, original_range)) {
        mark.setSource(next_token);
      }
      mark.setKeyword(rq::Keyword::NONPOSITIONAL_PARAMETERS_BEGIN);
      mark.setIsTag();
      factory.appendTree(mark);
    } else if (next_token.getKind() == rq::TokenKind::PIPE_OPERATOR) {
      this->getRanger().incrementToken(1);
      parameter_mark_found = true;
      rq::Expression &mark = this->getContext().acquireExpression();
      mark.setIsLoaded();
      if (!this->trySetOriginalSource(mark, original_range)) {
        mark.setSource(next_token);
      }
      mark.setKeyword(rq::Keyword::LOCKED_PARAMETERS_BEGIN);
      mark.setIsTag();
      factory.appendTree(mark);
    } else if (next_token.getKind() == end) {
      if (end != rq::TokenKind::NONE) {
        this->getRanger().incrementToken(1);
      }
      return rq::ParseBranchesResult(factory.getFirstPtr(), next_token,
                                     parameter_mark_found);
    }
    rq::Expression &branch = this->parseAscribableExpression();
    const rq::Token after_token = this->getRanger().getToken();
    if (after_token.getKind() == rq::TokenKind::LESS_OPERATOR) {
      this->getRanger().incrementToken(1);
      const rq::Token next_after_token = this->getRanger().getToken();
      if (next_after_token.getKind() == rq::TokenKind::COMMA_SEPARATOR) {
        this->getRanger().incrementToken(1);
      }
      parameter_mark_found = true;
      rq::Expression &mark = this->getContext().acquireExpression();
      mark.setIsLoaded();
      if (!this->trySetOriginalSource(mark, original_range)) {
        mark.setSource(next_token);
      }
      mark.setKeyword(rq::Keyword::POSITIONAL_PARAMETERS_END);
      branch.setIsTag();
      mark.setIsTag();
      factory.appendTree(branch);
      factory.appendTree(mark);
    } else if (after_token.getKind() == end) {
      branch.setIsTag();
      factory.appendTree(branch);
    } else if (after_token.getKind() == rq::TokenKind::COMMA_SEPARATOR) {
      this->getRanger().incrementToken(1);
      branch.setIsTag();
      factory.appendTree(branch);
    } else if (after_token.getKind() == rq::TokenKind::SEMICOLON_SEPARATOR) {
      this->getRanger().incrementToken(1);
      branch.setIsStatement();
      factory.appendTree(branch);
    } else {
      branch.setIsChain();
      factory.appendTree(branch);
    }
  }
  RQ_UNREACHABLE();
}

rq::Keyword RequiteParser::parseKeyword() {
  const rq::Token token = this->getRanger().getToken();
  if (token.getKind() != rq::TokenKind::IDENTIFIER_LITERAL) {
    this->getContext().logErrorExpectedIdentifierLiteral(token);
    this->setNotOk();
    return rq::Keyword::ERROR;
  }
  this->getRanger().incrementToken(1);
  const rq::Keyword keyword =
      this->getContext().getKeyword(token.getSourceText());
  if (keyword == rq::Keyword::NONE) {
    this->getContext().logErrorNotKeyword(token);
    this->setNotOk();
    return rq::Keyword::ERROR;
  }
  bool is_allowed = false;
  switch (this->_file_kind) {
  case rq::RequiteFileKind::NORMATIVE:
    is_allowed = rq::getIsNormative(keyword);
    break;
  case rq::RequiteFileKind::DESCRIPTIVE:
    is_allowed = rq::getIsDescriptive(keyword);
    break;
  case rq::RequiteFileKind::GENERATED:
    is_allowed = rq::getIsGenerated(keyword);
    break;
  }
  if (!is_allowed) {
    this->getContext().logErrorKeywordNotAllowedInFile(token, keyword);
    this->setNotOk();
    return rq::Keyword::ERROR;
  }
  return keyword;
}

rq::Expression &RequiteParser::parseEnclosedBracketExpression() {
  const rq::Token left_token = this->getRanger().getToken();
  llvm::SMRange original_range = this->getRanger().getOriginalSourceRange();
  this->getRanger().incrementToken(1);
  rq::Expression &expression = this->getContext().acquireExpression();
  expression.setIsLoaded();
  const rq::Keyword keyword = this->parseKeyword();
  expression.setKeyword(keyword);
  rq::ParseBranchesResult result =
      this->parseBranches(rq::TokenKind::RIGHT_BRACKET_GROUPING);
  if (!this->trySetOriginalSource(expression, original_range)) {
    if (this->getUsesOriginalSource()) {
      expression.setSource(left_token);
    } else {
      expression.setSource(left_token, result.getLastToken());
    }
  }
  expression.setBranch(result.getFirstBranchPtr());
  return expression;
}

rq::Expression &RequiteParser::parseEnclosedBraceExpression() {
  const rq::Token first_token = this->getRanger().getToken();
  llvm::SMRange original_range = this->getRanger().getOriginalSourceRange();
  rq::Expression &brace = this->getContext().acquireExpression();
  brace.setIsLoaded();
  brace.setKeyword(rq::Keyword::INSTANTIATE_TUPLE);
  this->getRanger().incrementToken(1);
  rq::ParseBranchesResult result =
      this->parseBranches(rq::TokenKind::RIGHT_BRACE_GROUPING);
  if (!this->trySetOriginalSource(brace, original_range)) {
    if (this->getUsesOriginalSource()) {
      brace.setSource(first_token);
    } else {
      brace.setSource(first_token, result.getLastToken());
    }
  }
  brace.setBranch(result.getFirstBranchPtr());
  if (result.getFoundParameterMark() || !brace.getHasBranch()) {
    brace.changeKeyword(rq::Keyword::INSTANTIATE_LAYOUT);
  }
  return brace;
}

rq::Expression &RequiteParser::parseEnclosedParenthesisExpression() {
  const rq::Token first_token = this->getRanger().getToken();
  llvm::SMRange original_range = this->getRanger().getOriginalSourceRange();
  rq::Expression &parenthesis = this->getContext().acquireExpression();
  parenthesis.setIsLoaded();
  parenthesis.setKeyword(rq::Keyword::PARENTHESIS_GROUP);
  this->getRanger().incrementToken(1);
  rq::ParseBranchesResult result =
      this->parseBranches(rq::TokenKind::RIGHT_PARENTHESIS_GROUPING);
  if (!this->trySetOriginalSource(parenthesis, original_range)) {
    if (this->getUsesOriginalSource()) {
      parenthesis.setSource(first_token);
    } else {
      parenthesis.setSource(first_token, result.getLastToken());
    }
  }
  parenthesis.setBranch(result.getFirstBranchPtr());
  if (result.getFoundParameterMark() || !parenthesis.getHasBranch()) {
    parenthesis.changeKeyword(rq::Keyword::INSTANTIATE_SIGNATURE);
    rq::Token next_token = this->getRanger().getToken();
    rq::Expression *return_type_ptr = nullptr;
    if (next_token.getIsInferenceTerminator() &&
        next_token.getKind() != rq::TokenKind::COLON_OPERATOR) {
      rq::Expression &void_ = this->getContext().acquireExpression();
      void_.setIsLoaded();
      void_.setIsInserted();
      void_.setSourceAfter(parenthesis);
      void_.setKeyword(rq::Keyword::INFERENCE);
      return_type_ptr = &void_;
    } else {
      return_type_ptr = &this->parseReturnExpression();
    }
    rq::Expression &return_type = rq::dereferencePtr(return_type_ptr);
    return_type.setIsTag();
    if (parenthesis.getHasBranch()) {
      return_type.setNext(parenthesis.replaceBranch(return_type));
    } else {
      parenthesis.setBranch(return_type);
    }
  }
  return parenthesis;
}

rq::Expression &RequiteParser::parseLiteralOrMark(rq::Keyword keyword) {
  const rq::Token token = this->getRanger().getToken();
  RQ_ASSERT(token.getIsLiteral() || token.getCanBeMark(),
            "token is not literal or mark");
  rq::Expression &identifier = this->getContext().acquireExpression();
  if (token.getIsLiteral() &&
      token.getSourceTextLength() > std::numeric_limits<std::uint16_t>::max()) {
    this->getContext().logErrorLiteralTooLong(token);
    this->setNotOk();
    identifier.setKeyword(rq::Keyword::ERROR);
    identifier.setSource(token);
    this->getRanger().incrementToken(1);
    return identifier;
  }
  identifier.setKeyword(keyword);
  if (!this->trySetOriginalSource(identifier)) {
    identifier.setSource(token);
  }
  if (identifier.getIsTextLiteral()) {
    identifier.setLiteralText(this->getContext(), token.getSourceText());
  }
  this->getRanger().incrementToken(1);
  return identifier;
}

} // namespace rq
