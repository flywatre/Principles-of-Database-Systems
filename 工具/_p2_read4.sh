#!/usr/bin/env bash
cd /root/bustub || exit 1
echo "=================== b_plus_tree_insert_test.cpp ==================="
tr -d '\r' < test/storage/b_plus_tree_insert_test.cpp | head -120
echo
echo "=================== 同名测试用的临时树（测试辅助）==================="
ls test/storage/ | head -20
echo
echo "=================== transaction.h 的 PageSet API ==================="
grep -nE 'AddIntoPageSet|GetPageSet|AddIntoDeletedPageSet|GetDeletedPageSet|class Transaction|isolation_level_|page_set_' src/include/concurrency/transaction.h | head -20
