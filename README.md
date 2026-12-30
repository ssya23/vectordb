# vectordb

ベクトルを key、文章を value とする、簡単なベクトルDB。クエリのベクトルとすべての key の近さ（内積または cos 類似度）を計算し、近い順に k 件の文章を返す。

## 必要なもの

- C++ コンパイラ
- CMake（Mac では `brew install cmake`）

## ビルド

```bash
git clone https://github.com/ssya23/vectordb.git
cd vectordb
cmake -S . -B build
cmake --build build
```

## 実行

```bash
./build/vectordb 100000 768 10
```

引数は順に、件数、次元、k（返す件数）。

## テスト

```bash
./build/vectordb_test
```
