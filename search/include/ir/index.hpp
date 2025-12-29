#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "ir/hash_table.hpp"
#include "ir/tokenizer.hpp"
#include "ir/stemmer.hpp"

namespace ir {

struct RawDocument {
  std::string url;
  std::string source;
  int64_t crawl_date = 0;
  std::string raw_html;
};

struct DocMeta {
  uint32_t doc_id = 0;
  std::string url;
  std::string source;
  int64_t crawl_date = 0;
  std::string title;
};

struct TermEntry {
  uint32_t total_count = 0;           // total occurrences in corpus
  std::vector<uint32_t> postings;     // docIDs (unique, sorted after finalize)
};

class InvertedIndex {
public:
  InvertedIndex();

  void build(const std::vector<RawDocument>& docs,
             const Tokenizer& tokenizer,
             const Stemmer& stemmer,
             TokenizeStats& out_tok_stats,
             uint64_t& out_input_bytes);

  // Query term postings (returns pointer or nullptr)
  const TermEntry* term(const std::string& token) const;

  const std::vector<DocMeta>& docs() const { return docs_; }
  const std::vector<uint32_t>& all_doc_ids() const { return all_doc_ids_; }

  // Iterate terms
  template <typename Fn>
  void for_each_term(Fn&& fn) const { terms_.for_each(std::forward<Fn>(fn)); }

  size_t term_count() const { return terms_.size(); }

  // Persistence
  void clear();

  void _reserve_for_load(uint32_t doc_count, uint32_t approx_term_count);
  void _push_loaded_doc(DocMeta&& doc);
  TermEntry* _get_or_insert_loaded_term(const std::string& token);
  void _finalize_after_load();

private:
  std::vector<DocMeta> docs_;
  std::vector<uint32_t> all_doc_ids_;
  StringHashTable<TermEntry> terms_;
};

} 
