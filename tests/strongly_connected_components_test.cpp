#include "strongly_connected_components.hpp"
#include "strong_orientation.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

using Components = std::vector<std::vector<int>>;

Components normalize(Components components)
{
    for (auto &component : components)
    {
        std::sort(component.begin(), component.end());
    }
    std::sort(components.begin(), components.end());
    return components;
}

void check_shape(const Graph &graph, const SCCResult &res)
{
    int n = graph.vertex_count();
    assert(res.component_of.size() == static_cast<std::size_t>(n) + 1);
    assert(res.component_of[0] == -1);
    std::vector<bool> seen(n + 1, false);
    for (std::size_t id = 0; id < res.components.size(); id++)
    {
        assert(!res.components[id].empty());
        for (int u : res.components[id])
        {
            assert(u >= 1 && u <= n && !seen[u]);
            seen[u] = true;
            assert(res.component_of[u] == static_cast<int>(id));
        }
    }
    for (int u = 1; u <= n; u++)
    {
        assert(seen[u]);
    }
}

void check(const Graph &graph)
{
    int n = graph.vertex_count();
    auto res = StronglyConnectedComponents::run(graph);
    check_shape(graph, res);
    // Independent transitive-closure oracle: same SCC iff mutually reachable.
    std::vector<std::vector<bool>> reachable(n + 1, std::vector<bool>(n + 1, false));
    for (int u = 1; u <= n; u++)
    {
        reachable[u][u] = true;
    }
    for (const Graph::Edge &edge : graph.get_edges())
    {
        reachable[edge.from][edge.to] = true;
    }
    for (int k = 1; k <= n; k++)
    {
        for (int u = 1; u <= n; u++)
        {
            for (int v = 1; v <= n; v++)
            {
                reachable[u][v] = reachable[u][v] || (reachable[u][k] && reachable[k][v]);
            }
        }
    }
    for (int u = 1; u <= n; u++)
    {
        for (int v = 1; v <= n; v++)
        {
            assert((res.component_of[u] == res.component_of[v]) ==
                   (reachable[u][v] && reachable[v][u]));
        }
    }
    auto repeated = StronglyConnectedComponents::run(graph);
    assert(repeated.components == res.components && repeated.component_of == res.component_of);
}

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

int main()
{
    check(Graph(0, true));
    check(Graph(1, true));
    check(Graph(5, true));
    assert(StronglyConnectedComponents::run(Graph(0, true)).components.empty());
    expect_throw<std::invalid_argument>([] { StronglyConnectedComponents::run(Graph(0)); });
    expect_throw<std::invalid_argument>([] { StronglyConnectedComponents::run(Graph(2)); });

    Graph pair(2, true);
    pair.add_edge(1, 2);
    pair.add_edge(2, 1);
    pair.add_edge(2, 1, -100);
    pair.add_edge(1, 1);
    check(pair);
    assert(StronglyConnectedComponents::run(pair).components.size() == 1);
    Graph sample(5, true);
    sample.add_edge(1, 1);
    sample.add_edge(4, 2);
    sample.add_edge(1, 3);
    sample.add_edge(1, 2);
    sample.add_edge(5, 4);
    sample.add_edge(3, 2);
    sample.add_edge(3, 1);
    sample.add_edge(4, 5);
    check(sample);
    assert((normalize(StronglyConnectedComponents::run(sample).components) ==
            Components{{1, 3}, {2}, {4, 5}}));
    assert(sample.edge_count() == 8 && sample.get_adj(1).size() == 3);

    // Vertex 2 finishes before the edge 3 -> 2 is visited.
    Graph completed(5, true);
    completed.add_edge(1, 2);
    completed.add_edge(1, 3);
    completed.add_edge(3, 2);
    completed.add_edge(3, 4);
    completed.add_edge(4, 3);
    check(completed);
    assert((normalize(StronglyConnectedComponents::run(completed).components) ==
            Components{{1}, {2}, {3, 4}, {5}}));
    Graph chain(3, true);
    chain.add_edge(1, 2);
    chain.add_edge(2, 3);
    auto saved = StronglyConnectedComponents::run(chain);
    chain.add_edge(3, 1);
    assert(saved.components.size() == 3);
    assert(StronglyConnectedComponents::run(chain).components.size() == 1);
    check(sample);
    auto detached = []
    {
        Graph temporary(1, true);
        return StronglyConnectedComponents::run(temporary);
    }();
    assert((detached.components == Components{{1}}));

    // Compose with the preceding module: a strong orientation has exactly one SCC.
    Graph undirected(5);
    undirected.add_edge(1, 2);
    undirected.add_edge(2, 3);
    undirected.add_edge(3, 1);
    undirected.add_edge(3, 4);
    undirected.add_edge(4, 5);
    undirected.add_edge(5, 3);
    auto oriented = StrongOrientation::run(undirected);
    check(oriented);
    assert(StronglyConnectedComponents::run(oriented).components.size() == 1);

    // Exhaust all loop-free directed graphs on up to four vertices.
    for (int n = 1; n <= 4; n++)
    {
        int arcs = n * (n - 1);
        for (int mask = 0; mask < (1 << arcs); mask++)
        {
            Graph graph(n, true);
            int bit = 0;
            for (int u = 1; u <= n; u++)
            {
                for (int v = 1; v <= n; v++)
                {
                    if (u != v)
                    {
                        if (mask & (1 << bit))
                        {
                            graph.add_edge(u, v);
                        }
                        bit++;
                    }
                }
            }
            check(graph);
        }
    }
    std::mt19937 rng(20261213);
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 10;
        Graph graph(n, true);
        int m = rng() % 35;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(graph);
    }

    Graph large(100000, true);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1);
    }
    auto dag = StronglyConnectedComponents::run(large);
    check_shape(large, dag);
    assert(dag.components.size() == 100000);
    large.add_edge(100000, 1);
    auto cycle = StronglyConnectedComponents::run(large);
    check_shape(large, cycle);
    assert(cycle.components.size() == 1 && cycle.components[0].size() == 100000);

    std::cout << "All strongly-connected-component tests passed.\n";
    return 0;
}
