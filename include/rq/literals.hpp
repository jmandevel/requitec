#pragma once

#include <rq/codeunits.hpp>
#include <rq/symbols.hpp>

#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APInt.h>
#include <llvm/ADT/APSInt.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/ConvertUTF.h>
#include <llvm/Support/Error.h>

#include <algorithm>
#include <charconv>
#include <concepts>
#include <string>
#include <system_error>
#include <utility>

namespace rq {

enum class NumericResultCode : unsigned {
  OK,
  ERROR_EMPTY,
  ERROR_INVALID_DIGIT,
  ERROR_NO_DIGITS,
  ERROR_NO_DIGITS_IN_BASE,
  ERROR_ZERO_BASE,
  ERROR_TERM_TOO_BIG,
  ERROR_BASE_TOO_BIG,
  ERROR_MULTIPLE_DECIMAL_POINT,
  ERROR_INTEGER_WITH_DECIMAL_POINT,
  ERROR_FLOAT_WITH_BASE,
  ERROR_BASE_TOO_SMALL
};

[[nodiscard]] constexpr inline llvm::StringRef
getDescription(rq::NumericResultCode result) {
  using namespace rq;
  using NR = NumericResultCode;
  switch (result) {
  case NR::OK:
    return "no error occured";
  case NR::ERROR_EMPTY:
    return "numeric literal has no codeunits";
  case NR::ERROR_INVALID_DIGIT:
    return "invalid digit in numeric literal";
  case NR::ERROR_NO_DIGITS:
    return "numeric literal has no digits";
  case NR::ERROR_NO_DIGITS_IN_BASE:
    return "numeric literal has base with no digits";
  case NR::ERROR_ZERO_BASE:
    return "numeric literal has a base of 0";
  case NR::ERROR_TERM_TOO_BIG:
    return "numeric literal Value is too big";
  case NR::ERROR_BASE_TOO_BIG:
    return "numeric literal base is too big";
  case NR::ERROR_BASE_TOO_SMALL:
    return "numeric literal base must be at least 2";
  case NR::ERROR_MULTIPLE_DECIMAL_POINT:
    return "numeric literal has multiple decimal points";
  case NR::ERROR_INTEGER_WITH_DECIMAL_POINT:
    return "integer literal has decimal point";
  case NR::ERROR_FLOAT_WITH_BASE:
    return "floating point numeric literal has base";
  }
  return "unkown error";
}

static constexpr unsigned MAX_BASE = 64;

static constexpr unsigned MIN_UPPER_BASE = 36;

enum class StringResultCode : unsigned {
  OK,
  ERROR_MISSING_OPENING_QUOTE,
  ERROR_UNTERMINATED,
  ERROR_TRAILING_TEXT,
  ERROR_INVALID_ESCAPE,
  ERROR_INVALID_UTF8,
  ERROR_GLYPH_CODEPOINT_COUNT
};

[[nodiscard]] constexpr inline llvm::StringRef
getDescription(rq::StringResultCode result) {
  using SR = rq::StringResultCode;
  switch (result) {
  case SR::OK:
    return "no error occurred";
  case SR::ERROR_MISSING_OPENING_QUOTE:
    return "string literal has no opening quote";
  case SR::ERROR_UNTERMINATED:
    return "string literal is unterminated";
  case SR::ERROR_TRAILING_TEXT:
    return "string literal has trailing text";
  case SR::ERROR_INVALID_ESCAPE:
    return "string literal has an invalid escape";
  case SR::ERROR_INVALID_UTF8:
    return "string literal contains invalid UTF-8";
  case SR::ERROR_GLYPH_CODEPOINT_COUNT:
    return "glyph literal must contain exactly one Unicode scalar value";
  }
  RQ_UNREACHABLE();
}

inline void appendHexEscape(unsigned char value, std::string &in_out_literal) {
  constexpr char digits[] = "0123456789ABCDEF";
  in_out_literal += '\\';
  in_out_literal += digits[(value >> 4) & 0x0F];
  in_out_literal += digits[value & 0x0F];
  in_out_literal += '\\';
}

[[nodiscard]] inline rq::StringResultCode
parseQuotedLiteral(llvm::StringRef text, char quote, std::string &out_value) {
  if (text.empty() || text.front() != quote) {
    return rq::StringResultCode::ERROR_MISSING_OPENING_QUOTE;
  }
  text = text.drop_front();
  std::string result;
  bool has_non_ascii_escape = false;
  while (!text.empty()) {
    char c = text.front();
    text = text.drop_front();
    if (c == quote) {
      if (!text.empty()) {
        return rq::StringResultCode::ERROR_TRAILING_TEXT;
      }
      if (has_non_ascii_escape) {
        const auto *cursor =
            reinterpret_cast<const llvm::UTF8 *>(result.data());
        if (!llvm::isLegalUTF8String(&cursor, cursor + result.size())) {
          return rq::StringResultCode::ERROR_INVALID_UTF8;
        }
      }
      out_value = std::move(result);
      return rq::StringResultCode::OK;
    }
    if (c != '\\') {
      result += c;
      continue;
    }
    if (text.empty()) {
      return rq::StringResultCode::ERROR_UNTERMINATED;
    }
    c = text.front();
    text = text.drop_front();
    switch (c) {
    case '\\':
      result += '\\';
      break;
    case '"':
      result += '"';
      break;
    case '\'':
      if (quote != '\'') {
        return rq::StringResultCode::ERROR_INVALID_ESCAPE;
      }
      result += '\'';
      break;
    case 'a':
      result += '\a';
      break;
    case 'b':
      result += '\b';
      break;
    case 'n':
      result += '\n';
      break;
    case 't':
      result += '\t';
      break;
    case 'v':
      result += '\v';
      break;
    case 'f':
      result += '\f';
      break;
    case 'r':
      result += '\r';
      break;
    case 'e':
      result += '\x1b';
      break;
    default: {
      if (text.size() < 2 || text[1] != '\\') {
        return rq::StringResultCode::ERROR_INVALID_ESCAPE;
      }
      unsigned value = 0;
      char digits[] = {c, text[0]};
      if (llvm::StringRef(digits, 2).getAsInteger(16, value)) {
        return rq::StringResultCode::ERROR_INVALID_ESCAPE;
      }
      has_non_ascii_escape |= value >= 0x80;
      result += static_cast<char>(value);
      text = text.drop_front(2);
      break;
    }
    }
  }
  return rq::StringResultCode::ERROR_UNTERMINATED;
}

[[nodiscard]] inline rq::StringResultCode
parseStringLiteral(llvm::StringRef text, std::string &out_value) {
  return rq::parseQuotedLiteral(text, '"', out_value);
}

[[nodiscard]] inline rq::StringResultCode
parseGlyphLiteral(llvm::StringRef text, char32_t &out_value) {
  using SR = rq::StringResultCode;
  std::string bytes;
  const SR code = rq::parseQuotedLiteral(text, '\'', bytes);
  if (code != SR::OK) {
    return code;
  }
  if (bytes.empty()) {
    return SR::ERROR_GLYPH_CODEPOINT_COUNT;
  }

  const auto *source = reinterpret_cast<const llvm::UTF8 *>(bytes.data());
  const auto *source_end = source + bytes.size();
  llvm::UTF32 scalar = 0;
  llvm::UTF32 *target = &scalar;
  const llvm::ConversionResult conversion = llvm::ConvertUTF8toUTF32(
      &source, source_end, &target, &scalar + 1, llvm::strictConversion);
  if (conversion == llvm::targetExhausted) {
    return SR::ERROR_GLYPH_CODEPOINT_COUNT;
  }
  if (conversion != llvm::conversionOK) {
    return SR::ERROR_INVALID_UTF8;
  }
  out_value = static_cast<char32_t>(scalar);
  return SR::OK;
}

inline std::string emitStringLiteral(llvm::StringRef text) {
  std::string out_literal = "\"";
  for (llvm::StringRef::size_type index = 0; index < text.size(); ++index) {
    const unsigned char value = static_cast<unsigned char>(text[index]);
    if (value >= 0x80) {
      llvm::StringRef::size_type length = 0;
      if (value >= 0xC2 && value <= 0xDF) {
        length = 2;
      } else if (value >= 0xE0 && value <= 0xEF) {
        length = 3;
      } else if (value >= 0xF0 && value <= 0xF4) {
        length = 4;
      }
      bool valid_utf8 = length != 0 && index + length <= text.size();
      if (valid_utf8) {
        for (llvm::StringRef::size_type continuation = 1; continuation < length;
             ++continuation) {
          const unsigned char continuation_byte =
              static_cast<unsigned char>(text[index + continuation]);
          if ((continuation_byte & 0xC0) != 0x80) {
            valid_utf8 = false;
            break;
          }
        }
      }
      if (valid_utf8 &&
          ((value == 0xE0 &&
            static_cast<unsigned char>(text[index + 1]) < 0xA0) ||
           (value == 0xED &&
            static_cast<unsigned char>(text[index + 1]) >= 0xA0) ||
           (value == 0xF0 &&
            static_cast<unsigned char>(text[index + 1]) < 0x90) ||
           (value == 0xF4 &&
            static_cast<unsigned char>(text[index + 1]) >= 0x90))) {
        valid_utf8 = false;
      }
      if (valid_utf8) {
        out_literal.append(text.begin() + index, text.begin() + index + length);
        index += length - 1;
        continue;
      }
    }
    switch (value) {
    case 0x07:
      out_literal += "\\a";
      break;
    case 0x08:
      out_literal += "\\b";
      break;
    case 0x09:
      out_literal += "\\t";
      break;
    case 0x0B:
      out_literal += "\\v";
      break;
    case 0x0C:
      out_literal += "\\f";
      break;
    case 0x0D:
      out_literal += "\\r";
      break;
    case 0x1B:
      out_literal += "\\e";
      break;
    case '\\':
      out_literal += "\\\\";
      break;
    case '"':
      out_literal += "\\\"";
      break;
    default:
      if (value < 0x20 || value > 0x7E) {
        rq::appendHexEscape(value, out_literal);
      } else {
        out_literal += text[index];
      }
      break;
    }
  }
  out_literal += '\"';
  return out_literal;
}

[[nodiscard]] inline rq::NumericResultCode
cleanFloatText(llvm::StringRef text, llvm::SmallString<16> &out_clean) {
  bool found_decimal = false;
  for (const char c : text) {
    switch (c) {
    case '.':
      if (found_decimal) {
        return rq::NumericResultCode::ERROR_MULTIPLE_DECIMAL_POINT;
      }
      found_decimal = true;
      out_clean += c;
      break;
    case '_':
      break;
    case '0':
      [[fallthrough]];
    case '1':
      [[fallthrough]];
    case '2':
      [[fallthrough]];
    case '3':
      [[fallthrough]];
    case '4':
      [[fallthrough]];
    case '5':
      [[fallthrough]];
    case '6':
      [[fallthrough]];
    case '7':
      [[fallthrough]];
    case '8':
      [[fallthrough]];
    case '9':
      out_clean += c;
      break;
    default:
      return rq::NumericResultCode::ERROR_INVALID_DIGIT;
    }
  }
  return rq::NumericResultCode::OK;
}

template <typename NumericParam>
[[nodiscard]] inline rq::NumericResultCode
getNumericValue(llvm::StringRef text, NumericParam &ost_term) {
  using Numeric = NumericParam;
  static_assert(!std::same_as<Numeric, llvm::APInt>,
                "pass in llvm::APSInt instead of llvm::APInt");
  text = text.trim();
  if (text.empty()) {
    return rq::NumericResultCode::ERROR_EMPTY;
  }
  if constexpr (std::integral<Numeric>) {
    using Unsigned = std::make_unsigned_t<Numeric>;
    const Unsigned unsigned_max = std::numeric_limits<Unsigned>::max();
    Unsigned base = 10;
    Unsigned max_before_multiply = unsigned_max / base;
    bool explicit_base = false;
    bool digit_found = false;
    Unsigned unsigned_term = 0;
    for (const char c : text) {
      if (!explicit_base && c == 'x') {
        base = unsigned_term;
        unsigned_term = 0;
        if (base == 0) {
          return rq::NumericResultCode::ERROR_ZERO_BASE;
        } else if (base == 1) {
          return rq::NumericResultCode::ERROR_BASE_TOO_SMALL;
        } else if (base > rq::MAX_BASE) {
          return rq::NumericResultCode::ERROR_BASE_TOO_BIG;
        }
        max_before_multiply = unsigned_max / base;
        explicit_base = true;
        digit_found = false;
      } else if (c == '.') {
        return rq::NumericResultCode::ERROR_INTEGER_WITH_DECIMAL_POINT;
      } else if (c == '_') {
        continue;
      } else {
        char lower_c = c;
        if (base < rq::MIN_UPPER_BASE) {
          lower_c = rq::getLowercaseLetter(c);
        }
        const Unsigned digit_base_multiplier =
            rq::getDigitBaseMultiplier(lower_c);
        if (digit_base_multiplier >= base) {
          return rq::NumericResultCode::ERROR_INVALID_DIGIT;
        }
        if (unsigned_term > max_before_multiply) {
          return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
        }
        unsigned_term *= base;
        if (unsigned_term > unsigned_max - digit_base_multiplier) {
          return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
        }
        unsigned_term += digit_base_multiplier;
        digit_found = true;
      }
    }
    if (!digit_found) {
      return rq::NumericResultCode::ERROR_NO_DIGITS;
    }
    if constexpr (std::signed_integral<Numeric>) {
      if (!explicit_base) {
        const Unsigned signed_max =
            static_cast<Unsigned>(std::numeric_limits<Numeric>::max());
        if (unsigned_term > signed_max) {
          return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
        }
      }
    }
    ost_term = std::bit_cast<Numeric>(unsigned_term);
    return rq::NumericResultCode::OK;
  } else if constexpr (std::same_as<Numeric, llvm::APSInt>) {
    const unsigned bit_depth = ost_term.getBitWidth();
    const unsigned working_bit_depth = std::max(bit_depth, 7u);
    llvm::APInt max_base = llvm::APInt(working_bit_depth, rq::MAX_BASE);
    llvm::APInt min_upper_base =
        llvm::APInt(working_bit_depth, rq::MIN_UPPER_BASE);
    const llvm::APInt unsigned_max =
        llvm::APInt::getMaxValue(bit_depth).zext(working_bit_depth);
    llvm::APInt base = llvm::APInt(working_bit_depth, 10);
    llvm::APInt max_before_multiply = unsigned_max.udiv(base);
    bool explicit_base = false;
    bool digit_found = false;
    llvm::APInt unsigned_term = llvm::APInt(working_bit_depth, 0);
    for (const char c : text) {
      if (!explicit_base && c == 'x') {
        base = unsigned_term;
        unsigned_term = 0;
        if (base == 0) {
          return rq::NumericResultCode::ERROR_ZERO_BASE;
        } else if (base == 1) {
          return rq::NumericResultCode::ERROR_BASE_TOO_SMALL;
        } else if (base.ugt(max_base)) {
          return rq::NumericResultCode::ERROR_BASE_TOO_BIG;
        }
        max_before_multiply = unsigned_max.udiv(base);
        explicit_base = true;
        digit_found = false;
      } else if (c == '.') {
        return rq::NumericResultCode::ERROR_INTEGER_WITH_DECIMAL_POINT;
      } else if (c == '_') {
        continue;
      } else {
        char lower_c = c;
        if (base.ult(min_upper_base)) {
          lower_c = rq::getLowercaseLetter(c);
        }
        const llvm::APInt digit_base_multiplier =
            llvm::APInt(working_bit_depth, rq::getDigitBaseMultiplier(lower_c));
        if (digit_base_multiplier.uge(base)) {
          return rq::NumericResultCode::ERROR_INVALID_DIGIT;
        }
        if (unsigned_term.ugt(max_before_multiply)) {
          return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
        }
        unsigned_term *= base;
        if (digit_base_multiplier.ugt(unsigned_max) ||
            unsigned_term.ugt(unsigned_max - digit_base_multiplier)) {
          return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
        }
        unsigned_term += digit_base_multiplier;
        digit_found = true;
      }
    }
    if (!digit_found) {
      return rq::NumericResultCode::ERROR_NO_DIGITS;
    }
    if (ost_term.isSigned() && !explicit_base) {
      const llvm::APInt signed_max =
          llvm::APInt::getSignedMaxValue(bit_depth).zext(working_bit_depth);
      if (unsigned_term.ugt(signed_max)) {
        return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
      }
    }
    ost_term = unsigned_term.trunc(bit_depth);
    return rq::NumericResultCode::OK;
  } else if constexpr (std::floating_point<Numeric>) {
    llvm::SmallString<16> clean_text;
    const rq::NumericResultCode code = rq::cleanFloatText(text, clean_text);
    if (code != rq::NumericResultCode::OK) {
      return code;
    }
    if (clean_text.empty() || clean_text == ".") {
      return rq::NumericResultCode::ERROR_NO_DIGITS;
    }
    Numeric term{};
    const auto result = std::from_chars(clean_text.begin(), clean_text.end(),
                                        term, std::chars_format::fixed);
    if (result.ec == std::errc::result_out_of_range) {
      return rq::NumericResultCode::ERROR_TERM_TOO_BIG;
    }
    if (result.ec != std::errc{} || result.ptr != clean_text.end()) {
      return rq::NumericResultCode::ERROR_INVALID_DIGIT;
    }
    ost_term = term;
    return rq::NumericResultCode::OK;
  } else {
    static_assert(false, "type not supported");
  }
  RQ_UNREACHABLE();
}

struct FloatParseResult final {
  rq::NumericResultCode code;
  llvm::APFloat float_;
};

[[nodiscard]] inline rq::FloatParseResult
parseFloatLiteral(llvm::StringRef text,
                  const llvm::fltSemantics &llvm_semantics) {
  llvm::SmallString<16> buffer;
  rq::NumericResultCode code = rq::cleanFloatText(text, buffer);
  if (code != rq::NumericResultCode::OK) {
    return {code, llvm::APFloat(llvm_semantics)};
  }
  llvm::APFloat float_(llvm_semantics);
  if (buffer.empty() || buffer == ".") {
    return {rq::NumericResultCode::ERROR_NO_DIGITS, std::move(float_)};
  }
  llvm::Expected<llvm::APFloat::opStatus> status =
      float_.convertFromString(buffer, llvm::APFloat::rmNearestTiesToEven);
  if (!status) {
    llvm::consumeError(status.takeError());
    return {rq::NumericResultCode::ERROR_INVALID_DIGIT, std::move(float_)};
  }
  if ((*status & llvm::APFloat::opOverflow) != 0) {
    return {rq::NumericResultCode::ERROR_TERM_TOO_BIG, std::move(float_)};
  }
  return {rq::NumericResultCode::OK, std::move(float_)};
}

} // namespace rq
