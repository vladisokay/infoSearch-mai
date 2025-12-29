#include "ir/utf8.hpp"

namespace ir {

bool utf8_next(std::string_view s, size_t& i, Utf8Rune& out) {
  if (i >= s.size()) return false;
  unsigned char c0 = static_cast<unsigned char>(s[i]);

  if (c0 < 0x80) {
    out.cp = c0;
    out.byte_len = 1;
    i += 1;
    return true;
  }

  auto need = [](unsigned char lead)->int {
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 0;
  };

  int n = need(c0);
  if (n == 0 || i + static_cast<size_t>(n) > s.size()) {
    out.cp = 0xFFFD;
    out.byte_len = 1;
    i += 1;
    return true;
  }

  char32_t cp = 0;
  if (n == 2) cp = c0 & 0x1F;
  else if (n == 3) cp = c0 & 0x0F;
  else cp = c0 & 0x07;

  for (int k = 1; k < n; ++k) {
    unsigned char cx = static_cast<unsigned char>(s[i + k]);
    if ((cx & 0xC0) != 0x80) {
      out.cp = 0xFFFD;
      out.byte_len = 1;
      i += 1;
      return true;
    }
    cp = (cp << 6) | (cx & 0x3F);
  }

  out.cp = cp;
  out.byte_len = static_cast<uint32_t>(n);
  i += static_cast<size_t>(n);
  return true;
}

void utf8_append(std::string& dst, char32_t cp) {
  if (cp <= 0x7F) {
    dst.push_back(static_cast<char>(cp));
  } else if (cp <= 0x7FF) {
    dst.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
    dst.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp <= 0xFFFF) {
    dst.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
    dst.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    dst.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    dst.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
    dst.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    dst.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    dst.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

bool is_cyrillic(char32_t c) {
  return (c >= 0x0400 && c <= 0x04FF) || (c >= 0x0500 && c <= 0x052F);
}

bool is_letter_or_digit(char32_t c) {
  if (is_ascii_alpha(c) || is_ascii_digit(c)) return true;
  if (is_cyrillic(c)) return true;
  if (c >= 0x80) {
    return true;
  }
  return false;
}

char32_t to_lower_basic(char32_t c) {
  if (c >= U'A' && c <= U'Z') return c + 32;
  if (c >= 0x0410 && c <= 0x042F) return c + 32;
  if (c == 0x0401) return 0x0451;
  return c;
}

}
