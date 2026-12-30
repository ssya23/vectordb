#pragma once

#include <cstddef>
#include <string>
#include <vector>

enum class Metric { IP, COSINE };

class VectorDB {
public:
  VectorDB(std::size_t dim, Metric metric) : dim_(dim), metric_(metric) {}

  std::size_t dim_;
  Metric metric_;  // 近さの計算方法。IP は内積、COSINE は cos 類似度
  std::vector<float> keys_;
  std::vector<std::string> values_;
};
