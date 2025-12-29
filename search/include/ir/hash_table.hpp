#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <utility>

namespace ir {

// Custom hash table for string keys (open addressing, linear probing).
// This is the ONLY associative container used for index/search structures.

uint64_t fnv1a64(const void* data, size_t len);

template <typename V>
class StringHashTable {
public:
  struct Entry {
    std::string key;
    V value;
    uint8_t state; // 0 empty, 1 filled, 2 tombstone
  };

  explicit StringHashTable(size_t initial_capacity = 1024)
    : size_(0), filled_(0) {
    reserve(initial_capacity);
  }

  size_t size() const { return size_; }

  void reserve(size_t cap) {
    cap_ = next_pow2(cap < 16 ? 16 : cap);
    table_.assign(cap_, Entry{"", V{}, 0});
    size_ = 0;
    filled_ = 0;
  }

  // Find pointer to value, or nullptr if not found
  V* find(const std::string& key) {
    size_t idx;
    Entry* e = find_entry(key, idx);
    if (!e) return nullptr;
    return &e->value;
  }
  const V* find(const std::string& key) const {
    size_t idx;
    const Entry* e = find_entry_const(key, idx);
    if (!e) return nullptr;
    return &e->value;
  }

  // Insert if absent; returns pointer to value
  V* get_or_insert(const std::string& key) {
    if ((filled_ + 1) * 10 >= cap_ * 7) { 
      rehash(cap_ * 2);
    }
    size_t idx = probe_index(key);
    size_t first_tomb = SIZE_MAX;

    for (size_t step = 0; step < cap_; ++step) {
      size_t pos = (idx + step) & (cap_ - 1);
      Entry& e = table_[pos];
      if (e.state == 0) { // empty
        size_t insert_pos = (first_tomb != SIZE_MAX) ? first_tomb : pos;
        Entry& ie = table_[insert_pos];
        if (ie.state != 1) {
          if (ie.state == 0) filled_++;
          ie.key = key;
          ie.value = V{};
          ie.state = 1;
          size_++;
          return &ie.value;
        }
      } else if (e.state == 2) { // tombstone
        if (first_tomb == SIZE_MAX) first_tomb = pos;
      } else if (e.key == key) {
        return &e.value;
      }
    }
    return nullptr;
  }

  template <typename Fn>
  void for_each(Fn&& fn) {
    for (auto& e : table_) {
      if (e.state == 1) fn(e.key, e.value);
    }
  }

  template <typename Fn>
  void for_each(Fn&& fn) const {
    for (const auto& e : table_) {
      if (e.state == 1) fn(e.key, e.value);
    }
  }

private:
  static size_t next_pow2(size_t x) {
    size_t p = 1;
    while (p < x) p <<= 1;
    return p;
  }

  size_t probe_index(const std::string& key) const {
    uint64_t h = fnv1a64(key.data(), key.size());
    return static_cast<size_t>(h) & (cap_ - 1);
  }

  Entry* find_entry(const std::string& key, size_t& out_pos) {
    size_t idx = probe_index(key);
    for (size_t step = 0; step < cap_; ++step) {
      size_t pos = (idx + step) & (cap_ - 1);
      Entry& e = table_[pos];
      if (e.state == 0) return nullptr;
      if (e.state == 1 && e.key == key) { out_pos = pos; return &e; }
    }
    return nullptr;
  }

  const Entry* find_entry_const(const std::string& key, size_t& out_pos) const {
    size_t idx = probe_index(key);
    for (size_t step = 0; step < cap_; ++step) {
      size_t pos = (idx + step) & (cap_ - 1);
      const Entry& e = table_[pos];
      if (e.state == 0) return nullptr;
      if (e.state == 1 && e.key == key) { out_pos = pos; return &e; }
    }
    return nullptr;
  }

  void rehash(size_t new_cap) {
    std::vector<Entry> old = std::move(table_);
    size_t old_cap = cap_;
    reserve(new_cap);

    for (size_t i = 0; i < old_cap; ++i) {
      Entry& e = old[i];
      if (e.state == 1) {
        V* v = get_or_insert(e.key);
        *v = std::move(e.value);
      }
    }
  }

private:
  std::vector<Entry> table_;
  size_t cap_{0};
  size_t size_{0};
  size_t filled_{0};
};

} 
