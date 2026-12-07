#!/usr/bin/env bash
cd /root/bustub || exit 1
echo "=== P2 相关源文件行数 ==="
for f in src/include/storage/page/b_plus_tree_page.h src/storage/page/b_plus_tree_page.cpp \
         src/include/storage/page/b_plus_tree_internal_page.h src/storage/page/b_plus_tree_internal_page.cpp \
         src/include/storage/page/b_plus_tree_leaf_page.h src/storage/page/b_plus_tree_leaf_page.cpp \
         src/include/storage/index/b_plus_tree.h src/storage/index/b_plus_tree.cpp \
         src/include/storage/index/index_iterator.h src/storage/index/index_iterator.cpp \
         src/include/storage/index/b_plus_tree_index.h src/storage/index/b_plus_tree_index.cpp; do
  [ -f "$f" ] && printf '  %-60s %4s 行\n' "$f" "$(wc -l < "$f")"
done

echo
echo "=== 未实现标记统计 ==="
grep -rn "TODO(P2)\|UNIMPLEMENTED\|UNREACHABLE" src/storage/page/b_plus_tree*.cpp src/storage/index/b_plus_tree*.cpp src/storage/index/index_iterator.cpp 2>/dev/null | wc -l

echo
echo "=== P2 测试文件与用例 ==="
for f in test/storage/b_plus_tree_insert_test.cpp test/storage/b_plus_tree_delete_test.cpp \
         test/storage/b_plus_tree_sequential_scale_test.cpp test/storage/b_plus_tree_concurrent_test.cpp \
         test/storage/b_plus_tree_contention_test.cpp; do
  [ -f "$f" ] || continue
  n=$(grep -cE '^TEST(_F)?\(' "$f")
  d=$(grep -c 'DISABLED_' "$f")
  printf '  %-52s 用例 %-3s 其中DISABLED %s\n' "$(basename $f)" "$n" "$d"
done

echo
echo "=== 各测试文件里的用例名 ==="
for f in test/storage/b_plus_tree_insert_test.cpp test/storage/b_plus_tree_delete_test.cpp \
         test/storage/b_plus_tree_sequential_scale_test.cpp test/storage/b_plus_tree_concurrent_test.cpp; do
  [ -f "$f" ] || continue
  echo "--- $(basename $f) ---"
  grep -oE 'TEST(_F)?\([A-Za-z0-9_]+, *[A-Za-z0-9_]+' "$f" | sed 's/^/    /'
done
