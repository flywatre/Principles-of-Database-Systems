//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/include/index/index_iterator.h
//===----------------------------------------------------------------------===//
/**
 * index_iterator.h
 * For range scan of b+ tree
 */
#pragma once
#include "storage/page/b_plus_tree_leaf_page.h"

namespace bustub {

#define INDEXITERATOR_TYPE IndexIterator<KeyType, ValueType, KeyComparator>

INDEX_TEMPLATE_ARGUMENTS
class IndexIterator {
 public:
  using LeafPage = BPlusTreeLeafPage<KeyType, ValueType, KeyComparator>;

  // 指向"末尾"的迭代器：page_ 为空
  IndexIterator();
  IndexIterator(BufferPoolManager *bpm, Page *page, int index);
  ~IndexIterator();  // NOLINT

  auto IsEnd() -> bool;

  auto operator*() -> const MappingType &;

  auto operator++() -> IndexIterator &;

  auto operator==(const IndexIterator &itr) const -> bool;
  auto operator!=(const IndexIterator &itr) const -> bool;

 private:
  BufferPoolManager *bpm_{nullptr};
  Page *page_{nullptr};
  int index_{0};
};

}  // namespace bustub
