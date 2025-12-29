#include "ir/stemmer.hpp"
#include "ir/utf8.hpp"
#include <vector>
#include <algorithm>

namespace ir {

Stemmer::Stemmer(StemmerConfig cfg) : cfg_(cfg) {}

static bool looks_cyrillic_utf8(const std::string& s) {
  size_t i = 0;
  Utf8Rune r{};
  while (utf8_next(s, i, r)) {
    if (is_cyrillic(r.cp)) return true;
  }
  return false;
}

static std::vector<char32_t> to_u32(const std::string& s) {
  std::vector<char32_t> out;
  out.reserve(s.size());
  size_t i = 0;
  Utf8Rune r{};
  while (utf8_next(s, i, r)) out.push_back(r.cp);
  return out;
}

static std::string from_u32(const std::vector<char32_t>& v) {
  std::string out;
  out.reserve(v.size() * 2);
  for (auto c : v) utf8_append(out, c);
  return out;
}

static bool ends_with_u32(const std::vector<char32_t>& w, const std::vector<char32_t>& suf) {
  if (suf.size() > w.size()) return false;
  size_t off = w.size() - suf.size();
  for (size_t i = 0; i < suf.size(); ++i) {
    if (w[off + i] != suf[i]) return false;
  }
  return true;
}

static void strip_suffix_ru(std::vector<char32_t>& w) {
  static const char32_t* sufs[] = {
    U"иями", U"ями", U"ами", U"ого", U"ему", U"ыми", U"ими", U"ее", U"ие", U"ые", U"ое", U"ая", U"яя",
    U"ий", U"ый", U"ой", U"ев", U"ов", U"ам", U"ям", U"ом", U"ем", U"ах", U"ях", U"у", U"ю", U"а", U"я", U"ы", U"и"
  };
  std::vector<std::vector<char32_t>> suffixes;
  suffixes.reserve(sizeof(sufs)/sizeof(sufs[0]));
  for (auto p : sufs) {
    std::vector<char32_t> s;
    for (const char32_t* q = p; *q; ++q) s.push_back(*q);
    suffixes.push_back(std::move(s));
  }
  // find longest match
  size_t best = 0;
  size_t best_len = 0;
  for (size_t i = 0; i < suffixes.size(); ++i) {
    auto& s = suffixes[i];
    if (s.size() >= 1 && s.size() <= w.size() && ends_with_u32(w, s)) {
      if (s.size() > best_len) {
        best_len = s.size();
        best = i;
      }
    }
  }
  if (best_len > 0 && w.size() > best_len + 2) { // keep minimal length
    w.resize(w.size() - best_len);
  }
}

static std::string stem_en_simple(std::string s) {
  auto ends_with = [&](const std::string& suf)->bool {
    return s.size() >= suf.size() && s.compare(s.size()-suf.size(), suf.size(), suf) == 0;
  };
  auto strip = [&](const std::string& suf) {
    s.resize(s.size() - suf.size());
  };

  if (s.size() <= 3) return s;

  if (ends_with("sses")) { strip("es"); } // classes -> class
  else if (ends_with("ies")) { strip("ies"); s += "y"; } // parties -> party
  else if (ends_with("s") && !ends_with("ss")) { strip("s"); }

  // -ing, -ed
  if (ends_with("ing") && s.size() > 5) strip("ing");
  else if (ends_with("ed") && s.size() > 4) strip("ed");

  // adverbs
  if (ends_with("ly") && s.size() > 4) strip("ly");

  // trailing 'e'
  if (ends_with("e") && s.size() > 3) strip("e");

  return s;
}

std::string Stemmer::stem(const std::string& token) const {
  if (!cfg_.enabled) return token;

  LangHint lang = cfg_.lang;
  if (lang == LangHint::Auto) {
    lang = looks_cyrillic_utf8(token) ? LangHint::Russian : LangHint::English;
  }

  if (lang == LangHint::English) {
    return stem_en_simple(token);
  }

  auto w = to_u32(token);
  for (auto& c : w) c = to_lower_basic(c);
  strip_suffix_ru(w);
  return from_u32(w);
}

} 
