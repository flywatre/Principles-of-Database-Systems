/**
 * index_iterator.cpp
 */
#include <cassert>

#include "storage/index/index_iterator.h"

namespace bustub {

INDEX_TEMPLATE_ARGUMENTS
INDEXITERATOR_TYPE::IndexIterator() = default;

INDEX_TEMPLATE_ARGUMENTS
INDEXITERATOR_TYPE::IndexIterator(BufferPoolManager *bpm, Page *page, int index)
    : bpm_(bpm), page_(page), index_(index) {}

INDEX_TEMPLATE_ARGUMENTS
INDEXITERATOR_TYPE::~IndexIterator() {
  if (page_ != nullptr) {
    page_->RUnlatch();
    bpm_->UnpinPage(page_->GetPageId(), false);
    page_ = nullptr;
  }
}

INDEX_TEMPLATE_ARGUMENTS
auto INDEXITERATOR_TYPE::IsEnd() -> bool { return page_ == nullptr; }

INDEX_TEMPLATE_ARGUMENTS
auto INDEXITERATOR_TYPE::operator*() -> const MappingType & {
  auto *leaf = reinterpret_cast<LeafPage *>(page_->GetData());
  return leaf->ItemAt(index_);
}

INDEX_TEMPLATE_ARGUMENTS
auto INDEXITERATOR_TYPE::operator++() -> INDEXITERATOR_TYPE & {
  if (page_ == nullptr) {
    return *this;
  }
  auto *leaf = reinterpret_cast<LeafPage *>(page_->GetData());
  index_++;
  if (index_ < leaf->GetSize()) {
    return *this;
  }
  // 当前叶子遍历完，跳到下一个叶子
  const page_id_t next_id = leaf->GetNextPageId();
  page_->RUnlatch();
  bpm_->UnpinPage(page_->GetPageId(), false);
  page_ = nullptr;
  index_ = 0;
  if (next_id != INVALID_PAGE_ID) {
    Page *next = bpm_->FetchPage(next_id);
    if (next != nullptr) {
      next->RLatch();
      page_ = next;
    }
  }
  return *this;
}

INDEX_TEMPLATE_ARGUMENTS
auto INDEXITERATOR_TYPE::operator==(const IndexIterator &itr) const -> bool {
  if (page_ == nullptr || itr.page_ == nullptr) {
    return page_ == itr.page_;
  }
  return page_ == itr.page_ && index_ == itr.index_;
}

INDEX_TEMPLATE_ARGUMENTS
auto INDEXITERATOR_TYPE::operator!=(const IndexIterator &itr) const -> bool { return !(*this == itr); }

template class IndexIterator<GenericKey<4>, RID, GenericComparator<4>>;
template class IndexIterator<GenericKey<8>, RID, GenericComparator<8>>;
template class IndexIterator<GenericKey<16>, RID, GenericComparator<16>>;
template class IndexIterator<GenericKey<32>, RID, GenericComparator<32>>;
template class IndexIterator<GenericKey<64>, RID, GenericComparator<64>>;

}  // namespace bustub
