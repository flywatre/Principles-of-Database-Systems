#!/usr/bin/env bash
cd /root/bustub || exit 1
echo "=== contention_test 80-200 行 ==="
tr -d '\r' < test/storage/b_plus_tree_contention_test.cpp | sed -n '80,200p'
