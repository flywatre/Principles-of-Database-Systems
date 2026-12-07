#!/usr/bin/env bash
cd /root/bustub || exit 1
echo "=== delete_test 前 90 行 ==="
tr -d '\r' < test/storage/b_plus_tree_delete_test.cpp | sed -n '20,90p'
echo
echo "=== concurrent_test 里的树构造与线程用法 ==="
grep -nE 'BPlusTree<|BufferPoolManagerInstance|std::thread|Insert\(|Remove\(|GetValue\(|Begin\(|Iterator' test/storage/b_plus_tree_concurrent_test.cpp | head -30
echo
echo "=== concurrent_test 的 MixTest ==="
tr -d '\r' < test/storage/b_plus_tree_concurrent_test.cpp | sed -n '/MixTest/,/^}/p' | head -60
