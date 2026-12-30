#include "worker.hh"

#include <algorithm>

#include "distance.hh"

Status Worker::insert(const std::vector<float>& key,
                      const std::string& value) {
  if (key.size() != db_.dim_) return Status::ERROR_DIMENSION_MISMATCH;

  std::vector<float> k = key;
  if (db_.metric_ == Metric::COSINE) normalize(k);
  db_.keys_.insert(db_.keys_.end(), k.begin(), k.end());
  db_.values_.push_back(value);
  return Status::OK;
}

Status Worker::search(const std::vector<float>& query, std::size_t k) {
  top_.clear();
  if (query.size() != db_.dim_) return Status::ERROR_DIMENSION_MISMATCH;
  if (k == 0) return Status::OK;

  std::vector<float> q = query;
  if (db_.metric_ == Metric::COSINE) normalize(q);

  std::size_t worst = 0;
  for (std::size_t i = 0; i < db_.values_.size(); ++i) {
    float score = innerProduct(q.data(), &db_.keys_[i * db_.dim_], db_.dim_);
    if (top_.size() < k)
      top_.push_back({score, i});
    else if (score > top_[worst].score)
      top_[worst] = {score, i};
    else
      continue;
    if (top_.size() == k)
      worst = std::min_element(top_.begin(), top_.end()) - top_.begin();
  }

  std::sort(top_.rbegin(), top_.rend());
  return Status::OK;
}
