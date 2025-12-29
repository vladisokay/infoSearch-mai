#pragma once
#include <string>
#include "ir/index.hpp"

namespace ir {

bool save_index(const InvertedIndex& idx, const std::string& path);
bool load_index(InvertedIndex& idx, const std::string& path);

}
