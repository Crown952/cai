# DS2026 算法与数据结构课程实验

中国计量大学信息工程学院人工智能系《算法与数据结构》课程实验（2026）。

本仓库包含四个实验的 C++17 源码、四份按统一 Word 模板导出的 `report.pdf`，以及自编 `mystl` 数据结构库。仓库只保留源码、头文件、报告和演示小样本；大规模基准、外部排序数据、编译产物和运行输出均在本机，不提交到 Git。

## 目录结构

```text
DS2026/
|-- README.md
|-- mystl/
|   |-- vector.hpp          动态顺序表（连续存储）
|   |-- list.hpp            双向链表
|   |-- stack.hpp           顺序栈
|   |-- queue.hpp           链式队列
|   |-- bitset.hpp          动态位图
|   |-- binary_tree.hpp     二叉树节点与遍历
|   |-- graph.hpp           邻接矩阵图、BFS、Dijkstra
|   |-- bst.hpp             二叉搜索树
|   |-- avl_tree.hpp        AVL 树
|   |-- splay_tree.hpp      伸展树
|   |-- red_black_tree.hpp  红黑树
|   |-- b_tree.hpp          B 树（最小度参数化）
|   |-- hash_table.hpp      拉链法散列表
|   |-- skip_list.hpp       跳表
|   |-- binary_heap.hpp     完全二叉堆
|   |-- leftist_heap.hpp    左式堆
|   `-- sort.hpp            插入、希尔、快速、归并、堆排序
|-- exp/
|   |-- exp1/               main.cpp, report.pdf, data/expressions.txt
|   |-- exp2/               main.cpp, report.pdf, data/...
|   |-- exp3/               main.cpp, report.pdf, data/campus_map*.txt
|   `-- exp4/               main.cpp, report.pdf, data/readings_demo.txt, ...
`-- .gitignore
```

`exp/exp4/data/benchmark/` 与 `exp/exp4/data/external/` 为本地数据，已被 `.gitignore` 排除；解压课程数据包即可得到。`exp/exp4/output/` 是本地运行输出目录，同样不提交。

## 编译环境与命令

- 编译器：`g++ 16.2.0`（MinGW-w64，Windows 11），标准 `-std=c++17`，优化 `-O2`。
- 命令都在仓库根目录执行；Linux/macOS 将可执行文件名中的 `.exe` 去掉即可。
- 源码只依赖 C++ 标准库中的字符串、文件、计时、哈希和数学函数；容器与排序、图、树算法均调用 `mystl/` 中的自编实现，标准库仅用于核对结果和读写文件。

```bash
mkdir -p build
g++ -std=c++17 -O2 exp/exp1/main.cpp -o build/exp1.exe
g++ -std=c++17 -O2 exp/exp2/main.cpp -o build/exp2.exe
g++ -std=c++17 -O2 exp/exp3/main.cpp -o build/exp3.exe
g++ -std=c++17 -O2 exp/exp4/main.cpp -o build/exp4.exe

./build/exp1.exe --demo
./build/exp2.exe --demo
./build/exp3.exe --demo
./build/exp4.exe --demo
```

配置了 Makefile/IDE 的本地工程、`.o/.obj/.exe`、调试文件、`build/` 等均不进入仓库。

## 四个演示入口

### 实验一 表达式计算器

数据路径：`exp/exp1/data/expressions.txt`。

```bash
./build/exp1.exe --demo
./build/exp1.exe exp/exp1/data/expressions.txt
./build/exp1.exe --trace "2 + 3 * (4 - 1)"
```

无参数且标准输入为终端时，先打印内置演示，再进入交互模式；标准输入重定向时逐行读取表达式。支持多位整数、小数、空格、括号、二元 `+ - * /` 和可选的一元正负号。错误分类为“缺操作数或非法字符”“缺少运算符”“括号不匹配”“除零错误”“空表达式”。

### 实验二 Huffman 文本编解码

数据路径：`exp/exp2/data/training_letters.txt`、`tiny_aaabbc.txt`、`avalon_frequencies.txt`。

```bash
./build/exp2.exe --demo
./build/exp2.exe --corpus exp/exp2/data/tiny_aaabbc.txt --text exp/exp2/data/tiny_aaabbc.txt
./build/exp2.exe --corpus exp/exp2/data/training_letters.txt --text exp/exp2/data/tiny_aaabbc.txt
./build/exp2.exe --freq exp/exp2/data/avalon_frequencies.txt --text exp/exp2/data/tiny_aaabbc.txt
```

只统计 `A-Z`（大小写统一为小写），忽略其他字符；只把频数大于 0 的字母作为叶子。使用 `mystl::BinaryHeap` 作为完全二叉堆优先队列，`mystl::BinaryTree` 作为二叉树，`mystl::BitVector` 保存编码位串。堆比较规则为“权重小者优先；权重相同，先创建的节点优先”，因此同频字母的码字分配可能随建树顺序不同，但解码仍然正确。

输出依次为码表（`字母 频数 码字`）、编码位串、有效位数和过滤后的解码文本；空语料、单字母语料和码表未收录字母均有对应处理。

### 实验三 中国计量大学校园导航

数据路径：`exp/exp3/data/campus_map.txt`、`campus_map_unreachable.txt`。

```bash
./build/exp3.exe --demo
./build/exp3.exe --map exp/exp3/data/campus_map_unreachable.txt --demo
./build/exp3.exe --script commands.txt
printf "bfs 01 08\ndijkstra 01 08\ndistance 01 08 02\nclose 09 30\nbfs 08 01\nopen 09 30\nquit\n" | ./build/exp3.exe
```

查询命令：

- `bfs 起 终`：邻接矩阵上的 BFS，最少路段数。
- `dijkstra 起 终` 或 `distance 起 终`：邻接矩阵上的 Dijkstra，最短距离。
- `distance 起 终 经停` 或 `via 起 经停 终`：两段 Dijkstra 相接，经停点只输出一次。
- `close 一端 另一端` / `open 一端 另一端`：关闭/恢复一条双向道路。
- `help`、`quit`。

图使用 `mystl::MatrixGraph` 邻接矩阵，BFS 使用 `mystl::Queue`。无效编号、同点查询、道路不存在和不可达均有提示。

### 实验四 百万条计量检测记录排序

数据路径：`exp/exp4/data/readings_demo.txt`，以及本地的 `benchmark/*.txt`、`external/*.txt`。

```bash
./build/exp4.exe --demo
./build/exp4.exe --summary exp/exp4/data/benchmark/random_1000000.txt
./build/exp4.exe --sort quick exp/exp4/data/benchmark/random_1000000.txt --export exp/exp4/output/sorted_1000000.txt
./build/exp4.exe --benchmark
```

- `--demo`：对 8 条记录用希尔排序，逐趟打印绝对误差序列，再输出完整有序清单、分位数/超差摘要，并导出 `exp/exp4/output/sorted_demo.txt`。
- `--benchmark`：对 1 万、10 万、100 万三个规模的乱序、近乎有序、按工位分段有序共九份数据，运行希尔、快速、归并、堆排序；1 万规模另运行直接插入排序。每组独立复制原始序列、计时三次取中位数，比较次数、移动次数和辅助空间一并输出。
- `--sort`：指定算法排序并可选导出完整清单，输出仍为“首行记录数，其余每行编号 工位 带符号误差”。

绝对误差按 `|误差|` 比较，允许相等记录任意次序。目标记录数为 `n` 时，`p` 分位数取升序第 `ceil(p*n)` 项（1 起始）；超差判定为绝对误差严格大于 100 μm。

## `mystl` 自编库

| 类别 | 实现 | 说明 |
| --- | --- | --- |
| 线性表 | `Vector`、`List` | `Vector` 手写分配、扩容、搬移与析构；`List` 带哨兵双向链表 |
| 受限线性表 | `Stack`、`Queue` | 栈基于 `Vector`；队列基于 `List` |
| 位图 | `BitVector` | 每 8 位一字节，按位追加、读取、计数 |
| 树 | `BinaryTree`、`BST`、`AVLTree`、`SplayTree`、`RedBlackTree`、`BTree` | 二叉树节点工厂与遍历；四类搜索树和参数化 B 树 |
| 图 | `MatrixGraph` | 邻接矩阵、双向边封锁/恢复、BFS、Dijkstra、前驱还原路径 |
| 字典 | `HashTable`、`SkipList` | 拉链法散列表（自动扩容）；多层跳表 |
| 优先队列 | `BinaryHeap`、`LeftistHeap` | 完全二叉堆、左式堆，比较器可配置 |
| 排序 | `insertion_sort`、`shell_sort`、`quick_sort`、`merge_sort`、`heap_sort` | 统一 `SortStats` 统计比较/移动次数；希尔增量 2^k-1 |

`mystl` 的容器不使用 `std::vector`、`std::list`、`std::stack` 等标准容器；`BitVector` 的字节数组也使用自编 `Vector`。

## 验证摘要

- 实验一：8 条演示输入依次输出 `11、1、11、除零错误、括号不匹配、缺操作数或非法字符、缺操作数或非法字符、-14`。
- 实验二：`aaabbc` 的频数为 3、2、1，码表为 `a/0、b/11、c/10`，编码 9 位，解码恢复 `aaabbc`；单字母 `aaaa` 编码 `00`；Avalon 频数合计 6,801，按频数加权全文载荷 28,550 位；`Dream!` 编码 21 位并解码为 `dream`。
- 实验三：BFS `01→08` 为 2 段 440 米；Dijkstra 为 3 段 310 米；经停 02 为 5 段 385 米；关闭 09-30 后改走 01-06-08 为 440 米，恢复后回到 310 米；反向查询同样正确；不可达测试图 `01→15` 提示不可达。
- 实验四：8 条演示数据的希尔排序三趟绝对误差序列为 `4 1 7 2 6 3 5 8`、`2 1 3 4 6 7 5 8`、`1 2 3 4 5 6 7 8`；摘要 `P50=4 P95=8 P99=8 MAX=8 OUT=0`。100 万条乱序数据摘要 `P50=41 P95=115 P99=156 MAX=1332 OUT=88122`，与课程参考值一致。

## 实验报告

四份 `report.pdf` 均按人工智能系统一 Word 模板撰写，只保留说明关键思路的核心代码片段，未粘贴完整源文件。封面信息为：班级 `25智能3`，学号 `2500305303`，姓名 `王树才`。

## 提交检查

- 只跟踪 `.cpp`、`.hpp`、`.md`、`report.pdf` 和演示小样本数据。
- 不跟踪 `build/`、`exp/exp4/output/`、`exp/exp4/data/benchmark/`、`exp/exp4/data/external/`。
- 不跟踪任何 IDE 工程、工程压缩包、`.o/.obj/.exe`、调试信息和链接中间文件。
