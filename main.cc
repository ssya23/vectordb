#include <charconv>
#include <cstdio>
#include <cstring>
#include <utility>

#include "make_db.hh"
#include "worker.hh"

int main(int argc, char* argv[]) {
  // 引数（件数 n、次元 dim、返す件数 k）を読む
  std::size_t args[3];
  bool valid = argc == 4;
  for (int i = 0; valid && i < 3; ++i) {
    const char* end = argv[i + 1] + std::strlen(argv[i + 1]);
    auto [ptr, ec] = std::from_chars(argv[i + 1], end, args[i]);
    valid = ec == std::errc() && ptr == end && args[i] > 0;
  }
  if (!valid) {
    std::fprintf(stderr, "usage: %s <n> <dim> <k>\n", argv[0]);
    return 1;
  }
  auto [n, dim, k] = args;

  // DB を作り、データを入れる
  VectorDB db(dim, Metric::COSINE);
  if (makeDB(db, n, dim, 1) != Status::OK) {
    std::fprintf(stderr, "makeDB failed\n");
    return 1;
  }
  std::printf("n = %zu, dim = %zu, k = %zu\n", n, dim, k);

  // Worker を作り、1 件を挿入する
  Worker worker(db);
  std::mt19937 rng(2);
  const std::vector<float> key = randomVector(rng, dim);
  if (worker.insert(key, "my document") != Status::OK) {
    std::fprintf(stderr, "insert failed\n");
    return 1;
  }

  // クエリを 2 つ作り、検索する（乱数のベクトルと、挿入した key と同じベクトル）
  const std::pair<const char*, std::vector<float>> queries[] = {
      {"random query", randomVector(rng, dim)},
      {"same as my document", key},
  };
  for (const auto& [name, query] : queries) {
    if (worker.search(query, k) != Status::OK) {
      std::fprintf(stderr, "search failed\n");
      return 1;
    }

    // 結果（順位、score、文章）を表示する
    std::printf("\n%s\n", name);
    for (std::size_t i = 0; i < worker.top_.size(); ++i)
      std::printf("%zu  %.4f  %s\n", i + 1, worker.top_[i].score,
                  db.values_[worker.top_[i].index].c_str());
  }
}
