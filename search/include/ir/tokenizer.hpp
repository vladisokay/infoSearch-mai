#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ir {

struct TokenizeStats {
  uint64_t token_count = 0;
  uint64_t total_token_len = 0; 
};

struct TokenizerConfig {
  bool keep_numbers = true;
  bool allow_hyphen_inside = true;
  bool allow_apostrophe_inside = true;
  bool to_lower = true;
};

class Tokenizer {
public:
  explicit Tokenizer(TokenizerConfig cfg = {});
  void tokenize(std::string_view utf8_text, std::vector<std::string>& out_tokens, TokenizeStats* stats) const;
private:
  TokenizerConfig cfg_;
};

} 
