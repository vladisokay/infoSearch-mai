#pragma once
#include <string>

namespace ir {

enum class LangHint {
  Auto,
  English,
  Russian
};

struct StemmerConfig {
  bool enabled = true;
  LangHint lang = LangHint::Auto;
};

class Stemmer {
public:
  explicit Stemmer(StemmerConfig cfg = {});
  std::string stem(const std::string& token) const;
private:
  StemmerConfig cfg_;
};

}
