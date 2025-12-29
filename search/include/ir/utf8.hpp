#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ir {

struct Utf8Rune {
  char32_t cp{};
  uint32_t byte_len{};
};

bool utf8_next(std::string_view s, size_t& i, Utf8Rune& out);
void utf8_append(std::string& dst, char32_t cp);

inline bool is_ascii_digit(char32_t c) { return c >= U'0' && c <= U'9'; }
inline bool is_ascii_alpha(char32_t c) { return (c >= U'A' && c <= U'Z') || (c >= U'a' && c <= U'z'); }

bool is_cyrillic(char32_t c);
bool is_letter_or_digit(char32_t c);
char32_t to_lower_basic(char32_t c);

}
