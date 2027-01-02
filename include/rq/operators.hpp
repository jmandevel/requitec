#pragma once

#include <rq/entity.hpp>
#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>

#include <tuple>

namespace rq {

[[nodiscard]] inline bool applyIntegerMath(rq::Keyword op, llvm::APInt &lhs,
                                           const llvm::APInt &rhs,
                                           bool is_signed) {
  using K = rq::Keyword;
  RQ_ASSERT(lhs.getBitWidth() == rhs.getBitWidth(),
            "integer operands must have the same bit width");
  bool overflow = false;
  switch (op) {
  case K::ADD:
    if (is_signed) {
      lhs = lhs.sadd_ov(rhs, overflow);
    } else {
      lhs = lhs.uadd_ov(rhs, overflow);
    }
    break;
  case K::SUBTRACT:
    if (is_signed) {
      lhs = lhs.ssub_ov(rhs, overflow);
    } else {
      lhs = lhs.usub_ov(rhs, overflow);
    }
    break;
  case K::MULTIPLY:
    if (is_signed) {
      lhs = lhs.smul_ov(rhs, overflow);
    } else {
      lhs = lhs.umul_ov(rhs, overflow);
    }
    break;
  case K::DIVIDE:
    if (rhs.isZero()) {
      RQ_UNHANDLED_ERROR("integer division by zero");
    }
    if (is_signed) {
      lhs = lhs.sdiv_ov(rhs, overflow);
    } else {
      lhs = lhs.udiv(rhs);
    }
    break;
  case K::MODULUS:
    if (rhs.isZero()) {
      RQ_UNHANDLED_ERROR("integer modulus by zero");
    }
    if (!is_signed) {
      lhs = lhs.urem(rhs);
    } else if (rhs.isAllOnes()) {
      lhs = llvm::APInt(lhs.getBitWidth(), 0);
    } else {
      lhs = lhs.srem(rhs);
    }
    break;
  case K::WRAPPING_ADD:
    lhs += rhs;
    break;
  case K::WRAPPING_SUBTRACT:
    lhs -= rhs;
    break;
  case K::WRAPPING_MULTIPLY:
    lhs *= rhs;
    break;
  case K::SATURATING_ADD:
    if (is_signed) {
      lhs = lhs.sadd_sat(rhs);
    } else {
      lhs = lhs.uadd_sat(rhs);
    }
    break;
  case K::SATURATING_SUBTRACT:
    if (is_signed) {
      lhs = lhs.ssub_sat(rhs);
    } else {
      lhs = lhs.usub_sat(rhs);
    }
    break;
  case K::SATURATING_MULTIPLY:
    if (is_signed) {
      lhs = lhs.smul_sat(rhs);
    } else {
      lhs = lhs.umul_sat(rhs);
    }
    break;
  case K::BITWISE_OR:
    lhs |= rhs;
    break;
  case K::BITWISE_AND:
    lhs &= rhs;
    break;
  case K::BITWISE_XOR:
    lhs ^= rhs;
    break;
  default:
    RQ_UNREACHABLE();
  }
  if (overflow) {
    return false;
  }
  return true;
}

[[nodiscard]] inline bool applyFloatMath(rq::Keyword op, llvm::APFloat &lhs,
                                         const llvm::APFloat &rhs) {
  using K = rq::Keyword;
  constexpr llvm::APFloat::roundingMode rounding =
      llvm::APFloat::rmNearestTiesToEven;
  RQ_ASSERT(&lhs.getSemantics() == &rhs.getSemantics(),
            "floating-point operands must have the same semantics");
  switch (op) {
  case K::ADD:
    std::ignore = lhs.add(rhs, rounding);
    break;
  case K::SUBTRACT:
    std::ignore = lhs.subtract(rhs, rounding);
    break;
  case K::MULTIPLY:
    std::ignore = lhs.multiply(rhs, rounding);
    break;
  case K::DIVIDE:
    std::ignore = lhs.divide(rhs, rounding);
    break;
  case K::MODULUS:
    std::ignore = lhs.mod(rhs);
    break;
  default:
    return false;
  }
  return true;
}

} // namespace rq
