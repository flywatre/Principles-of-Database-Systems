//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/include/page/b_plus_tree_leaf_page.h
//===----------------------------------------------------------------------===//
#pragma once

#include <utility>
#include <vector>

#include "storage/page/b_plus_tree_page.h"

namespace bustub {

#define B_PLUS_TREE_LEAF_PAGE_TYPE BPlusTreeLeafPage<KeyType, ValueType, KeyComparator>
#define LEAF_PAGE_HEADER_SIZE 28
#define LEAF_PAGE_SIZE ((BUSTUB_PAGE_SIZE - LEAF_PAGE_HEADER_SIZE) / sizeof(MappingType))

/**
 * Store indexed key and record id(record id = page id combined with slot id,
 * see include/common/rid.h for detailed implementation) together within leaf
 * page. Only support unique key.
 */
INDEX_TEMPLATE_ARGUMENTS
class BPlusTreeLeafPage : public BPlusTreePage {
 public:
  void Init(page_id_t page_id, page_id_t parent_id = INVALID_PAGE_ID, int max_size = LEAF_PAGE_SIZE);
  // helper methods
  auto GetNextPageId() const -> page_id_t;
  void SetNextPageId(page_id_t next_page_id);
  auto KeyAt(int index) const -> KeyType;
  auto ValueAt(int index) const -> ValueType;
  void SetKeyAt(int index, const KeyType &key);
  void SetValueAt(int index, const ValueType &value);
  void SetKV(int index, const KeyType &key, const ValueType &value);
  /** 返回键值对的常量引用（供迭代器解引用）。 */
  auto ItemAt(int index) const -> const MappingType &;

  /** 第一个 >= key 的下标（lower_bound）。 */
  auto KeyIndex(const KeyType &key, const KeyComparator &comparator) const -> int;

  auto Lookup(const KeyType &key, const KeyComparator &comparator) const -> ValueType;

  /** 插入键值对，返回插入位置；键已存在返回 -1。 */
  auto Insert(const KeyType &key, const ValueType &value, const KeyComparator &comparator) -> int;

  /** 删除键，成功返回 true。 */
  auto Remove(const KeyType &key, const KeyComparator &comparator) -> bool;

  /** 把后半部分搬到 recipient。 */
  void MoveHalfTo(BPlusTreeLeafPage *recipient);

  /** 合并：把 recipient 全部内容接到本节点尾部。 */
  void MoveAllTo(BPlusTreeLeafPage *recipient);

  /** 借一个：把本节点第一个条目搬到 recipient 尾部。 */
  void MoveFirstToEndOf(BPlusTreeLeafPage *recipient);

  /** 借一个：把本节点最后一个条目搬到 recipient 头部。 */
  void MoveLastToFrontOf(BPlusTreeLeafPage *recipient);

 private:
  page_id_t next_page_id_;
  // Flexible array member for page data.
  MappingType array_[1];
};
}  // namespace bustub
