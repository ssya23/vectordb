# vectordb

## 進め方

研究用のベクトルDB。製品ではなく、短い間隔でプロトタイプを作り、フィードバックを受けて直すことを優先する。

- **Step 1（現在）**: 簡単なベクトルDBを作る。key = ベクトル、value = ドキュメント。クエリのベクトルと DB 内の全 key の近さ（内積・cos 類似度）を計算し、近い順に返す。
  - **Step 1.1**: 乱数のベクトルを入れ、DB が正しく動くかを確かめる。乱数のシードは固定する。
  - **Step 1.2**: 実データを入れ、似た文章が返るかを確かめる。変えるのは `makeDB` の中身だけで、`VectorDB` 本体は変えない。

- **Step 2**: 論文を読んでアルゴリズムを拡張し、ANN（近似最近傍探索）を持つベクトルDBにする。
- **将来**: MySQL 系の DBMS に、pgvector のような形で組み込む。Step 1 では考慮しない。

## ファイル構成

```
vectordb/
├── CLAUDE.md             設計と、その背景
├── README.md             ビルドと実行の方法
├── CMakeLists.txt        ビルドの設定
├── include/
│   ├── vectordb.hh       VectorDB。データを持つ。全スレッドで 1 つ
│   ├── worker.hh         Worker の宣言（insert、search）。スレッドごとに 1 つ
│   ├── distance.hh       内積と正規化
│   └── make_db.hh        makeDB（初期データを入れる）
├── worker.cc             insert と search の実装
├── main.cc               デモ。DB を作り、makeDB を呼び、1 件を挿入し、検索結果を表示する
└── test.cc               テスト
```

## Step 1 の設計

key がベクトル、value が文章の、ごく簡単な key-value store。検索は brute-force で行う。C++20、1 スレッド、メモリ上だけで動く。削除、更新、トランザクション、ファイルへの保存、ベンチマークは入れない。

- **value の持ち方**
  - pgvector と Milvus は、大きさで使い分ける。小さい value はそのまま持ち、大きい value は別の場所に移して参照を持つ（境目は、pgvector が行全体で約 2KB、Milvus の `Text` 型が 64KB）。
  - このDBは使い分けず、常にポインタを持つ（`std::string`）。データはすべてメモリにあり、検索中に読むのは `keys_` だけだからである。
  - 写真や動画は Step 1 では扱わない。扱うなら、value に置き場所を表す文字列を入れる。
- **key の重複**
  - pgvector と Milvus は、同じベクトルを何件でも挿入でき、行は別の ID (primary key) で区別する。
  - このDBも同じ key の挿入を許し、両方を残す。更新や削除を加えるときは、ID が必要になる。
- **検索結果の返し方**
  - 上位 k 件の score と番号を、score の高い順に `top_` に残す。文章は、呼ぶ側が番号を使って `values_` から読む。
  - 番号ではなく、value へのポインタを残すべきではないか、という議論をした。一旦は番号のままにしたが、今後変わる可能性がある。
  - 番号にした理由: 挿入で `values_` の中身が別の場所へ移っても使える。`keys_` のベクトルも読める。
- **複数スレッドで何を共有するか**
  - pgvector と Milvus は、データは 1 つを共有し、途中経過（その時点の上位 k 件など）は検索ごとに別々に持つ。
  - このDBも同じ考え方で、`VectorDB`（データ）は全スレッドで 1 つ、`Worker`（途中経過の `top_` を持つ）はスレッドごとに 1 つ。Step 1 は 1 スレッドなので、`Worker` も 1 つ。
  - 検索だけなら、`Worker` を増やせば同時に行える。挿入を同時に行うには排他制御が要る。

## Step 2 の設計

- **ANN（近似最近傍探索）のための index を実装する**
  - 全件を調べずに検索し、速くする。代わりに、正しい上位 k 件を取りこぼすことがある。
  - 候補: HNSW（グラフ型）、IVF（分割型）（pgvector、Milvus）

## 今後議論したいこと

- **他の近さの計算**
  - L2 距離（pgvector、Milvus）
  - L1 距離（pgvector）
  - 0 と 1 のベクトル用の Hamming 距離、Jaccard 距離（pgvector、Milvus）
- **index の拡張**
  - ベクトルの量子化（圧縮）（pgvector、Milvus）
  - ディスク上の index（Milvus）
  - GPU の index（Milvus）
- **データと操作**
  - 更新、削除（pgvector、Milvus）
  - `price < 100` などの条件付き検索（pgvector、Milvus）
  - 疎ベクトル（pgvector、Milvus）
  - BM25 による全文検索（Milvus）
- **DB としての機能**: pgvector は、ほとんどを PostgreSQL に任せている。このDBで作るか、組み込み先の DBMS に任せるかを決める。
  - ディスクへの保存、障害からの復旧（pgvector、Milvus）
  - トランザクション（pgvector）
  - 複数スレッドでの検索（pgvector、Milvus）
  - 複製（pgvector、Milvus）
  - シャーディング（Milvus）
  - SQL（pgvector）
  - アクセス制御（pgvector、Milvus）
