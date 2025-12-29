#include "ir/mongo_reader.hpp"

#if IR_WITH_MONGO
#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
#include <bsoncxx/builder/stream/document.hpp>
#include <bsoncxx/types.hpp>
#include <bsoncxx/json.hpp>
#include <stdexcept>

namespace ir {

static int64_t get_int64_flexible(const bsoncxx::document::view& v, const char* key, int64_t def = 0) {
  auto it = v.find(key);
  if (it == v.end()) return def;
  if (it->type() == bsoncxx::type::k_int64) return it->get_int64().value;
  if (it->type() == bsoncxx::type::k_int32) return it->get_int32().value;
  if (it->type() == bsoncxx::type::k_double) return static_cast<int64_t>(it->get_double().value);
  return def;
}

static std::string get_string_flexible(const bsoncxx::document::view& v, const char* key, const std::string& def = "") {
  auto it = v.find(key);
  if (it == v.end()) return def;
  if (it->type() == bsoncxx::type::k_utf8) return it->get_utf8().value.to_string();
  return def;
}

std::vector<RawDocument> fetch_documents_from_mongo(const MongoConfig& cfg) {
  static mongocxx::instance inst{};

  mongocxx::client client{mongocxx::uri{cfg.uri}};
  auto coll = client[cfg.db][cfg.collection];

  mongocxx::options::find opts;
  bsoncxx::builder::stream::document proj;
  proj << "url" << 1 << "raw_html" << 1 << "source" << 1 << "source_name" << 1 << "crawl_date" << 1;
  opts.projection(proj.view());
  if (cfg.limit > 0) opts.limit(cfg.limit);

  std::vector<RawDocument> out;
  out.reserve(cfg.limit > 0 ? static_cast<size_t>(cfg.limit) : 1024);

  auto cursor = coll.find({}, opts);
  for (auto&& doc : cursor) {
    auto view = doc;
    RawDocument rd;
    rd.url = get_string_flexible(view, "url");
    rd.raw_html = get_string_flexible(view, "raw_html");
    rd.source = get_string_flexible(view, "source");
    if (rd.source.empty()) rd.source = get_string_flexible(view, "source_name");
    rd.crawl_date = get_int64_flexible(view, "crawl_date", 0);

    if (rd.url.empty() || rd.raw_html.empty()) continue;
    if (rd.source.empty()) rd.source = "unknown";

    out.push_back(std::move(rd));
  }

  return out;
}

} 

#else

namespace ir {
std::vector<RawDocument> fetch_documents_from_mongo(const MongoConfig&) {
  return {};
}
}
#endif
