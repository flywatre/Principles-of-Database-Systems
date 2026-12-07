#!/usr/bin/env bash
cd /root/bustub || exit 1
for f in src/include/storage/index/b_plus_tree.h src/include/storage/index/index_iterator.h \
         src/storage/index/index_iterator.cpp src/include/storage/index/b_plus_tree_index.h; do
  echo "=================== $f ==================="
  tr -d '\r' < "$f"
  echo
done
