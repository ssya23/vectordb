#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

inline float innerProduct(const float* a, const float* b, std::size_t dim) {
  float sum = 0;
  for (std::size_t i = 0; i < dim; ++i) sum += a[i] * b[i];
  return sum;
}

inline void normalize(std::vector<float>& vec) {
  double sum = 0;
  for (float x : vec) sum += static_cast<double>(x) * x;
  double norm = std::sqrt(sum);
  for (float& x : vec) x = static_cast<float>(x / norm);
}
