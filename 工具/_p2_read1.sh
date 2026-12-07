#!/usr/bin/env bash
cd /root/bustub || exit 1
for f in src/include/storage/page/b_plus_tree_page.h src/storage/page/b_plus_tree_page.cpp \
         src/include/storage/page/b_plus_tree_internal_page.h src/storage/page/b_plus_tree_internal_page.cpp \
         src/include/storage/page/b_plus_tree_leaf_page.h src/storage/page/b_plus_tree_leaf_page.cpp; do
  echo "=================== $f ==================="
  tr -d '\r' < "$f"
  echo
done
