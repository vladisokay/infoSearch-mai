#include <iostream>
#include <string>
#include "cxxopts.hpp"
#include "ir/index.hpp"
#include "ir/tokenizer.hpp"
#include "ir/stemmer.hpp"
#include "ir/boolean_query.hpp"
#include "ir/persist.hpp"

int main(int argc, char** argv) {
  cxxopts::Options options("ir_search_cli", "Boolean search (stdin -> stdout)");
  options.add_options()
    ("index", "Index file path", cxxopts::value<std::string>()->default_value("index.bin"))
    ("limit", "Max results per query (0 = unlimited)", cxxopts::value<int>()->default_value("50"))
    ("stem", "Enable stemming for query (0/1)", cxxopts::value<int>()->default_value("1"))
    ("h,help", "Help");
  auto res = options.parse(argc, argv);
  if (res.count("help")) { std::cout << options.help() << "\n"; return 0; }

  ir::InvertedIndex idx;
  std::string index_path = res["index"].as<std::string>();
  if (!ir::load_index(idx, index_path)) {
    std::cerr << "ERROR: cannot load index: " << index_path << "\n";
    return 1;
  }

  ir::Tokenizer tokenizer;
  ir::Stemmer stemmer(ir::StemmerConfig{res["stem"].as<int>() != 0, ir::LangHint::Auto});
  ir::BooleanSearcher searcher(&idx, &tokenizer, &stemmer, ir::BooleanSearchConfig{res["stem"].as<int>() != 0});

  int limit = res["limit"].as<int>();

  std::string line;
  while (std::getline(std::cin, line)) {
    if (line.empty()) continue;
    auto hits = searcher.search(line);
    if (limit > 0 && (int)hits.size() > limit) hits.resize(limit);

    std::cout << "RESULTS " << hits.size() << "\n";
    for (uint32_t id : hits) {
      const auto& d = idx.docs().at(id);
      std::cout << d.doc_id << "\t" << d.url << "\t" << d.title << "\t" << d.source << "\t" << d.crawl_date << "\n";
    }
    std::cout.flush();
  }

  return 0;
}
