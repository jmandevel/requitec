#pragma once

#include <rq/utility.hpp>

#include <llvm/ADT/APFloat.h>

namespace rq {

enum class FloatSemantics { BINARY16, BINARY32, BINARY64, BINARY128, BFLOAT16 };

inline const llvm::fltSemantics &
getLlvmFloatSemantics(rq::FloatSemantics semantics) {
  using FS = rq::FloatSemantics;
  switch (semantics) {
  case FS::BINARY16:
    return llvm::APFloat::IEEEhalf();
  case FS::BINARY32:
    return llvm::APFloat::IEEEsingle();
  case FS::BINARY64:
    return llvm::APFloat::IEEEdouble();
  case FS::BINARY128:
    return llvm::APFloat::IEEEquad();
  case FS::BFLOAT16:
    return llvm::APFloat::BFloat();
  }
  RQ_UNREACHABLE();
}

} // namespace rq
