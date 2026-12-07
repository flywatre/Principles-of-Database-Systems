#include <string>

#include "common/exception.h"
#include "common/logger.h"
#include "common/rid.h"
#include "storage/index/b_plus_tree.h"
#include "storage/page/header_page.h"

namespace bustub {

INDEX_TEMPLATE_ARGUMENTS
BPLUSTREE_TYPE::BPlusTree(std::string name, BufferPoolManager *buffer_pool_manager, const KeyComparator &comparator,
                          int leaf_max_size, int internal_max_size)
    : index_name_(std::move(name)),
      root_page_id_(INVALID_PAGE_ID),
      buffer_pool_manager_(buffer_pool_manager),
      comparator_(comparator),
      leaf_max_size_(leaf_max_size),
      internal_max_size_(internal_max_size) {}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::IsEmpty() const -> bool { return root_page_id_.load() == INVALID_PAGE_ID; }

/*****************************************************************************
 * 锁与路径管理
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::IsSafe(BPlusTreePage *node, Operation op) -> bool {
  if (op == Operation::READ) {
    return true;
  }
  if (op == Operation::INSERT) {
    // 插入后仍不会达到 max_size 才安全（插入后 size==max_size 就要分裂）
    return node->GetSize() < node->GetMaxSize() - 1;
  }
  // 删除：超过半满就不会合并/借
  return node->GetSize() > node->GetMinSize();
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::ReleaseAllPages(Transaction *txn, Operation op) {
  if (txn == nullptr) {
    return;
  }
  auto set = txn->GetPageSet();
  while (!set->empty()) {
    Page *page = set->front();
    set->pop_front();
    if (op == Operation::READ) {
      page->RUnlatch();
    } else {
      page->WUnlatch();
    }
    buffer_pool_manager_->UnpinPage(page->GetPageId(), op != Operation::READ);
  }
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::IndexInPageSet(Transaction *txn, page_id_t page_id) -> int {
  auto set = txn->GetPageSet();
  for (size_t i = 0; i < set->size(); i++) {
    if ((*set)[i]->GetPageId() == page_id) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::RemoveFromPageSet(Transaction *txn, page_id_t page_id) {
  auto set = txn->GetPageSet();
  for (auto it = set->begin(); it != set->end(); ++it) {
    if ((*it)->GetPageId() == page_id) {
      set->erase(it);
      return;
    }
  }
}

/*****************************************************************************
 * 遍历
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::FindLeafPageWrite(const KeyType &key, Operation op, Transaction *txn, bool left_most) -> Page * {
  Page *page = nullptr;
  while (true) {
    const page_id_t root_id = root_page_id_.load();
    if (root_id == INVALID_PAGE_ID) {
      return nullptr;
    }
    page = buffer_pool_manager_->FetchPage(root_id);
    if (page == nullptr) {
      return nullptr;
    }
    page->WLatch();
    // 期间根可能已被别的线程替换，重新确认
    if (root_page_id_.load() == root_id) {
      break;
    }
    page->WUnlatch();
    buffer_pool_manager_->UnpinPage(root_id, false);
  }

  txn->AddIntoPageSet(page);
  auto *node = reinterpret_cast<BPlusTreePage *>(page->GetData());
  while (!node->IsLeafPage()) {
    auto *internal = reinterpret_cast<InternalPage *>(node);
    const page_id_t child_id = left_most ? internal->ValueAt(0) : internal->Lookup(key, comparator_);
    Page *child = buffer_pool_manager_->FetchPage(child_id);
    if (child == nullptr) {
      return page;
    }
    child->WLatch();
    auto *child_node = reinterpret_cast<BPlusTreePage *>(child->GetData());
    if (IsSafe(child_node, op)) {
      // 子树安全，祖先的锁可以全部放掉（latch crabbing）
      ReleaseAllPages(txn, op);
    }
    txn->AddIntoPageSet(child);
    page = child;
    node = child_node;
  }
  return page;
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::FindLeafPageRead(const KeyType &key, bool left_most) -> Page * {
  while (true) {
    const page_id_t root_id = root_page_id_.load();
    if (root_id == INVALID_PAGE_ID) {
      return nullptr;
    }
    Page *page = buffer_pool_manager_->FetchPage(root_id);
    if (page == nullptr) {
      return nullptr;
    }
    page->RLatch();
    if (root_page_id_.load() != root_id) {
      page->RUnlatch();
      buffer_pool_manager_->UnpinPage(root_id, false);
      continue;
    }
    auto *node = reinterpret_cast<BPlusTreePage *>(page->GetData());
    while (!node->IsLeafPage()) {
      auto *internal = reinterpret_cast<InternalPage *>(node);
      const page_id_t child_id = left_most ? internal->ValueAt(0) : internal->Lookup(key, comparator_);
      Page *child = buffer_pool_manager_->FetchPage(child_id);
      if (child == nullptr) {
        page->RUnlatch();
        buffer_pool_manager_->UnpinPage(page->GetPageId(), false);
        return nullptr;
      }
      child->RLatch();
      page->RUnlatch();
      buffer_pool_manager_->UnpinPage(page->GetPageId(), false);
      page = child;
      node = reinterpret_cast<BPlusTreePage *>(page->GetData());
    }
    return page;
  }
}

/*****************************************************************************
 * SEARCH
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::GetValue(const KeyType &key, std::vector<ValueType> *result, Transaction *transaction) -> bool {
  Page *page = FindLeafPageRead(key, false);
  if (page == nullptr) {
    return false;
  }
  auto *leaf = reinterpret_cast<LeafPage *>(page->GetData());
  const int idx = leaf->KeyIndex(key, comparator_);
  const bool found = idx < leaf->GetSize() && comparator_(leaf->KeyAt(idx), key) == 0;
  if (found && result != nullptr) {
    result->push_back(leaf->ValueAt(idx));
  }
  page->RUnlatch();
  buffer_pool_manager_->UnpinPage(page->GetPageId(), false);
  return found;
}

/*****************************************************************************
 * INSERTION
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::StartNewTree(const KeyType &key, const ValueType &value) {
  page_id_t page_id;
  Page *page = buffer_pool_manager_->NewPage(&page_id);
  if (page == nullptr) {
    return;
  }
  auto *leaf = reinterpret_cast<LeafPage *>(page->GetData());
  leaf->Init(page_id, INVALID_PAGE_ID, leaf_max_size_);
  leaf->Insert(key, value, comparator_);
  root_page_id_.store(page_id);
  UpdateRootPageId(1);
  buffer_pool_manager_->UnpinPage(page_id, true);
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::SplitLeaf(Page *leaf_page) -> Page * {
  page_id_t new_id;
  Page *new_page = buffer_pool_manager_->NewPage(&new_id);
  auto *leaf = reinterpret_cast<LeafPage *>(leaf_page->GetData());
  auto *new_leaf = reinterpret_cast<LeafPage *>(new_page->GetData());
  new_leaf->Init(new_id, leaf->GetParentPageId(), leaf_max_size_);
  leaf->MoveHalfTo(new_leaf);
  return new_page;
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::SplitInternal(Page *node_page) -> Page * {
  page_id_t new_id;
  Page *new_page = buffer_pool_manager_->NewPage(&new_id);
  auto *node = reinterpret_cast<InternalPage *>(node_page->GetData());
  auto *new_node = reinterpret_cast<InternalPage *>(new_page->GetData());
  new_node->Init(new_id, node->GetParentPageId(), internal_max_size_);
  node->MoveHalfTo(new_node);
  return new_page;
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::Insert(const KeyType &key, const ValueType &value, Transaction *transaction) -> bool {
  if (root_page_id_.load() == INVALID_PAGE_ID) {
    std::unique_lock<std::mutex> lock(root_latch_);
    if (root_page_id_.load() == INVALID_PAGE_ID) {
      StartNewTree(key, value);
      return true;
    }
  }

  Page *leaf_page = FindLeafPageWrite(key, Operation::INSERT, transaction);
  if (leaf_page == nullptr) {
    return false;
  }
  auto *leaf = reinterpret_cast<LeafPage *>(leaf_page->GetData());
  if (leaf->Insert(key, value, comparator_) < 0) {
    ReleaseAllPages(transaction, Operation::INSERT);
    return false;  // 唯一键冲突
  }

  if (leaf->GetSize() == leaf->GetMaxSize()) {
    Page *node_page = leaf_page;
    while (true) {
      auto *node = reinterpret_cast<BPlusTreePage *>(node_page->GetData());
      Page *new_page = node->IsLeafPage() ? SplitLeaf(node_page) : SplitInternal(node_page);
      auto *new_node = reinterpret_cast<BPlusTreePage *>(new_page->GetData());
      const KeyType up_key = node->IsLeafPage()
                                 ? reinterpret_cast<LeafPage *>(new_page->GetData())->KeyAt(0)
                                 : reinterpret_cast<InternalPage *>(new_page->GetData())->KeyAt(0);

      if (node->IsRootPage()) {
        page_id_t new_root_id;
        Page *root_page = buffer_pool_manager_->NewPage(&new_root_id);
        auto *new_root = reinterpret_cast<InternalPage *>(root_page->GetData());
        const page_id_t root_parent_id = INVALID_PAGE_ID;  // 根没有父节点
        new_root->Init(new_root_id, root_parent_id, internal_max_size_);
        new_root->PopulateNewRoot(node_page->GetPageId(), up_key, new_page->GetPageId());
        node->SetParentPageId(new_root_id);
        new_node->SetParentPageId(new_root_id);
        root_page_id_.store(new_root_id);
        UpdateRootPageId(0);
        buffer_pool_manager_->UnpinPage(new_root_id, true);
        buffer_pool_manager_->UnpinPage(new_page->GetPageId(), true);
        break;
      }

      const int pos = IndexInPageSet(transaction, node_page->GetPageId());
      if (pos <= 0) {
        buffer_pool_manager_->UnpinPage(new_page->GetPageId(), true);  // 防御：释放孤儿页
        break;
      }
      Page *parent_page = (*transaction->GetPageSet())[pos - 1];
      auto *parent = reinterpret_cast<InternalPage *>(parent_page->GetData());
      parent->InsertNodeAfter(node_page->GetPageId(), up_key, new_page->GetPageId());
      new_node->SetParentPageId(parent_page->GetPageId());
      buffer_pool_manager_->UnpinPage(new_page->GetPageId(), true);

      if (parent->GetSize() < parent->GetMaxSize()) {
        break;
      }
      node_page = parent_page;  // 父节点也满了，继续向上分裂
    }
  }

  ReleaseAllPages(transaction, Operation::INSERT);
  return true;
}

/*****************************************************************************
 * REMOVE
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::CoalesceOrRedistribute(Page *node_page, Transaction *txn) {
  while (true) {
    auto *node = reinterpret_cast<BPlusTreePage *>(node_page->GetData());

    /* ---------- 根节点 ---------- */
    if (node->IsRootPage()) {
      if (node->IsLeafPage()) {
        if (node->GetSize() == 0) {
          root_page_id_.store(INVALID_PAGE_ID);
          RemoveFromPageSet(txn, node_page->GetPageId());
          node_page->WUnlatch();
          buffer_pool_manager_->UnpinPage(node_page->GetPageId(), true);
          buffer_pool_manager_->DeletePage(node_page->GetPageId());
        }
        return;
      }
      // 内部根只剩一个孩子 → 孩子升为根
      if (node->GetSize() == 1) {
        auto *internal = reinterpret_cast<InternalPage *>(node);
        const page_id_t child_id = internal->ValueAt(0);
        Page *child_page = buffer_pool_manager_->FetchPage(child_id);
        if (child_page != nullptr) {
          // 孩子可能就在本次下行的路径上、已被本线程持有写锁，重复加锁会 EDEADLK
          const bool already_latched = IndexInPageSet(txn, child_id) >= 0;
          if (!already_latched) {
            child_page->WLatch();
          }
          reinterpret_cast<BPlusTreePage *>(child_page->GetData())->SetParentPageId(INVALID_PAGE_ID);
          if (!already_latched) {
            child_page->WUnlatch();
          }
          buffer_pool_manager_->UnpinPage(child_id, true);
        }
        root_page_id_.store(child_id);
        UpdateRootPageId(0);
        RemoveFromPageSet(txn, node_page->GetPageId());
        node_page->WUnlatch();
        buffer_pool_manager_->UnpinPage(node_page->GetPageId(), true);
        buffer_pool_manager_->DeletePage(node_page->GetPageId());
      }
      return;
    }

    /* ---------- 非根节点 ---------- */
    const int pos = IndexInPageSet(txn, node_page->GetPageId());
    if (pos <= 0) {
      return;
    }
    Page *parent_page = (*txn->GetPageSet())[pos - 1];
    auto *parent = reinterpret_cast<InternalPage *>(parent_page->GetData());
    const int index = parent->ValueIndex(node_page->GetPageId());
    if (index < 0) {
      fprintf(stderr, "[DBG] ValueIndex(%d) < 0 in parent %d (size %d)\n", node_page->GetPageId(),
              parent_page->GetPageId(), parent->GetSize());
      return;
    }
    const int sib_index = (index > 0) ? index - 1 : index + 1;
    if (parent->ValueAt(sib_index) == node_page->GetPageId()) {
      fprintf(stderr, "[DBG] sibling == self: node %d parent %d index %d size %d\n", node_page->GetPageId(),
              parent_page->GetPageId(), index, parent->GetSize());
      return;
    }
    Page *sib_page = buffer_pool_manager_->FetchPage(parent->ValueAt(sib_index));
    if (sib_page == nullptr) {
      return;
    }
    const bool sib_already_latched = IndexInPageSet(txn, sib_page->GetPageId()) >= 0;
    if (!sib_already_latched) {
      sib_page->WLatch();
    }
    auto *sib = reinterpret_cast<BPlusTreePage *>(sib_page->GetData());
    const bool sib_is_left = sib_index < index;

    /* ---------- 兄弟有余量：借一个 ---------- */
    if (sib->GetSize() > sib->GetMinSize()) {
      if (node->IsLeafPage()) {
        auto *leaf = reinterpret_cast<LeafPage *>(node);
        auto *sib_leaf = reinterpret_cast<LeafPage *>(sib);
        if (sib_is_left) {
          sib_leaf->MoveLastToFrontOf(leaf);
          parent->SetKeyAt(index, leaf->KeyAt(0));
        } else {
          sib_leaf->MoveFirstToEndOf(leaf);
          parent->SetKeyAt(index + 1, sib_leaf->KeyAt(0));
        }
      } else {
        auto *inode = reinterpret_cast<InternalPage *>(node);
        auto *sib_in = reinterpret_cast<InternalPage *>(sib);
        if (sib_is_left) {
          const KeyType mid = parent->KeyAt(index);
          const KeyType new_sep = sib_in->KeyAt(sib_in->GetSize() - 1);
          sib_in->MoveLastToFrontOf(inode, mid);
          parent->SetKeyAt(index, new_sep);
        } else {
          const KeyType mid = parent->KeyAt(index + 1);
          const KeyType new_sep = sib_in->KeyAt(1);
          sib_in->MoveFirstToEndOf(inode, mid);
          parent->SetKeyAt(index + 1, new_sep);
        }
      }
      if (!sib_already_latched) {
        sib_page->WUnlatch();
      }
      buffer_pool_manager_->UnpinPage(sib_page->GetPageId(), true);
      return;
    }

    /* ---------- 兄弟也快空了：合并 ---------- */
    if (sib_is_left) {
      if (node->IsLeafPage()) {
        reinterpret_cast<LeafPage *>(node)->MoveAllTo(reinterpret_cast<LeafPage *>(sib));
      } else {
        reinterpret_cast<InternalPage *>(node)->MoveAllTo(reinterpret_cast<InternalPage *>(sib), parent->KeyAt(index));
      }
      parent->Remove(index);
      RemoveFromPageSet(txn, node_page->GetPageId());
      node_page->WUnlatch();
      buffer_pool_manager_->UnpinPage(node_page->GetPageId(), true);
      buffer_pool_manager_->DeletePage(node_page->GetPageId());
      if (!sib_already_latched) {
        sib_page->WUnlatch();
      }
      buffer_pool_manager_->UnpinPage(sib_page->GetPageId(), true);
    } else {
      if (node->IsLeafPage()) {
        reinterpret_cast<LeafPage *>(sib)->MoveAllTo(reinterpret_cast<LeafPage *>(node));
      } else {
        reinterpret_cast<InternalPage *>(sib)->MoveAllTo(reinterpret_cast<InternalPage *>(node),
                                                          parent->KeyAt(index + 1));
      }
      parent->Remove(index + 1);
      if (!sib_already_latched) {
        sib_page->WUnlatch();
      }
      buffer_pool_manager_->UnpinPage(sib_page->GetPageId(), true);
      buffer_pool_manager_->DeletePage(sib_page->GetPageId());
    }

    node_page = parent_page;  // 父节点可能也不够了
  }
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::Remove(const KeyType &key, Transaction *transaction) {
  if (root_page_id_.load() == INVALID_PAGE_ID) {
    return;
  }
  Page *leaf_page = FindLeafPageWrite(key, Operation::DELETE, transaction);
  if (leaf_page == nullptr) {
    return;
  }
  auto *leaf = reinterpret_cast<LeafPage *>(leaf_page->GetData());
  if (!leaf->Remove(key, comparator_)) {
    ReleaseAllPages(transaction, Operation::DELETE);
    return;
  }
  if (leaf->GetSize() >= leaf->GetMinSize()) {
    ReleaseAllPages(transaction, Operation::DELETE);
    return;
  }
  CoalesceOrRedistribute(leaf_page, transaction);
  ReleaseAllPages(transaction, Operation::DELETE);
}

/*****************************************************************************
 * INDEX ITERATOR
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::Begin() -> INDEXITERATOR_TYPE {
  Page *page = FindLeafPageRead(KeyType(), true);
  if (page == nullptr) {
    return End();
  }
  auto *leaf = reinterpret_cast<LeafPage *>(page->GetData());
  if (leaf->GetSize() == 0) {
    page->RUnlatch();
    buffer_pool_manager_->UnpinPage(page->GetPageId(), false);
    return End();
  }
  return INDEXITERATOR_TYPE(buffer_pool_manager_, page, 0);
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::Begin(const KeyType &key) -> INDEXITERATOR_TYPE {
  Page *page = FindLeafPageRead(key, false);
  while (page != nullptr) {
    auto *leaf = reinterpret_cast<LeafPage *>(page->GetData());
    const int idx = leaf->KeyIndex(key, comparator_);
    if (idx < leaf->GetSize()) {
      return INDEXITERATOR_TYPE(buffer_pool_manager_, page, idx);
    }
    const page_id_t next_id = leaf->GetNextPageId();
    page->RUnlatch();
    buffer_pool_manager_->UnpinPage(page->GetPageId(), false);
    if (next_id == INVALID_PAGE_ID) {
      return End();
    }
    page = buffer_pool_manager_->FetchPage(next_id);
    if (page != nullptr) {
      page->RLatch();
    }
    // 下一轮继续判断（新叶子可能为空）
  }
  return End();
}

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::End() -> INDEXITERATOR_TYPE { return INDEXITERATOR_TYPE(); }

INDEX_TEMPLATE_ARGUMENTS
auto BPLUSTREE_TYPE::GetRootPageId() -> page_id_t { return root_page_id_.load(); }

/*****************************************************************************
 * UTILITIES AND DEBUG
 *****************************************************************************/
INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::UpdateRootPageId(int insert_record) {
  const page_id_t root_id = root_page_id_.load();
  if (root_id == INVALID_PAGE_ID) {
    return;  // HeaderPage 不允许写入无效根
  }
  auto *header_page = static_cast<HeaderPage *>(buffer_pool_manager_->FetchPage(HEADER_PAGE_ID));
  if (header_page == nullptr) {
    return;
  }
  if (insert_record != 0) {
    if (!header_page->InsertRecord(index_name_, root_id)) {
      header_page->UpdateRecord(index_name_, root_id);
    }
  } else {
    header_page->UpdateRecord(index_name_, root_id);
  }
  buffer_pool_manager_->UnpinPage(HEADER_PAGE_ID, true);
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::InsertFromFile(const std::string &file_name, Transaction *transaction) {
  int64_t key;
  std::ifstream input(file_name);
  while (input) {
    input >> key;
    KeyType index_key;
    index_key.SetFromInteger(key);
    RID rid(key);
    Insert(index_key, rid, transaction);
  }
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::RemoveFromFile(const std::string &file_name, Transaction *transaction) {
  int64_t key;
  std::ifstream input(file_name);
  while (input) {
    input >> key;
    KeyType index_key;
    index_key.SetFromInteger(key);
    Remove(index_key, transaction);
  }
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::Draw(BufferPoolManager *bpm, const std::string &outf) {
  if (IsEmpty()) {
    LOG_WARN("Draw an empty tree");
    return;
  }
  std::ofstream out(outf);
  out << "digraph G {" << std::endl;
  ToGraph(reinterpret_cast<BPlusTreePage *>(bpm->FetchPage(root_page_id_.load())->GetData()), bpm, out);
  out << "}" << std::endl;
  out.flush();
  out.close();
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::Print(BufferPoolManager *bpm) {
  if (IsEmpty()) {
    LOG_WARN("Print an empty tree");
    return;
  }
  ToString(reinterpret_cast<BPlusTreePage *>(bpm->FetchPage(root_page_id_.load())->GetData()), bpm);
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::ToGraph(BPlusTreePage *page, BufferPoolManager *bpm, std::ofstream &out) const {
  std::string leaf_prefix("LEAF_");
  std::string internal_prefix("INT_");
  if (page->IsLeafPage()) {
    auto *leaf = reinterpret_cast<LeafPage *>(page);
    out << leaf_prefix << leaf->GetPageId();
    out << "[shape=plain color=green ";
    out << "label=<<TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"0\" CELLPADDING=\"4\">\n";
    out << "<TR><TD COLSPAN=\"" << leaf->GetSize() << "\">P=" << leaf->GetPageId() << "</TD></TR>\n";
    out << "<TR><TD COLSPAN=\"" << leaf->GetSize() << "\">"
        << "max_size=" << leaf->GetMaxSize() << ",min_size=" << leaf->GetMinSize() << ",size=" << leaf->GetSize()
        << "</TD></TR>\n";
    out << "<TR>";
    for (int i = 0; i < leaf->GetSize(); i++) {
      out << "<TD>" << leaf->KeyAt(i) << "</TD>\n";
    }
    out << "</TR>";
    out << "</TABLE>>];\n";
    if (leaf->GetNextPageId() != INVALID_PAGE_ID) {
      out << leaf_prefix << leaf->GetPageId() << " -> " << leaf_prefix << leaf->GetNextPageId() << ";\n";
      out << "{rank=same " << leaf_prefix << leaf->GetPageId() << " " << leaf_prefix << leaf->GetNextPageId() << "};\n";
    }
    if (leaf->GetParentPageId() != INVALID_PAGE_ID) {
      out << internal_prefix << leaf->GetParentPageId() << ":p" << leaf->GetPageId() << " -> " << leaf_prefix
          << leaf->GetPageId() << ";\n";
    }
  } else {
    auto *inner = reinterpret_cast<InternalPage *>(page);
    out << internal_prefix << inner->GetPageId();
    out << "[shape=plain color=pink ";
    out << "label=<<TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"0\" CELLPADDING=\"4\">\n";
    out << "<TR><TD COLSPAN=\"" << inner->GetSize() << "\">P=" << inner->GetPageId() << "</TD></TR>\n";
    out << "<TR><TD COLSPAN=\"" << inner->GetSize() << "\">"
        << "max_size=" << inner->GetMaxSize() << ",min_size=" << inner->GetMinSize() << ",size=" << inner->GetSize()
        << "</TD></TR>\n";
    out << "<TR>";
    for (int i = 0; i < inner->GetSize(); i++) {
      out << "<TD PORT=\"p" << inner->ValueAt(i) << "\">";
      if (i > 0) {
        out << inner->KeyAt(i);
      } else {
        out << " ";
      }
      out << "</TD>\n";
    }
    out << "</TR>";
    out << "</TABLE>>];\n";
    if (inner->GetParentPageId() != INVALID_PAGE_ID) {
      out << internal_prefix << inner->GetParentPageId() << ":p" << inner->GetPageId() << " -> " << internal_prefix
          << inner->GetPageId() << ";\n";
    }
    for (int i = 0; i < inner->GetSize(); i++) {
      auto child_page = reinterpret_cast<BPlusTreePage *>(bpm->FetchPage(inner->ValueAt(i))->GetData());
      ToGraph(child_page, bpm, out);
      if (i > 0) {
        auto sibling_page = reinterpret_cast<BPlusTreePage *>(bpm->FetchPage(inner->ValueAt(i - 1))->GetData());
        if (!sibling_page->IsLeafPage() && !child_page->IsLeafPage()) {
          out << "{rank=same " << internal_prefix << sibling_page->GetPageId() << " " << internal_prefix
              << child_page->GetPageId() << "};\n";
        }
        bpm->UnpinPage(sibling_page->GetPageId(), false);
      }
    }
  }
  bpm->UnpinPage(page->GetPageId(), false);
}

INDEX_TEMPLATE_ARGUMENTS
void BPLUSTREE_TYPE::ToString(BPlusTreePage *page, BufferPoolManager *bpm) const {
  if (page->IsLeafPage()) {
    auto *leaf = reinterpret_cast<LeafPage *>(page);
    std::cout << "Leaf Page: " << leaf->GetPageId() << " parent: " << leaf->GetParentPageId()
              << " next: " << leaf->GetNextPageId() << std::endl;
    for (int i = 0; i < leaf->GetSize(); i++) {
      std::cout << leaf->KeyAt(i) << ",";
    }
    std::cout << std::endl;
    std::cout << std::endl;
  } else {
    auto *internal = reinterpret_cast<InternalPage *>(page);
    std::cout << "Internal Page: " << internal->GetPageId() << " parent: " << internal->GetParentPageId() << std::endl;
    for (int i = 0; i < internal->GetSize(); i++) {
      std::cout << internal->KeyAt(i) << ": " << internal->ValueAt(i) << ",";
    }
    std::cout << std::endl;
    std::cout << std::endl;
    for (int i = 0; i < internal->GetSize(); i++) {
      ToString(reinterpret_cast<BPlusTreePage *>(bpm->FetchPage(internal->ValueAt(i))->GetData()), bpm);
    }
  }
  bpm->UnpinPage(page->GetPageId(), false);
}

template class BPlusTree<GenericKey<4>, RID, GenericComparator<4>>;
template class BPlusTree<GenericKey<8>, RID, GenericComparator<8>>;
template class BPlusTree<GenericKey<16>, RID, GenericComparator<16>>;
template class BPlusTree<GenericKey<32>, RID, GenericComparator<32>>;
template class BPlusTree<GenericKey<64>, RID, GenericComparator<64>>;

}  // namespace bustub
