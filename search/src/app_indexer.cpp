#include <iostream>
#include <chrono>
#include "cxxopts.hpp"
#include "ir/mongo_reader.hpp"
#include "ir/index.hpp"
#include "ir/tokenizer.hpp"
#include "ir/stemmer.hpp"
#include "ir/zipf.hpp"
#include "ir/persist.hpp"

static void print_stats(uint64_t tokens, uint64_t total_len, uint64_t input_bytes, double seconds) {
  double avg_len = tokens ? (double)total_len / (double)tokens : 0.0;
  double kb = (double)input_bytes / 1024.0;
  double speed = seconds > 0 ? kb / seconds : 0.0;

  std::cout << "Tokens: " << tokens << "\n";
  std::cout << "Avg token length (codepoints): " << avg_len << "\n";
  std::cout << "Input size: " << kb << " KB\n";
  std::cout << "Elapsed: " << seconds << " s\n";
  std::cout << "Tokenization+Index speed: " << speed << " KB/s\n";
}

int main(int argc, char** argv) {
  cxxopts::Options options("ir_indexer", "Build boolean inverted index from MongoDB corpus");
  options.add_options()
    ("mongo-uri", "MongoDB URI", cxxopts::value<std::string>()->default_value("mongodb://localhost:27017"))
    ("db", "DB name", cxxopts::value<std::string>()->default_value("ir"))
    ("collection", "Collection name", cxxopts::value<std::string>()->default_value("documents"))
    ("out", "Output index path", cxxopts::value<std::string>()->default_value("index.bin"))
    ("zipf-out", "Output Zipf CSV path", cxxopts::value<std::string>()->default_value("zipf.csv"))
    ("limit", "Limit number of docs (0 = no limit)", cxxopts::value<int64_t>()->default_value("0"))
    ("stem", "Enable stemming (0/1)", cxxopts::value<int>()->default_value("1"))
    ("h,help", "Print help");

  auto res = options.parse(argc, argv);
  if (res.count("help")) {
    std::cout << options.help() << "\n";
    return 0;
  }

  ir::MongoConfig mc;
  mc.uri = res["mongo-uri"].as<std::string>();
  mc.db = res["db"].as<std::string>();
  mc.collection = res["collection"].as<std::string>();
  mc.limit = res["limit"].as<int64_t>();

#if !IR_WITH_MONGO
  std::cerr << "ERROR: Built without MongoDB support. Reconfigure with -DIR_WITH_MONGO=ON and install mongocxx.\n";
  return 1;
#endif

  auto t0 = std::chrono::steady_clock::now();
  auto docs = ir::fetch_documents_from_mongo(mc);
  auto t1 = std::chrono::steady_clock::now();

  std::cerr << "Fetched docs: " << docs.size() << "\n";

  ir::TokenizerConfig tcfg;
  ir::Tokenizer tokenizer(tcfg);

  ir::StemmerConfig scfg;
  scfg.enabled = res["stem"].as<int>() != 0;
  ir::Stemmer stemmer(scfg);

  ir::InvertedIndex idx;
  ir::TokenizeStats st{};
  uint64_t input_bytes = 0;

  auto t2 = std::chrono::steady_clock::now();
  idx.build(docs, tokenizer, stemmer, st, input_bytes);
  auto t3 = std::chrono::steady_clock::now();

  std::string out_path = res["out"].as<std::string>();
  std::string zipf_path = res["zipf-out"].as<std::string>();

  if (!ir::save_index(idx, out_path)) {
    std::cerr << "ERROR: cannot save index to " << out_path << "\n";
    return 2;
  }

  ir::write_zipf_csv(idx, zipf_path);

  double fetch_s = std::chrono::duration<double>(t1 - t0).count();
  double build_s = std::chrono::duration<double>(t3 - t2).count();

  std::cout << "Docs: " << idx.docs().size() << "\n";
  std::cout << "Terms: " << idx.term_count() << "\n";
  std::cout << "Fetch time: " << fetch_s << " s\n";
  print_stats(st.token_count, st.total_token_len, input_bytes, build_s);
  std::cout << "Saved index: " << out_path << "\n";
  std::cout << "Saved Zipf CSV: " << zipf_path << "\n";
  return 0;
}
