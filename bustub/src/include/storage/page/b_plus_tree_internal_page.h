//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/include/page/b_plus_tree_internal_page.h
//===----------------------------------------------------------------------===//
#pragma once

#include <queue>

#include "storage/page/b_plus_tree_page.h"

namespace bustub {

#define B_PLUS_TREE_INTERNAL_PAGE_TYPE BPlusTreeInternalPage<KeyType, ValueType, KeyComparator>
#define INTERNAL_PAGE_HEADER_SIZE 24
#define INTERNAL_PAGE_SIZE ((BUSTUB_PAGE_SIZE - INTERNAL_PAGE_HEADER_SIZE) / (sizeof(MappingType)))
/**
 * Store n indexed keys and n+1 child pointers (page_id) within internal page.
 * Pointer PAGE_ID(i) points to a subtree in which all keys K satisfy:
 * K(i) <= K < K(i+1).
 * NOTE: since the number of keys does not equal to number of child pointers,
 * the first key always remains invalid. That is to say, any search/lookup
 * should ignore the first key.
 */
INDEX_TEMPLATE_ARGUMENTS
class BPlusTreeInternalPage : public BPlusTreePage {
 public:
  // must call initialize method after "create" a new node
  void Init(page_id_t page_id, page_id_t parent_id = INVALID_PAGE_ID, int max_size = INTERNAL_PAGE_SIZE);

  auto KeyAt(int index) const -> KeyType;
  void SetKeyAt(int index, const KeyType &key);
  auto ValueAt(int index) const -> ValueType;
  void SetValueAt(int index, const ValueType &value);

  auto ValueIndex(const ValueType &value) const -> int;

  /** 返回 key 应当进入的子节点页号（最后一个满足 KeyAt(i) <= key 的 i）。 */
  auto Lookup(const KeyType &key, const KeyComparator &comparator) const -> ValueType;

  /** 新建根节点：一个无效键 + 两个子节点。 */
  void PopulateNewRoot(const ValueType &old_value, const KeyType &new_key, const ValueType &new_value);

  /** 在 old_value 之后插入 (new_key, new_value)，返回新键的下标。 */
  auto InsertNodeAfter(const ValueType &old_value, const KeyType &new_key, const ValueType &new_value) -> int;

  /** 删除下标 index 处的条目。 */
  void Remove(int index);

  /** 把后半部分搬到 recipient，recipient 的 KeyAt(0) 即为上推的分隔键。 */
  void MoveHalfTo(BPlusTreeInternalPage *recipient);

  /** 合并：把 recipient 的全部内容接到本节点尾部，middle_key 为父节点分隔键。 */
  void MoveAllTo(BPlusTreeInternalPage *recipient, const KeyType &middle_key);

  /** 借一个：把本节点第一个条目搬给 recipient 的尾部。 */
  void MoveFirstToEndOf(BPlusTreeInternalPage *recipient, const KeyType &middle_key);

  /** 借一个：把本节点最后一个条目搬到 recipient 的头部。 */
  void MoveLastToFrontOf(BPlusTreeInternalPage *recipient, const KeyType &middle_key);

 private:
  // 用指针访问 flexible array，避免编译器的 -Warray-bounds 误报
  auto Element(int index) -> MappingType & { return reinterpret_cast<MappingType *>(array_)[index]; }
  auto Element(int index) const -> const MappingType & { return reinterpret_cast<const MappingType *>(array_)[index]; }

  // Flexible array member for page data.
  MappingType array_[1];
};
}  // namespace bustub
