#include <algorithm>
#include <cmath>
#include <cstdio>

#include "make_db.hh"
#include "worker.hh"

int failures = 0;

void check(bool ok, const char* name) {
  std::printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
  if (!ok) ++failures;
}

struct Expected {
  float score;
  std::string value;
};

bool same(const Worker& worker, const std::vector<Expected>& expected) {
  return std::equal(worker.top_.begin(), worker.top_.end(), expected.begin(),
                    expected.end(),
                    [&](const Candidate& c, const Expected& e) {
                      return worker.db_.values_[c.index] == e.value &&
                             std::fabs(c.score - e.score) < 1e-5;
                    });
}

void testSmall(Metric metric, const std::vector<float>& query,
               const std::vector<Expected>& expected, const char* name) {
  VectorDB db(2, metric);
  Worker worker(db);
  worker.insert({1, 0}, "a");
  worker.insert({3, 4}, "b");
  worker.insert({0, 2}, "c");
  Status status = worker.search(query, 3);
  check(status == Status::OK && same(worker, expected), name);
}

void testAgainstFullSort(Metric metric, const char* name) {
  const std::size_t n = 1000, dim = 64, k = 10;
  VectorDB db(dim, metric);
  Worker worker(db);
  bool ok = makeDB(db, n, dim, 1) == Status::OK;

  std::mt19937 query_rng(2);
  for (int t = 0; t < 20; ++t) {
    std::vector<float> query = randomVector(query_rng, dim);
    std::mt19937 key_rng(1);
    std::vector<Expected> expected;
    for (std::size_t i = 0; i < n; ++i) {
      std::vector<float> key = randomVector(key_rng, dim);
      double dot = 0, qq = 0, kk = 0;
      for (std::size_t d = 0; d < dim; ++d) {
        dot += static_cast<double>(query[d]) * key[d];
        qq += static_cast<double>(query[d]) * query[d];
        kk += static_cast<double>(key[d]) * key[d];
      }
      double score = metric == Metric::IP ? dot : dot / std::sqrt(qq * kk);
      expected.push_back(
          {static_cast<float>(score), "doc " + std::to_string(i)});
    }
    std::stable_sort(expected.begin(), expected.end(),
                     [](const Expected& a, const Expected& b) {
                       return a.score > b.score;
                     });
    expected.resize(k);

    ok = ok && worker.search(query, k) == Status::OK &&
         same(worker, expected);
  }
  check(ok, name);
}

void testSelf() {
  VectorDB db(64, Metric::COSINE);
  Worker worker(db);
  makeDB(db, 1000, 64, 1);
  std::mt19937 rng(1);
  worker.search(randomVector(rng, 64), 1);
  check(same(worker, {{1, "doc 0"}}), "self is first with score 1");
}

void testDuplicateAndCount() {
  VectorDB db(2, Metric::IP);
  Worker worker(db);
  check(worker.search({1, 0}, 3) == Status::OK && worker.top_.empty(),
        "empty db returns nothing");

  worker.insert({1, 0}, "first");
  worker.insert({1, 0}, "second");
  worker.insert({1, 0}, "third");
  worker.search({1, 0}, 2);
  check(same(worker, {{1, "first"}, {1, "second"}}),
        "same key is kept in insertion order");
  worker.search({1, 0}, 100);
  check(worker.top_.size() == 3, "k > n returns n");
  check(worker.search({1, 0}, 0) == Status::OK && worker.top_.empty(),
        "k = 0 returns nothing");
}

void testDimensionMismatch() {
  VectorDB db(2, Metric::COSINE);
  Worker worker(db);
  worker.insert({1, 0}, "a");
  bool ok = worker.insert({1, 2, 3}, "bad") == Status::ERROR_DIMENSION_MISMATCH;
  ok = ok && worker.search({1, 2, 3}, 1) ==
                 Status::ERROR_DIMENSION_MISMATCH;
  ok = ok && worker.top_.empty();
  worker.search({1, 0}, 100);
  check(ok && worker.top_.size() == 1, "dimension mismatch is rejected");
}

int main() {
  testSmall(Metric::IP, {1, 1}, {{7, "b"}, {2, "c"}, {1, "a"}}, "small IP");
  testSmall(Metric::COSINE, {1, 0}, {{1, "a"}, {0.6f, "b"}, {0, "c"}},
            "small COSINE");
  testAgainstFullSort(Metric::IP, "IP matches full sort");
  testAgainstFullSort(Metric::COSINE, "COSINE matches full sort");
  testSelf();
  testDuplicateAndCount();
  testDimensionMismatch();
  return failures == 0 ? 0 : 1;
}
