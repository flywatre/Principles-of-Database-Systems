//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/include/index/b_plus_tree.h
//===----------------------------------------------------------------------===//
#pragma once

#include <atomic>
#include <deque>
#include <mutex>  // NOLINT
#include <queue>
#include <string>
#include <vector>

#include "concurrency/transaction.h"
#include "storage/index/index_iterator.h"
#include "storage/page/b_plus_tree_internal_page.h"
#include "storage/page/b_plus_tree_leaf_page.h"

namespace bustub {

#define BPLUSTREE_TYPE BPlusTree<KeyType, ValueType, KeyComparator>

INDEX_TEMPLATE_ARGUMENTS
class BPlusTree {
  using InternalPage = BPlusTreeInternalPage<KeyType, page_id_t, KeyComparator>;
  using LeafPage = BPlusTreeLeafPage<KeyType, ValueType, KeyComparator>;

 public:
  explicit BPlusTree(std::string name, BufferPoolManager *buffer_pool_manager, const KeyComparator &comparator,
                     int leaf_max_size = LEAF_PAGE_SIZE, int internal_max_size = INTERNAL_PAGE_SIZE);

  auto IsEmpty() const -> bool;

  auto Insert(const KeyType &key, const ValueType &value, Transaction *transaction = nullptr) -> bool;

  void Remove(const KeyType &key, Transaction *transaction = nullptr);

  auto GetValue(const KeyType &key, std::vector<ValueType> *result, Transaction *transaction = nullptr) -> bool;

  auto GetRootPageId() -> page_id_t;

  auto Begin() -> INDEXITERATOR_TYPE;
  auto Begin(const KeyType &key) -> INDEXITERATOR_TYPE;
  auto End() -> INDEXITERATOR_TYPE;

  void Print(BufferPoolManager *bpm);

  void Draw(BufferPoolManager *bpm, const std::string &outf);

  void InsertFromFile(const std::string &file_name, Transaction *transaction = nullptr);

  void RemoveFromFile(const std::string &file_name, Transaction *transaction = nullptr);

 private:
  /** 操作类型，决定沿途节点"安全"的判定标准。 */
  enum class Operation { READ, INSERT, DELETE };

  void UpdateRootPageId(int insert_record = 0);

  /* ---------- 锁与路径管理 ---------- */
  auto IsSafe(BPlusTreePage *node, Operation op) -> bool;
  void ReleaseAllPages(Transaction *txn, Operation op);
  auto IndexInPageSet(Transaction *txn, page_id_t page_id) -> int;
  void RemoveFromPageSet(Transaction *txn, page_id_t page_id);

  /* ---------- 遍历 ---------- */
  auto FindLeafPageWrite(const KeyType &key, Operation op, Transaction *txn, bool left_most = false) -> Page *;
  auto FindLeafPageRead(const KeyType &key, bool left_most) -> Page *;

  /* ---------- 插入 ---------- */
  void StartNewTree(const KeyType &key, const ValueType &value);
  auto SplitLeaf(Page *leaf_page) -> Page *;
  auto SplitInternal(Page *node_page) -> Page *;

  /* ---------- 删除 ---------- */
  void CoalesceOrRedistribute(Page *node_page, Transaction *txn);

  /* Debug Routines for FREE!! */
  void ToGraph(BPlusTreePage *page, BufferPoolManager *bpm, std::ofstream &out) const;
  void ToString(BPlusTreePage *page, BufferPoolManager *bpm) const;

  // member variable
  std::string index_name_;
  std::atomic<page_id_t> root_page_id_;
  BufferPoolManager *buffer_pool_manager_;
  KeyComparator comparator_;
  int leaf_max_size_;
  int internal_max_size_;
  std::mutex root_latch_;  // 仅保护"建树/改根"这一步，不保护整棵树
};

}  // namespace bustub
