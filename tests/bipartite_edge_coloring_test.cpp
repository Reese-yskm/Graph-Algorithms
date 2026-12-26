#include "bipartite_edge_coloring.hpp"
#include "bipartite.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <utility>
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

void check_result(const Graph &graph, const EdgeColoringResult &res)
{
    int delta = 0;
    for (int u = 1; u <= graph.vertex_count(); u++)
    {
        delta = std::max(delta, static_cast<int>(graph.get_adj(u).size()));
    }
    assert(res.color_count == delta);
    assert(res.color.size() == static_cast<std::size_t>(graph.edge_count()));
    std::vector<bool> used(delta + 1, false);
    std::vector<std::pair<int, int>> incidences;
    for (int id = 0; id < graph.edge_count(); id++)
    {
        int color = res.color[id];
        assert(color >= 1 && color <= delta);
        used[color] = true;
        const Graph::Edge &edge = graph.get_edge(id);
        incidences.push_back({edge.from, color});
        incidences.push_back({edge.to, color});
    }
    std::sort(incidences.begin(), incidences.end());
    assert(std::adjacent_find(incidences.begin(), incidences.end()) == incidences.end());
    for (int color = 1; color <= delta; color++)
    {
        assert(used[color]);
    }
}

void check(const Graph &graph)
{
    auto res = BipartiteEdgeColoring::run(graph);
    check_result(graph, res);
    assert(BipartiteEdgeColoring::run(graph).color == res.color);
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    expect_throw<std::invalid_argument>([] { BipartiteEdgeColoring::run(Graph(0, true)); });
    Graph directed(2, true);
    directed.add_edge(1, 2);
    expect_throw<std::invalid_argument>([&] { BipartiteEdgeColoring::run(directed); });
    Graph loop(2);
    loop.add_edge(2, 2);
    expect_throw<std::invalid_argument>([&] { BipartiteEdgeColoring::run(loop); });
    Graph triangle(3);
    triangle.add_edge(1, 2);
    triangle.add_edge(2, 3);
    triangle.add_edge(3, 1);
    expect_throw<std::invalid_argument>([&] { BipartiteEdgeColoring::run(triangle); });

    Graph parallel(5);
    for (int i = 0; i < 17; i++)
    {
        parallel.add_edge(4, 2, i - 8);
    }
    check(parallel);
    auto saved = BipartiteEdgeColoring::run(parallel);
    parallel.add_edge(2, 4, 100);
    assert(saved.color_count == 17 && saved.color.size() == 17);
    assert(BipartiteEdgeColoring::run(parallel).color_count == 18);
    assert(parallel.get_edge(0).weight == -8);

    Graph complete(18);
    for (int u = 1; u <= 7; u++)
    {
        for (int v = 8; v <= 18; v++)
        {
            complete.add_edge(v, u, -10);
        }
    }
    check(complete);
    assert(BipartiteEdgeColoring::run(complete).color_count == 11);
    Graph regular(6);
    for (int u = 1; u <= 3; u++)
    {
        for (int v = 4; v <= 6; v++)
        {
            for (int i = 0; i < 3; i++)
            {
                regular.add_edge(u, v);
            }
        }
    }
    check(regular);
    Graph disconnected(12);
    disconnected.add_edge(1, 2);
    disconnected.add_edge(2, 3);
    disconnected.add_edge(3, 4);
    disconnected.add_edge(4, 1);
    for (int v = 6; v <= 12; v++)
    {
        disconnected.add_edge(5, v);
    }
    check(disconnected);

    // Every simple 3-by-3 bipartite graph; a proper Delta coloring is optimal.
    for (int mask = 0; mask < (1 << 9); mask++)
    {
        Graph graph(6);
        for (int u = 1; u <= 3; u++)
        {
            for (int v = 1; v <= 3; v++)
            {
                if (mask & (1 << ((u - 1) * 3 + v - 1)))
                {
                    graph.add_edge(u, 3 + v);
                }
            }
        }
        check(graph);
    }
    std::mt19937 rng(20261213);
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 30;
        Graph graph(n);
        std::vector<int> part(n + 1);
        for (int u = 1; u <= n; u++)
        {
            part[u] = rng() % 2;
        }
        int m = rng() % 120;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            if (part[u] != part[v])
            {
                graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
            }
        }
        check(graph);
    }
    for (int test = 0; test < 300; test++)
    {
        int n = 1 + rng() % 10;
        Graph graph(n);
        int m = rng() % 20;
        for (int i = 0; i < m; i++)
        {
            graph.add_edge(1 + rng() % n, 1 + rng() % n);
        }
        if (Bipartite::run(graph))
        {
            check(graph);
        }
        else
        {
            expect_throw<std::invalid_argument>([&] { BipartiteEdgeColoring::run(graph); });
        }
    }

    Graph sparse(200000);
    sparse.add_edge(1, 200000);
    check(sparse);
    Graph star(100001);
    for (int v = 2; v <= 100001; v++)
    {
        star.add_edge(1, v);
    }
    check_result(star, BipartiteEdgeColoring::run(star));

    const int side = 20000;
    Graph large_regular(2 * side);
    for (int u = 0; u < side; u++)
    {
        for (int shift : {0, 1, 31, 101, 307, 997, 3001})
        {
            large_regular.add_edge(u + 1, side + (u + shift) % side + 1);
        }
    }
    check_result(large_regular, BipartiteEdgeColoring::run(large_regular));

    Graph large_random(100000);
    for (int i = 0; i < 200000; i++)
    {
        int u = 1 + rng() % 50000;
        int v = 50001 + rng() % 50000;
        large_random.add_edge(u, v);
    }
    check_result(large_random, BipartiteEdgeColoring::run(large_random));

    std::cout << "All bipartite-edge-coloring tests passed.\n";
    return 0;
}
