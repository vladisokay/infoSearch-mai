#include "ir/zipf.hpp"
#include <fstream>
#include <algorithm>

namespace ir {

struct Pair {
  std::string term;
  uint32_t freq;
};

void write_zipf_csv(const InvertedIndex& idx, const std::string& out_csv_path) {
  std::vector<Pair> v;
  v.reserve(idx.term_count());

  idx.for_each_term([&](const std::string& term, const TermEntry& te) {
    v.push_back(Pair{term, te.total_count});
  });

  std::sort(v.begin(), v.end(), [](const Pair& a, const Pair& b){
    return a.freq > b.freq;
  });

  uint32_t k = v.empty() ? 0 : v[0].freq;

  std::ofstream f(out_csv_path, std::ios::binary);
  f << "rank,freq,zipf_pred,term\n";
  for (size_t i = 0; i < v.size(); ++i) {
    uint32_t rank = static_cast<uint32_t>(i + 1);
    double pred = (rank == 0) ? 0.0 : (static_cast<double>(k) / static_cast<double>(rank));
    f << rank << "," << v[i].freq << "," << pred << ",\"";
    for (char c : v[i].term) {
      if (c == '"') f << "\"\"";
      else f << c;
    }
    f << "\"\n";
  }
}

} 