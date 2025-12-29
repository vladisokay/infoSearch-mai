#include "ir/index.hpp"
#include "ir/html_strip.hpp"
#include <algorithm>

namespace ir {

InvertedIndex::InvertedIndex() : terms_(2048) {}

void InvertedIndex::clear() {
  docs_.clear();
  all_doc_ids_.clear();
  terms_.reserve(2048);
}

void InvertedIndex::_reserve_for_load(uint32_t doc_count, uint32_t approx_term_count) {
  clear();
  docs_.reserve(doc_count);
  all_doc_ids_.reserve(doc_count);
  terms_.reserve(static_cast<size_t>(approx_term_count) * 2 + 16);
}

void InvertedIndex::_push_loaded_doc(DocMeta&& doc) {
  all_doc_ids_.push_back(doc.doc_id);
  docs_.push_back(std::move(doc));
}

TermEntry* InvertedIndex::_get_or_insert_loaded_term(const std::string& token) {
  return terms_.get_or_insert(token);
}

void InvertedIndex::_finalize_after_load() {
  std::sort(all_doc_ids_.begin(), all_doc_ids_.end());
}

void InvertedIndex::build(const std::vector<RawDocument>& docs,
                          const Tokenizer& tokenizer,
                          const Stemmer& stemmer,
                          TokenizeStats& out_tok_stats,
                          uint64_t& out_input_bytes) {
  clear();

  docs_.reserve(docs.size());
  all_doc_ids_.reserve(docs.size());

  std::vector<std::string> tokens;
  tokens.reserve(4096);

  out_tok_stats = {};
  out_input_bytes = 0;

  for (uint32_t doc_id = 0; doc_id < docs.size(); ++doc_id) {
    const auto& d = docs[doc_id];

    DocMeta m;
    m.doc_id = doc_id;
    m.url = d.url;
    m.source = d.source;
    m.crawl_date = d.crawl_date;
    m.title = html_extract_title(d.raw_html);
    docs_.push_back(std::move(m));
    all_doc_ids_.push_back(doc_id);

    out_input_bytes += static_cast<uint64_t>(d.raw_html.size());

    std::string text = html_to_text(d.raw_html);
    TokenizeStats local{};
    tokenizer.tokenize(text, tokens, &local);
    out_tok_stats.token_count += local.token_count;
    out_tok_stats.total_token_len += local.total_token_len;

    for (auto& t : tokens) {
      std::string st = stemmer.stem(t);
      if (st.empty()) continue;
      TermEntry* te = terms_.get_or_insert(st);
      te->total_count += 1;
      te->postings.push_back(doc_id);
    }
  }

  terms_.for_each([&](const std::string&, TermEntry& te) {
    auto& p = te.postings;
    if (p.empty()) return;
    std::sort(p.begin(), p.end());
    p.erase(std::unique(p.begin(), p.end()), p.end());
  });

  std::sort(all_doc_ids_.begin(), all_doc_ids_.end());
}

const TermEntry* InvertedIndex::term(const std::string& token) const {
  return terms_.find(token);
}

}
