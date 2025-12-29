#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "ir/index.hpp"
#include "ir/tokenizer.hpp"
#include "ir/stemmer.hpp"

namespace ir {

struct SearchHit {
  uint32_t doc_id = 0;
};

struct BooleanSearchConfig {
  bool use_stemming_for_query = true;
};

class BooleanSearcher {
public:
  BooleanSearcher(const InvertedIndex* index,
                  const Tokenizer* tokenizer,
                  const Stemmer* stemmer,
                  BooleanSearchConfig cfg = {});

  // Returns docIDs satisfying boolean query
  std::vector<uint32_t> search(const std::string& query_utf8) const;

private:
  enum class TokType { TERM, OP, LPAREN, RPAREN };
  enum class Op { NOT, AND, OR };

  struct QT {
    TokType type;
    std::string text; 
    Op op;
  };

  std::vector<QT> lex_query(const std::string& q) const;
  std::vector<QT> to_rpn(const std::vector<QT>& in) const;

  std::vector<uint32_t> eval_rpn(const std::vector<QT>& rpn) const;

  static int precedence(Op op);
  static bool is_right_assoc(Op op);
  static std::vector<uint32_t> op_and(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b);
  static std::vector<uint32_t> op_or(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b);
  std::vector<uint32_t> op_not(const std::vector<uint32_t>& a) const;

private:
  const InvertedIndex* index_;
  const Tokenizer* tokenizer_;
  const Stemmer* stemmer_;
  BooleanSearchConfig cfg_;
};

}
