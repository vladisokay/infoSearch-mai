#include <iostream>
#include <sstream>
#include "cxxopts.hpp"
#include "ir/index.hpp"
#include "ir/tokenizer.hpp"
#include "ir/stemmer.hpp"
#include "ir/boolean_query.hpp"
#include "ir/persist.hpp"
#include "httplib.h"

static std::string html_escape(const std::string& s) {
  std::string o;
  o.reserve(s.size());
  for (char c : s) {
    switch (c) {
      case '&': o += "&amp;"; break;
      case '<': o += "&lt;"; break;
      case '>': o += "&gt;"; break;
      case '"': o += "&quot;"; break;
      case '\'': o += "&#39;"; break;
      default: o.push_back(c); break;
    }
  }
  return o;
}

static std::string page(const std::string& body) {
  std::ostringstream ss;
  ss << "<!doctype html><html><head><meta charset='utf-8'/>"
     << "<title>IR Search</title>"
     << "<style>body{font-family:system-ui,Segoe UI,Arial;margin:24px;max-width:900px}"
     << "input[type=text]{width:100%;padding:10px;font-size:16px}"
     << "button{padding:10px 14px;font-size:16px;margin-top:10px}"
     << ".hit{padding:10px 0;border-bottom:1px solid #eee}"
     << ".url{color:#555;font-size:13px;word-break:break-all}"
     << ".meta{color:#777;font-size:13px}"
     << "</style></head><body>"
     << body << "</body></html>";
  return ss.str();
}

int main(int argc, char** argv) {
  cxxopts::Options options("ir_web", "Web UI for boolean search (HTML)");
  options.add_options()
    ("index", "Index file path", cxxopts::value<std::string>()->default_value("index.bin"))
    ("host", "Bind host", cxxopts::value<std::string>()->default_value("0.0.0.0"))
    ("port", "Bind port", cxxopts::value<int>()->default_value("8080"))
    ("limit", "Max results", cxxopts::value<int>()->default_value("50"))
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

  httplib::Server svr;

  svr.Get("/", [&](const httplib::Request&, httplib::Response& resp) {
    std::ostringstream ss;
    ss << "<h1>IR Boolean Search</h1>"
       << "<form method='get' action='/search'>"
       << "<input name='q' type='text' placeholder='Query: (a OR b) AND NOT c'/>"
       << "<button type='submit'>Search</button>"
       << "</form>"
       << "<p>Operators: <b>AND</b>, <b>OR</b>, <b>NOT</b>, parentheses.</p>";
    resp.set_content(page(ss.str()), "text/html; charset=utf-8");
  });

  svr.Get("/search", [&](const httplib::Request& req, httplib::Response& resp) {
    auto q = req.get_param_value("q");
    auto hits = searcher.search(q);
    if (limit > 0 && (int)hits.size() > limit) hits.resize(limit);

    std::ostringstream ss;
    ss << "<h1>Results</h1>"
       << "<form method='get' action='/search'>"
       << "<input name='q' type='text' value='" << html_escape(q) << "'/>"
       << "<button type='submit'>Search</button>"
       << "</form>"
       << "<p>Found: <b>" << hits.size() << "</b></p>";

    for (uint32_t id : hits) {
      const auto& d = idx.docs().at(id);
      ss << "<div class='hit'>"
         << "<div><a href='" << html_escape(d.url) << "' target='_blank'>" << html_escape(d.title.empty()?d.url:d.title) << "</a></div>"
         << "<div class='url'>" << html_escape(d.url) << "</div>"
         << "<div class='meta'>source: " << html_escape(d.source) << " | crawl_date: " << d.crawl_date << " | doc_id: " << d.doc_id << "</div>"
         << "</div>";
    }

    ss << "<p><a href='/'>Back</a></p>";
    resp.set_content(page(ss.str()), "text/html; charset=utf-8");
  });

  std::string host = res["host"].as<std::string>();
  int port = res["port"].as<int>();

  std::cerr << "Listening on " << host << ":" << port << "\n";
  svr.listen(host.c_str(), port);
  return 0;
}
