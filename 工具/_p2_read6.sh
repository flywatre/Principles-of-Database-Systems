#!/usr/bin/env bash
cd /root/bustub || exit 1
echo "=== ScaleTestC1 全文 ==="
tr -d '\r' < test/storage/b_plus_tree_insert_test.cpp | sed -n '/ScaleTestC1/,/^}/p'
echo
echo "=== contention_test 关键部分 ==="
tr -d '\r' < test/storage/b_plus_tree_contention_test.cpp | sed -n '1,80p'
echo
echo "=== 所有测试里带显式 max_size 的树构造 ==="
grep -rn 'BPlusTree<.*>(.*,.*,.*,.*)' test/storage/b_plus_tree*.cpp | head
