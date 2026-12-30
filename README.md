# vectordb

A simple vector database that stores vectors as keys and texts as values. It computes the similarity (inner product or cosine similarity) between a query vector and every key, and returns the texts of the top-k most similar keys.

## Requirements

- C++ compiler with C++20 support
- CMake (on macOS: `brew install cmake`)

## Build

```bash
git clone https://github.com/ssya23/vectordb.git
cd vectordb
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/vectordb 100000 768 10
```

The arguments are the number of vectors, the dimension, and k (the number of results to return).

## Test

```bash
./build/vectordb_test
```
