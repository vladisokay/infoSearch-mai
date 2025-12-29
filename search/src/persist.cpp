#include "ir/persist.hpp"
#include <fstream>
#include <cstring>

namespace ir {

static void write_u32(std::ofstream& f, uint32_t v) { f.write(reinterpret_cast<const char*>(&v), sizeof(v)); }
static void write_i64(std::ofstream& f, int64_t v) { f.write(reinterpret_cast<const char*>(&v), sizeof(v)); }
static void write_bytes(std::ofstream& f, const std::string& s) {
  write_u32(f, static_cast<uint32_t>(s.size()));
  if (!s.empty()) f.write(s.data(), s.size());
}

static bool read_u32(std::ifstream& f, uint32_t& v) { return bool(f.read(reinterpret_cast<char*>(&v), sizeof(v))); }
static bool read_i64(std::ifstream& f, int64_t& v) { return bool(f.read(reinterpret_cast<char*>(&v), sizeof(v))); }
static bool read_bytes(std::ifstream& f, std::string& s) {
  uint32_t n = 0;
  if (!read_u32(f, n)) return false;
  s.assign(n, '\0');
  if (n && !f.read(s.data(), n)) return false;
  return true;
}

bool save_index(const InvertedIndex& idx, const std::string& path) {
  std::ofstream f(path, std::ios::binary);
  if (!f) return false;

  const char magic[8] = {'I','R','I','D','X','1','\0','\0'};
  f.write(magic, 8);

  write_u32(f, static_cast<uint32_t>(idx.docs().size()));
  write_u32(f, static_cast<uint32_t>(idx.term_count()));

  for (const auto& d : idx.docs()) {
    write_u32(f, d.doc_id);
    write_bytes(f, d.url);
    write_bytes(f, d.source);
    write_i64(f, d.crawl_date);
    write_bytes(f, d.title);
  }

  idx.for_each_term([&](const std::string& term, const TermEntry& te){
    write_bytes(f, term);
    write_u32(f, te.total_count);
    write_u32(f, static_cast<uint32_t>(te.postings.size()));
    for (uint32_t id : te.postings) write_u32(f, id);
  });

  return true;
}

bool load_index(InvertedIndex& idx, const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;

  char magic[8]{};
  if (!f.read(magic, 8)) return false;
  if (std::memcmp(magic, "IRIDX1", 5) != 0) return false;

  uint32_t doc_n = 0, term_n = 0;
  if (!read_u32(f, doc_n)) return false;
  if (!read_u32(f, term_n)) return false;

  idx._reserve_for_load(doc_n, term_n);

  // docs
  for (uint32_t i = 0; i < doc_n; ++i) {
    DocMeta d;
    if (!read_u32(f, d.doc_id)) return false;
    if (!read_bytes(f, d.url)) return false;
    if (!read_bytes(f, d.source)) return false;
    if (!read_i64(f, d.crawl_date)) return false;
    if (!read_bytes(f, d.title)) return false;
    idx._push_loaded_doc(std::move(d));
  }

  // terms
  for (uint32_t i = 0; i < term_n; ++i) {
    std::string term;
    uint32_t total = 0;
    uint32_t pcount = 0;
    if (!read_bytes(f, term)) return false;
    if (!read_u32(f, total)) return false;
    if (!read_u32(f, pcount)) return false;

    TermEntry* te = idx._get_or_insert_loaded_term(term);
    te->total_count = total;
    te->postings.resize(pcount);
    for (uint32_t j = 0; j < pcount; ++j) {
      uint32_t id = 0;
      if (!read_u32(f, id)) return false;
      te->postings[j] = id;
    }
  }

  idx._finalize_after_load();
  return true;
}

}