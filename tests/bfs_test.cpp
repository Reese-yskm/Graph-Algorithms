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

void check_result(const Graph &graph, const BFSResult &res,
                  const std::vector<int> &expected)
{
    assert(res.dist == expected);
    assert(res.pre[res.source] == -1);
    assert(res.pre_edge[res.source] == -1);
    std::vector<bool> seen(graph.vertex_count() + 1, false);
    int previous_dist = -1;
    for (int u : res.order)
    {
        assert(!seen[u]);
        seen[u] = true;
        assert(res.dist[u] >= previous_dist);
        previous_dist = res.dist[u];
    }
    for (int v = 1; v <= graph.vertex_count(); v++)
    {
        assert(seen[v] == (res.dist[v] != -1));
        std::vector<int> path = res.path_to(v);
        if (res.dist[v] == -1)
        {
            assert(path.empty());
            assert(res.pre[v] == -1 && res.pre_edge[v] == -1);
            continue;
        }
        assert(path.front() == res.source && path.back() == v);
        assert(static_cast<int>(path.size()) == res.dist[v] + 1);
        for (std::size_t i = 1; i < path.size(); i++)
        {
            int u = path[i - 1];
            int next = path[i];
            assert(res.pre[next] == u);
            assert(graph.next_vertex(u, res.pre_edge[next]) == next);
        }
    }
}

int main()
{
    Graph graph(6);
    graph.add_edge(1, 2, 100);
    graph.add_edge(1, 2, -5);
    graph.add_edge(2, 2);
    graph.add_edge(2, 3, 0);
    graph.add_edge(1, 4);
    graph.add_edge(4, 3);
    graph.add_edge(3, 5);
    BFSResult first = BFS::run(graph, 1);
    check_result(graph, first, {-1, 0, 1, 2, 1, 3, -1});
    assert((first.path_to(1) == std::vector<int>{1}));
    assert((first.path_to(5) == std::vector<int>{1, 2, 3, 5}));
    check_result(graph, BFS::run(graph, 6), {-1, -1, -1, -1, -1, -1, 0});
    check_result(graph, BFS::run(graph, 1), first.dist);
    assert(graph.edge_count() == 7 && graph.get_adj(2).size() == 5);

    Graph directed(3, true);
    directed.add_edge(1, 2);
    directed.add_edge(2, 3);
    check_result(directed, BFS::run(directed, 3), {-1, -1, -1, 0});
    check_result(directed, BFS::run(directed, 1), {-1, 0, 1, 2});
    check_result(graph, first, {-1, 0, 1, 2, 1, 3, -1});

    graph.add_edge(1, 5);
    assert(first.dist[5] == 3);
    assert(BFS::run(graph, 1).dist[5] == 1);
    BFSResult detached = []
    {
        Graph temporary(2);
        temporary.add_edge(1, 2);
        return BFS::run(temporary, 1);
    }();
    assert((detached.path_to(2) == std::vector<int>{1, 2}));

    expect_throw<std::out_of_range>([&] { BFS::run(graph, 0); });
    expect_throw<std::out_of_range>([&] { BFS::run(graph, 7); });
    expect_throw<std::out_of_range>([&] { first.path_to(0); });
    expect_throw<std::out_of_range>([&] { first.path_to(7); });
    expect_throw<std::out_of_range>([] { BFS::run(Graph(0), 1); });
    check_result(Graph(1), BFS::run(Graph(1), 1), {-1, 0});

    // Compare random multigraphs against unweighted Floyd-Warshall.
    std::mt19937 rng(20261212);
    const int inf = 1000000;
    for (int test = 0; test < 300; test++)
    {
        int n = 1 + rng() % 12;
        Graph random_graph(n, rng() % 2 == 1);
        std::vector<std::vector<int>> dist(n + 1, std::vector<int>(n + 1, inf));
        for (int u = 1; u <= n; u++)
        {
            dist[u][u] = 0;
        }
        int m = rng() % 60;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
            dist[u][v] = std::min(dist[u][v], 1);
            if (!random_graph.is_directed())
            {
                dist[v][u] = std::min(dist[v][u], 1);
            }
        }
        for (int k = 1; k <= n; k++)
        {
            for (int u = 1; u <= n; u++)
            {
                for (int v = 1; v <= n; v++)
                {
                    dist[u][v] = std::min(dist[u][v], dist[u][k] + dist[k][v]);
                }
            }
        }
        for (int source = 1; source <= n; source++)
        {
            std::vector<int> expected(n + 1, -1);
            for (int v = 1; v <= n; v++)
            {
                if (dist[source][v] != inf)
                {
                    expected[v] = dist[source][v];
                }
            }
            check_result(random_graph, BFS::run(random_graph, source), expected);
        }
    }

    Graph chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1);
    }
    BFSResult large = BFS::run(chain, 1);
    assert(large.dist[100000] == 99999);
    assert(large.path_to(100000).size() == 100000);

    std::cout << "All BFS tests passed.\n";
    return 0;
}
