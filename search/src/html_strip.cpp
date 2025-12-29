#include "ir/html_strip.hpp"
#include <cctype>

namespace ir {

static inline bool istarts_with(std::string_view s, size_t pos, std::string_view pat) {
  if (pos + pat.size() > s.size()) return false;
  for (size_t i = 0; i < pat.size(); ++i) {
    char a = s[pos + i];
    char b = pat[i];
    if (a >= 'A' && a <= 'Z') a = char(a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z') b = char(b - 'A' + 'a');
    if (a != b) return false;
  }
  return true;
}

static inline void append_entity(std::string& out, std::string_view ent) {
  if (ent == "nbsp") out.push_back(' ');
  else if (ent == "amp") out.push_back('&');
  else if (ent == "lt") out.push_back('<');
  else if (ent == "gt") out.push_back('>');
  else if (ent == "quot") out.push_back('"');
  else if (ent == "apos") out.push_back('\'');
  else {
    out.push_back(' ');
  }
}

std::string html_extract_title(std::string_view html) {
  auto lower_find = [&](std::string_view needle)->size_t {
    for (size_t i = 0; i + needle.size() <= html.size(); ++i) {
      if (istarts_with(html, i, needle)) return i;
    }
    return std::string_view::npos;
  };

  size_t s = lower_find("<title");
  if (s == std::string_view::npos) return "";
  // find '>'
  size_t gt = html.find('>', s);
  if (gt == std::string_view::npos) return "";
  size_t e = lower_find("</title>");
  if (e == std::string_view::npos || e <= gt) return "";
  std::string_view inner = html.substr(gt + 1, e - (gt + 1));
  // strip spaces
  std::string t;
  t.reserve(inner.size());
  bool ws = false;
  for (char ch : inner) {
    if (std::isspace(static_cast<unsigned char>(ch))) { ws = true; continue; }
    if (ws && !t.empty()) t.push_back(' ');
    ws = false;
    t.push_back(ch);
  }
  return t;
}

std::string html_to_text(std::string_view html) {
  std::string out;
  out.reserve(html.size() / 2);

  bool in_tag = false;
  bool in_script = false;
  bool in_style = false;

  std::string tagbuf;
  tagbuf.reserve(64);

  auto commit_space = [&]() {
    if (!out.empty() && out.back() != ' ') out.push_back(' ');
  };

  for (size_t i = 0; i < html.size(); ++i) {
    char c = html[i];

    if (!in_tag) {
      if (c == '<') {
        in_tag = true;
        tagbuf.clear();
        continue;
      }
      if (in_script || in_style) continue;

      if (c == '&') {
        size_t sem = html.find(';', i + 1);
        if (sem != std::string_view::npos && sem - i <= 12) {
          std::string_view ent = html.substr(i + 1, sem - (i + 1));
          append_entity(out, ent);
          i = sem;
          continue;
        }
      }

      unsigned char uc = static_cast<unsigned char>(c);
      if (std::isspace(uc)) {
        commit_space();
      } else {
        out.push_back(c);
      }
    } else {
      // inside tag, collect lowercased name characters until whitespace or '>' or '/'
      if (c == '>') {
        in_tag = false;
        if (tagbuf == "script") in_script = true;
        else if (tagbuf == "/script") in_script = false;
        else if (tagbuf == "style") in_style = true;
        else if (tagbuf == "/style") in_style = false;
        if (!in_script && !in_style) {
          if (tagbuf == "br" || tagbuf == "p" || tagbuf == "/p" || tagbuf == "div" || tagbuf == "/div" ||
              tagbuf == "li" || tagbuf == "/li" || tagbuf == "h1" || tagbuf == "/h1" || tagbuf == "h2" || tagbuf == "/h2") {
            commit_space();
          }
        }
        continue;
      }

      if (tagbuf.size() < 32) {
        if (c == '/' && tagbuf.empty()) { tagbuf.push_back('/'); continue; }
        if (std::isalnum(static_cast<unsigned char>(c)) || c=='/') {
          char lc = c;
          if (lc >= 'A' && lc <= 'Z') lc = char(lc - 'A' + 'a');
          tagbuf.push_back(lc);
        } else if (!tagbuf.empty()) {
        }
      }
    }
  }

  // trim spaces
  while (!out.empty() && out.back() == ' ') out.pop_back();
  if (!out.empty() && out.front() == ' ') {
    size_t j = 0;
    while (j < out.size() && out[j] == ' ') j++;
    out.erase(0, j);
  }
  return out;
}

}
