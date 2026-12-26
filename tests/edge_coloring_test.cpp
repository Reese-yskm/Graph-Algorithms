#include "edge_coloring.hpp"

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
    bool bipartite = Bipartite::run(graph);
    assert(res.color.size() == static_cast<std::size_t>(graph.edge_count()));
    assert(res.color_count >= delta && res.color_count <= delta + (bipartite ? 0 : 1));
    std::vector<bool> used(res.color_count + 1, false);
    std::vector<std::pair<int, int>> incidences;
    for (int id = 0; id < graph.edge_count(); id++)
    {
        int color = res.color[id];
        assert(color >= 1 && color <= res.color_count);
        used[color] = true;
        const Graph::Edge &edge = graph.get_edge(id);
        incidences.push_back({edge.from, color});
        incidences.push_back({edge.to, color});
    }
    std::sort(incidences.begin(), incidences.end());
    assert(std::adjacent_find(incidences.begin(), incidences.end()) == incidences.end());
    for (int color = 1; color <= res.color_count; color++)
    {
        assert(used[color]);
    }
}

void check(const Graph &graph)
{
    auto res = EdgeColoring::run(graph);
    check_result(graph, res);
    assert(EdgeColoring::run(graph).color == res.color);
    if (Bipartite::run(graph))
    {
        assert(res.color == BipartiteEdgeColoring::run(graph).color);
    }
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    expect_throw<std::invalid_argument>([] { EdgeColoring::run(Graph(0, true)); });
    Graph loop(2);
    loop.add_edge(1, 1);
    expect_throw<std::invalid_argument>([&] { EdgeColoring::run(loop); });
    Graph parallel(2);
    for (int i = 0; i < 17; i++)
    {
        parallel.add_edge(1, 2, i - 8);
    }
    check(parallel);
    for (int n : {3, 5, 7, 9})
    {
        Graph complete(n);
        for (int u = 1; u <= n; u++)
        {
            for (int v = u + 1; v <= n; v++)
            {
                complete.add_edge(u, v, -1);
            }
        }
        check(complete);
        assert(EdgeColoring::run(complete).color_count == n);
    }

    Graph cycle(5);
    for (int u = 1; u <= 5; u++)
    {
        cycle.add_edge(u, u % 5 + 1);
    }
    check(cycle);
    auto saved = EdgeColoring::run(cycle);
    cycle.add_edge(1, 3);
    assert(saved.color.size() == 5 && cycle.edge_count() == 6);
    check(cycle);
    assert(cycle.get_edge(0).weight == 1);
    Graph invalid = cycle;
    invalid.add_edge(2, 1);
    expect_throw<std::invalid_argument>([&] { EdgeColoring::run(invalid); });

    // A shared palette can be reused across disconnected components.
    Graph disconnected(1004);
    disconnected.add_edge(1, 2);
    disconnected.add_edge(2, 3);
    disconnected.add_edge(3, 1);
    for (int v = 5; v <= 1004; v++)
    {
        disconnected.add_edge(4, v);
    }
    check(disconnected);

    // Exhaust every simple graph on up to six vertices.
    for (int n = 1; n <= 6; n++)
    {
        int pairs = n * (n - 1) / 2;
        for (int mask = 0; mask < (1 << pairs); mask++)
        {
            Graph graph(n);
            int bit = 0;
            for (int u = 1; u <= n; u++)
            {
                for (int v = u + 1; v <= n; v++)
                {
                    if (mask & (1 << bit))
                    {
                        graph.add_edge(u, v);
                    }
                    bit++;
                }
            }
            check(graph);
        }
    }
    std::mt19937 rng(20261213);
    for (int test = 0; test < 1500; test++)
    {
        int n = 2 + rng() % 40;
        Graph graph(n);
        std::vector<std::pair<int, int>> edges;
        int density = 5 + rng() % 90;
        for (int u = 1; u <= n; u++)
        {
            for (int v = u + 1; v <= n; v++)
            {
                if (static_cast<int>(rng() % 100) < density)
                {
                    edges.push_back({u, v});
                }
            }
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        for (auto [u, v] : edges)
        {
            if (rng() % 2)
            {
                std::swap(u, v);
            }
            graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(graph);
    }

    Graph sparse(200000);
    sparse.add_edge(1, 2);
    sparse.add_edge(2, 3);
    sparse.add_edge(3, 1);
    check_result(sparse, EdgeColoring::run(sparse));
    Graph dense(200);
    for (int u = 1; u <= 200; u++)
    {
        for (int v = u + 1; v <= 200; v++)
        {
            dense.add_edge(u, v);
        }
    }
    check_result(dense, EdgeColoring::run(dense));

    std::cout << "All general-edge-coloring tests passed.\n";
    return 0;
}
