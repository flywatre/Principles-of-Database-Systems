//===----------------------------------------------------------------------===//
//                         CMU-DB Project (15-445/645)
// Identification: src/page/b_plus_tree_page.cpp
//===----------------------------------------------------------------------===//

#include "storage/page/b_plus_tree_page.h"

namespace bustub {

auto BPlusTreePage::IsLeafPage() const -> bool { return page_type_ == IndexPageType::LEAF_PAGE; }

auto BPlusTreePage::IsRootPage() const -> bool { return parent_page_id_ == INVALID_PAGE_ID; }

void BPlusTreePage::SetPageType(IndexPageType page_type) { page_type_ = page_type; }

auto BPlusTreePage::GetSize() const -> int { return size_; }

void BPlusTreePage::SetSize(int size) { size_ = size; }

void BPlusTreePage::IncreaseSize(int amount) { size_ += amount; }

auto BPlusTreePage::GetMaxSize() const -> int { return max_size_; }

void BPlusTreePage::SetMaxSize(int size) { max_size_ = size; }

/** 根节点没有最小占用要求；其余节点至少半满。 */
auto BPlusTreePage::GetMinSize() const -> int {
  if (IsRootPage()) {
    return 1;
  }
  return max_size_ / 2;
}

auto BPlusTreePage::GetParentPageId() const -> page_id_t { return parent_page_id_; }

void BPlusTreePage::SetParentPageId(page_id_t parent_page_id) { parent_page_id_ = parent_page_id; }

auto BPlusTreePage::GetPageId() const -> page_id_t { return page_id_; }

void BPlusTreePage::SetPageId(page_id_t page_id) { page_id_ = page_id; }

void BPlusTreePage::SetLSN(lsn_t lsn) { lsn_ = lsn; }

}  // namespace bustub
