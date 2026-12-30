#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "worker.hh"

inline std::vector<float> randomVector(std::mt19937& rng, std::size_t dim) {
  std::vector<float> vec(dim);
  for (float& x : vec) x = static_cast<float>(rng() / 4294967296.0 * 2.0 - 1.0);
  return vec;
}

inline Status makeDB(VectorDB& db, std::size_t n, std::size_t dim,
                     std::uint32_t seed) {
  Worker worker(db);
  std::mt19937 rng(seed);
  for (std::size_t i = 0; i < n; ++i) {
    Status status =
        worker.insert(randomVector(rng, dim), "doc " + std::to_string(i));
    if (status != Status::OK) return status;
  }
  return Status::OK;
}
