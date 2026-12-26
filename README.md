# Graph Algorithms Library

C++17 头文件式图算法库，收录《问题求解三》课程中的主要图算法，无第三方依赖。

[快速开始](#快速开始) · [构建与测试](#构建与测试) · [项目结构](#项目结构) · [数据结构](#数据结构) · [算法](#算法) · [接口约定](#接口约定)

## 快速开始

将 `include/` 加入头文件搜索路径，使用单个算法头文件或统一入口 `graph_algorithms.hpp`。

```cpp
#include "dijkstra.hpp"

#include <iostream>

int main()
{
    Graph graph(3);
    graph.add_edge(1, 2, 2);
    graph.add_edge(2, 3, 3);
    graph.add_edge(1, 3, 10);

    auto result = Dijkstra::run(graph, 1);
    std::cout << result.dist[3] << '\n'; // 5
}
```

在仓库根目录编译示例：`g++ -std=c++17 -I include examples/basic_usage.cpp -o basic_usage`。
更多用法见 [基本示例](examples/basic_usage.cpp) 和 [最大流示例](examples/flow_usage.cpp)。

## 构建与测试

要求支持 C++17 的 GCC 或 Clang。以下命令在仓库根目录执行。

### Linux

需要 GNU Make 和 C++ 编译器；Ubuntu / Debian 可通过 `sudo apt-get install g++ make` 安装。

```bash
make          # 增量编译测试和示例
make test     # 检查头文件，运行全部测试和示例
make debug    # 编译并运行 Debug 全套测试
make clean    # 清理 Linux 编译产物
```

支持 `make -j2 test` 并行构建及 `make CXX=clang++ test` 指定编译器。
切换编译器或自定义编译参数后，先执行 `make clean`。

### Windows

需要 PowerShell 和 Windows 原生 GCC，默认从 PATH 查找 `g++`，不直接支持 MSVC `cl.exe`。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\test.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\test.ps1 -Mode Debug
```

使用 `-Compiler <path>` 指定编译器。

### 测试说明

测试包含边界情况、固定种子随机图、小图穷举、暴力对照、头文件独立编译和多翻译单元链接。
测试无需标准输入，全部通过返回 `0`，失败返回非零退出码。

| 模式 | 编译选项 |
| --- | --- |
| Release | `-O2` |
| Debug | `-O0 -g -D_GLIBCXX_ASSERTIONS` |

两种模式均保留 `assert`。产物位于 `build/<platform>/<mode>/`，不纳入版本控制。

## 项目结构

```text
graph-algorithms/
├── include/                       # 库头文件
│   ├── graph_algorithms.hpp       # 统一入口
│   ├── graph.hpp                  # 图结构
│   └── dijkstra.hpp               # 单个算法头文件示例
├── examples/                      # 可独立编译的示例
│   ├── basic_usage.cpp            # 最短路、最小生成树和平面图判定
│   └── flow_usage.cpp             # 最大流
├── tests/                         # *_test.cpp 由构建入口自动发现
│   ├── library_test.cpp           # 库集成测试
│   └── support/                   # 集成测试的跨文件链接验证
├── scripts/
│   └── test.ps1                   # Windows 构建与测试
├── Makefile                       # Linux 构建与测试
└── README.md
```

树中只列出代表性源码，完整头文件索引见[数据结构](#数据结构)和[算法](#算法)。

## 数据结构

| 类型 | 头文件 | 用途 |
| --- | --- | --- |
| `Graph` | [graph.hpp](include/graph.hpp) | 带权有向图或无向图，保留重边和自环 |
| `FlowNetwork` | [flow_network.hpp](include/flow_network.hpp) | 非负容量有向网络 |
| `DisjointSet` | [disjoint_set.hpp](include/disjoint_set.hpp) | 路径压缩、按大小合并的并查集 |

## 算法

算法采用 `Class::run(...)` 调用方式，首参为 `Graph`，最大流使用 `FlowNetwork`。各头文件包含完整接口、输入限制及复杂度说明。

### 遍历与连通性

- [BFS](include/bfs.hpp)：广度优先遍历与最少边数路径。
- [DFS](include/dfs.hpp)：显式栈深度优先遍历。
- [ArticulationPoints](include/articulation_points.hpp)：无向图割点。
- [BiconnectedComponents](include/biconnected_components.hpp)：点双连通块分解。
- [Bipartite](include/bipartite.hpp)：二分图判定。
- [StrongOrientation](include/strong_orientation.hpp)：连通无桥无向图的强连通定向。
- [StronglyConnectedComponents](include/strongly_connected_components.hpp)：迭代 Tarjan 强连通分量。
- [Planarity](include/planarity.hpp)：基于点双连通分解与 DMP 的平面图判定。

### 路径与生成树

- [Dijkstra](include/dijkstra.hpp)：非负权单源最短路。
- [BellmanFord](include/bellman_ford.hpp)：允许负权，标记可达负环影响。
- [Floyd](include/floyd.hpp)：全源最短路，标记受负环影响的点对。
- [Johnson](include/johnson.hpp)：允许负权、无负环的全源最短路。
- [Prim](include/prim.hpp)：堆优化最小生成森林。
- [Kruskal](include/kruskal.hpp)：基于边排序和并查集的最小生成森林。
- [EulerTrail](include/euler_trail.hpp)：Hierholzer 欧拉迹。
- [ChinesePostman](include/chinese_postman.hpp)：无向最短邮递路线；边权非负，所有含边顶点须在同一连通分量。

### 匹配与网络流

- [BipartiteMatching](include/bipartite_matching.hpp)：自动二分的 Hopcroft–Karp 最大匹配。
- [GeneralMatching](include/general_matching.hpp)：Blossom 一般图最大基数匹配。
- [MinimumWeightPerfectMatching](include/minimum_weight_perfect_matching.hpp)：带权 Blossom 最小权完美匹配。
- [EdmondsKarp](include/edmonds_karp.hpp)：最大流与最小割。

### 独立集、覆盖与支配

- [EdgeIndependentSet](include/edge_sets.hpp)：精确最大边独立集。
- [EdgeCover](include/edge_sets.hpp)：精确最小边覆盖，要求无孤点。
- [EdgeDominatingSet](include/edge_sets.hpp)：最小边支配集的 2-近似。
- [VertexIndependentSet](include/vertex_sets.hpp)：二分分量精确，其他分量最小度贪心近似。
- [VertexCover](include/vertex_sets.hpp)：二分分量精确，其他分量 2-近似。
- [VertexDominatingSet](include/vertex_sets.hpp)：最小点支配集的贪心集合覆盖近似。

### 染色

- [BipartiteEdgeColoring](include/bipartite_edge_coloring.hpp)：使用 Δ 色，其中 Δ 为最大度数。
- [EdgeColoring](include/edge_coloring.hpp)：二分图用 Δ 色；非二分简单图至多用 Δ + 1 色。
- [VertexColoring](include/vertex_coloring.hpp)：二分分量精确，其他分量最小度剥离后逆序贪心。

## 接口约定

- 顶点编号为 `1..n`，边编号为 `0..m-1`。`Graph(n)` 为无向图，`Graph(n, true)` 为有向图。
- `add_edge(u, v, weight = 1)` 返回原边编号；权值和容量使用 `long long`。
- `get_adj(u)` 返回边编号，通过 `next_vertex(u, id)` 取得另一端；无向自环计两次度数。
- 算法只读输入，调用期间请勿修改输入图或网络。返回结果不随输入变化，顶点和边编号对应原图。
- 读取带权最短路的 `dist` 前，需确认 `state == ShortestPathState::Finite`；路径通过 `path_to()` 或 `path()` 恢复。
- 集合结果的 `exact` 表示是否保证最优，`approximation_factor` 表示最坏情况近似比。一般图点染色不保证最优。
- 输入限制、无解返回方式和异常以各接口注释为准；整数中间运算溢出也会被拒绝。

分发时保留整个 `include/` 目录。全源最短路和带权 Blossom 使用二次空间，使用前应检查对应算法的复杂度。

## 参考资料

- 程龚：《图论与算法》，清华大学出版社。
- J. Misra、D. Gries：[A Constructive Proof of Vizing's Theorem](https://www.cs.utexas.edu/~misra/psp.dir/vizing.pdf)，一般图边染色。
- A. Kohnert：[Algorithm of Demoucron, Malgrange, Pertuiset](https://www.mathe2.uni-bayreuth.de/EWS/demoucron.pdf)，平面图判定。
