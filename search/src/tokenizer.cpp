#include "ir/tokenizer.hpp"
#include "ir/utf8.hpp"

namespace ir {

Tokenizer::Tokenizer(TokenizerConfig cfg) : cfg_(cfg) {}

void Tokenizer::tokenize(std::string_view s, std::vector<std::string>& out, TokenizeStats* stats) const {
  out.clear();

  std::string cur;
  cur.reserve(64);

  auto flush = [&]() {
    if (!cur.empty()) {
      out.push_back(cur);
      if (stats) {
        stats->token_count += 1;
        size_t i = 0;
        Utf8Rune r{};
        uint64_t cplen = 0;
        while (utf8_next(cur, i, r)) cplen++;
        stats->total_token_len += cplen;
      }
      cur.clear();
    }
  };

  bool prev_is_alnum = false;
  bool prev_was_delim = true;

  size_t i = 0;
  Utf8Rune r{};
  char32_t prev_cp = 0;

  auto peek_next_is_alnum = [&](size_t pos_after_current)->bool {
    size_t j = pos_after_current;
    Utf8Rune r2{};
    if (!utf8_next(s, j, r2)) return false;
    char32_t c = r2.cp;
    if (cfg_.to_lower) c = to_lower_basic(c);
    if (!cfg_.keep_numbers && is_ascii_digit(c)) return false;
    return is_letter_or_digit(c);
  };

  while (i < s.size()) {
    size_t before = i;
    if (!utf8_next(s, i, r)) break;
    char32_t c = r.cp;
    if (cfg_.to_lower) c = to_lower_basic(c);

    bool is_num = is_ascii_digit(c);
    bool is_alnum = is_letter_or_digit(c) && (cfg_.keep_numbers || !is_num);

    bool is_hyphen = (c == U'-' || c == 0x2010 || c == 0x2011 || c == 0x2012 || c == 0x2013 || c == 0x2212);
    bool is_apos = (c == U'\'' || c == 0x2019);

    if (is_alnum) {
      utf8_append(cur, c);
      prev_is_alnum = true;
      prev_was_delim = false;
      prev_cp = c;
      continue;
    }

    if (!cur.empty() && prev_is_alnum) {
      if (cfg_.allow_hyphen_inside && is_hyphen && peek_next_is_alnum(i)) {
        utf8_append(cur, U'-');
        prev_is_alnum = false;
        prev_was_delim = false;
        prev_cp = U'-';
        continue;
      }
      if (cfg_.allow_apostrophe_inside && is_apos && peek_next_is_alnum(i)) {
        utf8_append(cur, U'\'');
        prev_is_alnum = false;
        prev_was_delim = false;
        prev_cp = U'\'';
        continue;
      }
    }

    flush();
    prev_is_alnum = false;
    prev_was_delim = true;
    prev_cp = c;
    (void)before;
  }

  flush();
}

} 
