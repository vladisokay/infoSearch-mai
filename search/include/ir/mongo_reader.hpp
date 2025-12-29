#pragma once
#include <string>
#include <vector>
#include "ir/index.hpp"

namespace ir {

struct MongoConfig {
  std::string uri = "mongodb://localhost:27017";
  std::string db = "ir";
  std::string collection = "documents";
  int64_t limit = 0; // 0 = no limit
};

#if IR_WITH_MONGO
std::vector<RawDocument> fetch_documents_from_mongo(const MongoConfig& cfg);
#else
std::vector<RawDocument> fetch_documents_from_mongo(const MongoConfig& cfg);
#endif

} 
