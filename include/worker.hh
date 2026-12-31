#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "vectordb.hh"

enum class Status {
  OK,
  ERROR_DIMENSION_MISMATCH,
};

class Candidate {
public:
  float score;
  std::size_t index;

  bool operator<(const Candidate& right) const {
    if (score != right.score) return score < right.score;
    return index > right.index;
  }
};

class Worker {
public:
  Worker(VectorDB& db) : db_(db) {}

  Status insert(const std::vector<float>& key, const std::string& value);

  Status search(const std::vector<float>& query, std::size_t k);

  VectorDB& db_;
  std::vector<Candidate> top_;
};
