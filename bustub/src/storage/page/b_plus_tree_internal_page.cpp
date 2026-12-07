//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/page/b_plus_tree_internal_page.cpp
//===----------------------------------------------------------------------===//

#include <iostream>
#include <sstream>

#include "common/exception.h"
#include "storage/page/b_plus_tree_internal_page.h"

namespace bustub {
/*****************************************************************************
 * HELPER METHODS AND UTILITIES
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::Init(page_id_t page_id, page_id_t parent_id, int max_size) {
  SetPageType(IndexPageType::INTERNAL_PAGE);
  SetSize(0);
  SetMaxSize(max_size);
  SetParentPageId(parent_id);
  SetPageId(page_id);
}

INDEX_TEMPLATE_ARGUMENTS
auto B_PLUS_TREE_INTERNAL_PAGE_TYPE::KeyAt(int index) const -> KeyType { return array_[index].first; }

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::SetKeyAt(int index, const KeyType &key) { array_[index].first = key; }

INDEX_TEMPLATE_ARGUMENTS
auto B_PLUS_TREE_INTERNAL_PAGE_TYPE::ValueAt(int index) const -> ValueType { return array_[index].second; }

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::SetValueAt(int index, const ValueType &value) { array_[index].second = value; }

INDEX_TEMPLATE_ARGUMENTS
auto B_PLUS_TREE_INTERNAL_PAGE_TYPE::ValueIndex(const ValueType &value) const -> int {
  for (int i = 0; i < GetSize(); i++) {
    if (array_[i].second == value) {
      return i;
    }
  }
  return -1;
}

INDEX_TEMPLATE_ARGUMENTS
auto B_PLUS_TREE_INTERNAL_PAGE_TYPE::Lookup(const KeyType &key, const KeyComparator &comparator) const -> ValueType {
  // 键有序，二分找最后一个 KeyAt(i) <= key 的位置（忽略 0 号键）
  int left = 1;
  int right = GetSize() - 1;
  int pos = 0;
  while (left <= right) {
    int mid = left + (right - left) / 2;
    if (comparator(array_[mid].first, key) <= 0) {
      pos = mid;
      left = mid + 1;
    } else {
      right = mid - 1;
    }
  }
  return array_[pos].second;
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::PopulateNewRoot(const ValueType &old_value, const KeyType &new_key,
                                                     const ValueType &new_value) {
  Element(0).second = old_value;
  Element(1).first = new_key;
  Element(1).second = new_value;
  SetSize(2);
}

INDEX_TEMPLATE_ARGUMENTS
auto B_PLUS_TREE_INTERNAL_PAGE_TYPE::InsertNodeAfter(const ValueType &old_value, const KeyType &new_key,
                                                     const ValueType &new_value) -> int {
  int idx = ValueIndex(old_value);
  if (idx < 0) {
    return -1;
  }
  for (int i = GetSize(); i > idx + 1; i--) {
    Element(i) = Element(i - 1);
  }
  Element(idx + 1).first = new_key;
  Element(idx + 1).second = new_value;
  IncreaseSize(1);
  return idx + 1;
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::Remove(int index) {
  for (int i = index; i < GetSize() - 1; i++) {
    array_[i] = array_[i + 1];
  }
  IncreaseSize(-1);
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::MoveHalfTo(BPlusTreeInternalPage *recipient) {
  const int size = GetSize();
  const int mid = size / 2;
  const int move = size - mid;
  for (int i = 0; i < move; i++) {
    recipient->Element(i) = Element(mid + i);
  }
  recipient->SetSize(move);
  SetSize(mid);
  // recipient->KeyAt(0) 保留原分隔键，供父节点使用（查找时忽略 0 号键）
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::MoveAllTo(BPlusTreeInternalPage *recipient, const KeyType &middle_key) {
  // 父节点分隔键下推到 recipient 的尾部，成为新条目的键
  const int rsize = recipient->GetSize();
  recipient->Element(rsize).first = middle_key;
  recipient->Element(rsize).second = Element(0).second;
  recipient->SetSize(rsize + 1);
  for (int i = 1; i < GetSize(); i++) {
    recipient->Element(recipient->GetSize()) = Element(i);
    recipient->IncreaseSize(1);
  }
  SetSize(0);
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::MoveFirstToEndOf(BPlusTreeInternalPage *recipient, const KeyType &middle_key) {
  // 本节点的第 0 个子节点搬到 recipient 尾部，父分隔键下推
  const int n = recipient->GetSize();
  recipient->Element(n).first = middle_key;
  recipient->Element(n).second = Element(0).second;
  recipient->IncreaseSize(1);
  // 本节点左移一位
  for (int i = 0; i < GetSize() - 1; i++) {
    Element(i) = Element(i + 1);
  }
  IncreaseSize(-1);
}

INDEX_TEMPLATE_ARGUMENTS
void B_PLUS_TREE_INTERNAL_PAGE_TYPE::MoveLastToFrontOf(BPlusTreeInternalPage *recipient, const KeyType &middle_key) {
  // 本节点最后一个条目搬到 recipient 头部
  const int last = GetSize() - 1;
  for (int i = recipient->GetSize(); i > 1; i--) {
    recipient->array_[i] = recipient->array_[i - 1];
  }
  recipient->Element(1).first = middle_key;
  recipient->Element(1).second = recipient->Element(0).second;
  recipient->Element(0).second = Element(last).second;
  recipient->IncreaseSize(1);
  IncreaseSize(-1);
}

// valuetype for internalNode should be page id_t
template class BPlusTreeInternalPage<GenericKey<4>, page_id_t, GenericComparator<4>>;
template class BPlusTreeInternalPage<GenericKey<8>, page_id_t, GenericComparator<8>>;
template class BPlusTreeInternalPage<GenericKey<16>, page_id_t, GenericComparator<16>>;
template class BPlusTreeInternalPage<GenericKey<32>, page_id_t, GenericComparator<32>>;
template class BPlusTreeInternalPage<GenericKey<64>, page_id_t, GenericComparator<64>>;
}  // namespace bustub
