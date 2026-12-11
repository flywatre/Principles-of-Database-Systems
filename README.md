# 数据库系统原理 · BusTub 实验（P1 缓冲池 + P2 B+ 树）

CMU 15-445 BusTub 课程的 **Project 1（缓冲池管理器）** 与 **Project 2（B+ 树索引）** 的完整实现与文档。

- P1：可扩展哈希表 + LRU-K 替换器 + 缓冲池管理器，让页面在内存与磁盘之间流动
- P2：B+ 树索引，支持插入、删除、点查询、范围扫描，并实现 latch crabbing 并发控制

## 完成情况

### 实验一（P1 缓冲池）

| 测试套件 | 用例数 | 结果 |
|---|---:|---|
| `extendible_hash_table_test` | 12 | ✅ |
| `lru_k_replacer_test` | 4 | ✅ |
| `buffer_pool_manager_instance_test` | 13 | ✅ |
| **合计** | **29** | **29 / 29** |

### 实验二（P2 B+ 树）

| 测试套件 | 用例数 | 结果 |
|---|---:|---|
| `b_plus_tree_insert_test` | 3 | ✅ |
| `b_plus_tree_delete_test` | 2 | ✅ |
| `b_plus_tree_concurrent_test` | 5 | ✅ |
| `b_plus_tree_contention_test` | 2 | ✅ |
| **合计** | **12** | **12 / 12** |

### 质量门禁

| 检查 | 结果 |
|---|---|
| `make format` | ✅ |
| `make check-lint` | ✅ 实现文件零告警 |
| `make check-clang-tidy-p1` / `-p2` | ✅ |
| AddressSanitizer（Debug 全程开启） | ✅ 无越界、无泄漏 |

## 运行截图

### 实验一

![一键运行结果](experiment%201/截图/01-一键运行结果.png)

![单元测试](experiment%201/截图/02-编译与单元测试.png)

### 实验二

![插入与删除测试](experiment%202/截图/01-插入与删除测试.png)

![并发与压力测试](experiment%202/截图/02-并发与压力测试.png)

![gdb 调试会话](experiment%202/截图/03-gdb调试会话.png)

## 目录结构

```
.
├── bustub/                  BusTub 源码（P1 + P2 已实现，可直接编译）
│
├── experiment 1/            实验一资料与文档
│   ├── 实验一指导文档.md     怎么做（算法讲解 + 逐函数流程 + 调试手册）
│   ├── 实验一设计文档.md     为什么这么做（并发策略、取舍）
│   ├── 实验一总结文档.md     复盘（测试结果、踩坑记录、改进方向）
│   ├── 截图/
│   └── *.pdf                课程材料
│
├── experiment 2/            实验二资料与文档
│   ├── 实验二指导文档.md
│   ├── 实验二设计文档.md
│   ├── 实验二总结文档.md
│   ├── 截图/                运行截图（3 张）
│   ├── P2_src.zip            10 个实现文件的源码包
│   └── Tutorial for Project2.pdf
│
├── 文档/                    环境搭建说明
├── 原始代码/                课程下发的初始骨架
├── 工具/                    构建、测试、截图辅助脚本
└── *.cmd                    Windows 一键入口
```

## 实验内容

### P1 · Extendible Hash Table

目录 + 桶的两级结构实现 `page_id → frame_id` 映射：

- 全局深度决定目录大小（`2^g` 个槽），局部深度决定桶的实际前缀
- 桶满时**先拆分再插入**，用循环处理"拆一次仍放不下"
- 仅当桶局部深度等于全局深度时才翻倍目录，否则只重分配兄弟指针

### P1 · LRU-K Replacer

按**后退 k-距离**淘汰，三层优先级：

| 优先级 | 候选 | 判据 |
|---|---|---|
| 1 | 访问次数 < k | 后退 k-距离视为 +∞ |
| 2 | 多个 +∞ | 第一次访问时间最早者 |
| 3 | 访问次数 ≥ k | 后退 k-距离最大者 |

### P1 · Buffer Pool Manager

`AcquireFrame()` 统一取帧路径（空闲链表 → 驱逐 → 脏页写回 → 摘页表 → 重置），
`NewPgImp` 与 `FetchPgImp` 共用，保证行为一致。全局锁保护元数据，五条不变量自检。

### P2 · B+ 树索引

- **页布局**：24 字节头 + 柔性数组；叶子页多 4 字节 `next_page_id` 串成链表
- **插入**：插入后 `size == max_size` 触发分裂，内部页把后半部分的首键上推，必要时逐级分裂、根分裂（树高 +1）
- **删除**：`size < min_size` 触发；优先向兄弟借，借不到则合并，内部页合并时父分隔键下沉
- **迭代器**：持有当前叶子的读锁与 pin，跨叶时先取新页再放旧页
- **并发**：自顶向下 latch crabbing —— 子节点"安全"（插入 `size < max_size-1`、删除 `size > min_size`）时释放全部祖先锁

## 构建与测试

环境要求：Linux 或 WSL2 下的 Ubuntu 20.04+，clang 15（或 gcc 11+），CMake 3.20+。

```bash
cd bustub
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)

# 实验一
./test/extendible_hash_table_test
./test/lru_k_replacer_test
./test/buffer_pool_manager_instance_test

# 实验二
./test/b_plus_tree_insert_test
./test/b_plus_tree_delete_test
./test/b_plus_tree_concurrent_test
./test/b_plus_tree_contention_test
```

单个用例：

```bash
./test/b_plus_tree_insert_test --gtest_filter='*ScaleTestC1'
```

## 开发环境

| 项目 | 配置 |
|---|---|
| 系统 | Ubuntu 22.04.5 LTS（WSL2） |
| 编译器 | clang 15.0.7 |
| 构建 | CMake 3.22.1，Debug + AddressSanitizer |
| 规范 | Google C++ Style（clang-format / clang-tidy） |

> 仓库不包含 WSL 虚拟磁盘与安装镜像（数 GB，超出 GitHub 限制）。
> 环境重建步骤见 `文档/Bustub实验环境配置指南.md`。

## 说明

- `bustub/` 下的代码为本人实现，用于课程实验。
- 各实验目录中的 PDF 为课程提供的学习资料，仅作个人存档。
- `原始代码/bustub_initial.zip` 为课程下发的初始骨架，保留用于对比与还原。

## 参考

- CMU 15-445/645 Database Systems, Fall 2022, Lecture 03–09
- [cmu-db/bustub](https://github.com/cmu-db/bustub)
- [AddressSanitizer 文档](https://clang.llvm.org/docs/AddressSanitizer.html)
