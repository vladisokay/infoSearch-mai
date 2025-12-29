cmake_minimum_required(VERSION 3.20)
project(ir_search_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(IR_WITH_MONGO "Build with MongoDB (mongocxx)" ON)

include(FetchContent)

# ---- header-only deps (ready-made HTTP server, CLI flags) ----
FetchContent_Declare(
  httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.16.0
)
FetchContent_MakeAvailable(httplib)

FetchContent_Declare(
  cxxopts
  GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
  GIT_TAG v3.2.0
)
FetchContent_MakeAvailable(cxxopts)

# ---- MongoDB C++ driver ----
if(IR_WITH_MONGO)
  find_package(mongocxx QUIET)
  find_package(bsoncxx QUIET)
  if(NOT mongocxx_FOUND OR NOT bsoncxx_FOUND)
    message(WARNING "mongocxx/bsoncxx not found. Configure with -DIR_WITH_MONGO=OFF to build without Mongo.")
    set(IR_WITH_MONGO OFF)
  endif()
endif()

add_library(ir_core
  src/utf8.cpp
  src/tokenizer.cpp
  src/html_strip.cpp
  src/stemmer.cpp
  src/hash_table.cpp
  src/index.cpp
  src/zipf.cpp
  src/boolean_query.cpp
  src/persist.cpp
)
target_include_directories(ir_core PUBLIC include)
target_compile_features(ir_core PUBLIC cxx_std_17)

if(IR_WITH_MONGO)
  target_compile_definitions(ir_core PUBLIC IR_WITH_MONGO=1)
  target_sources(ir_core PRIVATE src/mongo_reader.cpp)
  if(TARGET mongocxx::mongocxx AND TARGET bsoncxx::bsoncxx)
    target_link_libraries(ir_core PUBLIC mongocxx::mongocxx bsoncxx::bsoncxx)
  else()
    target_link_libraries(ir_core PUBLIC
      $<IF:$<TARGET_EXISTS:mongo::bsoncxx_static>,mongo::bsoncxx_static,mongo::bsoncxx_shared>
      $<IF:$<TARGET_EXISTS:mongo::mongocxx_static>,mongo::mongocxx_static,mongo::mongocxx_shared>
    )
  endif()
else()
  target_compile_definitions(ir_core PUBLIC IR_WITH_MONGO=0)
endif()

# ---- indexer ----
add_executable(ir_indexer src/app_indexer.cpp)
target_link_libraries(ir_indexer PRIVATE ir_core cxxopts::cxxopts)

# ---- CLI search ----
add_executable(ir_search_cli src/app_cli.cpp)
target_link_libraries(ir_search_cli PRIVATE ir_core cxxopts::cxxopts)

# ---- Web server ----
add_executable(ir_web src/app_web.cpp)
target_link_libraries(ir_web PRIVATE ir_core cxxopts::cxxopts httplib::httplib)