#include "ir/boolean_query.hpp"
#include <cctype>
#include <algorithm>

namespace ir {

BooleanSearcher::BooleanSearcher(const InvertedIndex* index,
                                 const Tokenizer* tokenizer,
                                 const Stemmer* stemmer,
                                 BooleanSearchConfig cfg)
  : index_(index), tokenizer_(tokenizer), stemmer_(stemmer), cfg_(cfg) {}

static inline std::string upper_ascii(std::string s) {
  for (auto& c : s) if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
  return s;
}

std::vector<BooleanSearcher::QT> BooleanSearcher::lex_query(const std::string& q) const {
  std::vector<QT> out;
  out.reserve(q.size() / 2);

  auto push_term = [&](const std::string& t) {
    if (t.empty()) return;
    QT tok;
    tok.type = TokType::TERM;
    tok.text = t;
    out.push_back(std::move(tok));
  };

  std::string buf;
  buf.reserve(64);

  auto flush_buf_as_term = [&]() {
    if (buf.empty()) return;
    std::string up = upper_ascii(buf);
    if (up == "AND" || up == "OR" || up == "NOT") {
      QT t;
      t.type = TokType::OP;
      t.op = (up == "AND") ? Op::AND : (up == "OR") ? Op::OR : Op::NOT;
      out.push_back(t);
    } else {
      std::vector<std::string> tokens;
      TokenizeStats st{};
      tokenizer_->tokenize(buf, tokens, &st);
      for (auto& w : tokens) {
        if (cfg_.use_stemming_for_query) w = stemmer_->stem(w);
        if (!w.empty()) push_term(w);
      }
    }
    buf.clear();
  };

  for (size_t i = 0; i < q.size(); ++i) {
    char c = q[i];
    if (c == '(') {
      flush_buf_as_term();
      out.push_back(QT{TokType::LPAREN, "", Op::AND});
    } else if (c == ')') {
      flush_buf_as_term();
      out.push_back(QT{TokType::RPAREN, "", Op::AND});
    } else if (std::isspace(static_cast<unsigned char>(c))) {
      flush_buf_as_term();
    } else {
      buf.push_back(c);
    }
  }
  flush_buf_as_term();
  return out;
}

int BooleanSearcher::precedence(Op op) {
  switch (op) {
    case Op::NOT: return 3;
    case Op::AND: return 2;
    case Op::OR:  return 1;
  }
  return 0;
}

bool BooleanSearcher::is_right_assoc(Op op) {
  return op == Op::NOT;
}

std::vector<BooleanSearcher::QT> BooleanSearcher::to_rpn(const std::vector<QT>& in) const {

  std::vector<QT> out;
  out.reserve(in.size());
  std::vector<QT> ops;
  ops.reserve(in.size());

  for (const auto& t : in) {
    if (t.type == TokType::TERM) {
      out.push_back(t);
    } else if (t.type == TokType::OP) {
      while (!ops.empty() && ops.back().type == TokType::OP) {
        Op top = ops.back().op;
        int p1 = precedence(t.op);
        int p2 = precedence(top);
        if ((!is_right_assoc(t.op) && p1 <= p2) || (is_right_assoc(t.op) && p1 < p2)) {
          out.push_back(ops.back());
          ops.pop_back();
        } else break;
      }
      ops.push_back(t);
    } else if (t.type == TokType::LPAREN) {
      ops.push_back(t);
    } else if (t.type == TokType::RPAREN) {
      while (!ops.empty() && ops.back().type != TokType::LPAREN) {
        out.push_back(ops.back());
        ops.pop_back();
      }
      if (!ops.empty() && ops.back().type == TokType::LPAREN) ops.pop_back();
    }
  }

  while (!ops.empty()) {
    if (ops.back().type != TokType::LPAREN && ops.back().type != TokType::RPAREN)
      out.push_back(ops.back());
    ops.pop_back();
  }

  return out;
}

static inline const std::vector<uint32_t>* postings_or_empty(const InvertedIndex* idx, const std::string& term) {
  const TermEntry* te = idx->term(term);
  static const std::vector<uint32_t> empty{};
  return te ? &te->postings : &empty;
}

std::vector<uint32_t> BooleanSearcher::op_and(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
  std::vector<uint32_t> out;
  out.reserve(std::min(a.size(), b.size()));
  size_t i = 0, j = 0;
  while (i < a.size() && j < b.size()) {
    if (a[i] == b[j]) { out.push_back(a[i]); ++i; ++j; }
    else if (a[i] < b[j]) ++i;
    else ++j;
  }
  return out;
}

std::vector<uint32_t> BooleanSearcher::op_or(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
  std::vector<uint32_t> out;
  out.reserve(a.size() + b.size());
  size_t i = 0, j = 0;
  while (i < a.size() || j < b.size()) {
    if (j >= b.size() || (i < a.size() && a[i] < b[j])) out.push_back(a[i++]);
    else if (i >= a.size() || (j < b.size() && b[j] < a[i])) out.push_back(b[j++]);
    else { out.push_back(a[i]); ++i; ++j; }
  }
  return out;
}

std::vector<uint32_t> BooleanSearcher::op_not(const std::vector<uint32_t>& a) const {
  const auto& all = index_->all_doc_ids();
  std::vector<uint32_t> out;
  out.reserve(all.size() - std::min(all.size(), a.size()));
  size_t i = 0, j = 0;
  while (i < all.size()) {
    if (j >= a.size() || all[i] < a[j]) { out.push_back(all[i]); ++i; }
    else if (all[i] == a[j]) { ++i; ++j; }
    else { ++j; }
  }
  return out;
}

std::vector<uint32_t> BooleanSearcher::eval_rpn(const std::vector<QT>& rpn) const {
  std::vector<std::vector<uint32_t>> stack;
  stack.reserve(rpn.size());

  for (const auto& t : rpn) {
    if (t.type == TokType::TERM) {
      const auto* p = postings_or_empty(index_, t.text);
      stack.push_back(*p); // copy
    } else if (t.type == TokType::OP) {
      if (t.op == Op::NOT) {
        if (stack.empty()) { stack.push_back(std::vector<uint32_t>{}); continue; }
        auto a = std::move(stack.back()); stack.pop_back();
        stack.push_back(op_not(a));
      } else {
        if (stack.size() < 2) { stack.clear(); stack.push_back(std::vector<uint32_t>{}); continue; }
        auto b = std::move(stack.back()); stack.pop_back();
        auto a = std::move(stack.back()); stack.pop_back();
        stack.push_back(t.op == Op::AND ? op_and(a,b) : op_or(a,b));
      }
    }
  }

  if (stack.empty()) return {};
  return std::move(stack.back());
}

std::vector<uint32_t> BooleanSearcher::search(const std::string& query_utf8) const {
  auto toks = lex_query(query_utf8);
  auto rpn = to_rpn(toks);
  return eval_rpn(rpn);
}

} 
