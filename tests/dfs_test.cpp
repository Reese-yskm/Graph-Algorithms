#include "dfs.hpp"
#include "bfs.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

template <typename Exception, typename Function>
void expect_throw(Function function)
{
    bool thrown = false;
    try
    {
        function();
    }
    catch (const Exception &)
    {
        thrown = true;
    }
    assert(thrown);
}

void recursive_dfs(const Graph &graph, int u, DFSResult &res)
{
    res.visited[u] = true;
    res.order.push_back(u);
    for (int id : graph.get_adj(u))
    {
        int v = graph.next_vertex(u, id);
        if (!res.visited[v])
        {
            res.pre[v] = u;
            res.pre_edge[v] = id;
            recursive_dfs(graph, v, res);
        }
    }
}

void check_result(const Graph &graph, const DFSResult &res)
{
    int n = graph.vertex_count();
    DFSResult expected;
    expected.source = res.source;
    expected.visited.assign(n + 1, false);
    expected.pre.assign(n + 1, -1);
    expected.pre_edge.assign(n + 1, -1);
    recursive_dfs(graph, res.source, expected);
    assert(res.visited == expected.visited);
    assert(res.pre == expected.pre);
    assert(res.pre_edge == expected.pre_edge);
    assert(res.order == expected.order);

    for (int v = 1; v <= n; v++)
    {
        std::vector<int> path = res.path_to(v);
        if (!res.visited[v])
        {
            assert(path.empty());
            continue;
        }
        assert(!path.empty() && path.size() <= static_cast<std::size_t>(n));
        assert(path.front() == res.source && path.back() == v);
        for (std::size_t i = 1; i < path.size(); i++)
        {
            assert(res.pre[path[i]] == path[i - 1]);
            assert(graph.next_vertex(path[i - 1], res.pre_edge[path[i]]) == path[i]);
        }
    }
}

int main()
{
    Graph graph(5);
    graph.add_edge(1, 2, -5);
    graph.add_edge(1, 3, 100);
    graph.add_edge(2, 3, 0);
    graph.add_edge(2, 3);
    graph.add_edge(2, 2);
    graph.add_edge(3, 4);
    DFSResult first = DFS::run(graph, 1);
    check_result(graph, first);
    assert((first.order == std::vector<int>{1, 2, 3, 4}));
    assert((first.path_to(3) == std::vector<int>{1, 2, 3}));
    assert((BFS::run(graph, 1).path_to(3) == std::vector<int>{1, 3}));
    assert((first.path_to(1) == std::vector<int>{1}));
    assert(first.path_to(5).empty());
    check_result(graph, DFS::run(graph, 5));
    assert(DFS::run(graph, 1).order == first.order);
    assert(graph.edge_count() == 6 && graph.get_adj(2).size() == 5);

    Graph directed(4, true);
    directed.add_edge(1, 2);
    directed.add_edge(2, 3);
    directed.add_edge(3, 1);
    directed.add_edge(3, 3);
    check_result(directed, DFS::run(directed, 1));
    check_result(directed, DFS::run(directed, 4));
    Graph one_way(2, true);
    one_way.add_edge(1, 2);
    assert(!DFS::run(one_way, 2).visited[1]);
    check_result(graph, first);

    graph.add_edge(1, 5);
    assert(!first.visited[5]);
    assert(DFS::run(graph, 1).visited[5]);
    DFSResult detached = []
    {
        Graph temporary(2);
        temporary.add_edge(1, 2);
        return DFS::run(temporary, 1);
    }();
    assert((detached.path_to(2) == std::vector<int>{1, 2}));

    expect_throw<std::out_of_range>([&] { DFS::run(graph, 0); });
    expect_throw<std::out_of_range>([&] { DFS::run(graph, 6); });
    expect_throw<std::out_of_range>([&] { first.path_to(0); });
    expect_throw<std::out_of_range>([&] { first.path_to(6); });
    expect_throw<std::out_of_range>([] { DFS::run(Graph(0), 1); });
    check_result(Graph(1), DFS::run(Graph(1), 1));

    // The recursive oracle is used only on small graphs.
    std::mt19937 rng(20261212);
    for (int test = 0; test < 500; test++)
    {
        int n = 1 + rng() % 12;
        Graph random_graph(n, rng() % 2 == 1);
        int m = rng() % 60;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        for (int source = 1; source <= n; source++)
        {
            check_result(random_graph, DFS::run(random_graph, source));
        }
    }

    Graph chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1);
    }
    DFSResult large = DFS::run(chain, 1);
    assert(large.order.size() == 100000);
    assert(large.path_to(100000).size() == 100000);
    for (int u = 1; u <= chain.vertex_count(); u++)
    {
        assert(large.order[u - 1] == u);
        assert(large.pre[u] == (u == 1 ? -1 : u - 1));
    }

    std::cout << "All DFS tests passed.\n";
    return 0;
}
