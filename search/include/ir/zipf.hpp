#pragma once
#include <string>
#include "ir/index.hpp"

namespace ir {

void write_zipf_csv(const InvertedIndex& idx, const std::string& out_csv_path);

}
