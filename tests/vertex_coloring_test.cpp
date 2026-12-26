#include "vertex_coloring.hpp"
#include "bipartite.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <vector>

void check(const Graph &graph)
{
    auto res = VertexColoring::run(graph);
    int n = graph.vertex_count();
    assert(res.color.size() == static_cast<std::size_t>(n) + 1);
    assert(res.color[0] == 0);
    assert(res.exact == Bipartite::run(graph));
    std::vector<bool> used(res.color_count + 1, false);
    std::vector<std::set<int>> adj(n + 1);
    for (const auto &edge : graph.get_edges())
    {
        assert(res.color[edge.from] != res.color[edge.to]);
        adj[edge.from].insert(edge.to);
        adj[edge.to].insert(edge.from);
    }
    for (int u = 1; u <= n; u++)
    {
        assert(res.color[u] >= 1 && res.color[u] <= res.color_count);
        used[res.color[u]] = true;
    }
    for (int color = 1; color <= res.color_count; color++)
    {
        assert(used[color]);
    }
    int degeneracy = 0;
    std::vector<bool> removed(n + 1, false);
    for (int i = 0; i < n; i++)
    {
        int chosen = -1;
        for (int u = 1; u <= n; u++)
        {
            if (!removed[u] && (chosen == -1 || adj[u].size() < adj[chosen].size()))
            {
                chosen = u;
            }
        }
        degeneracy = std::max(degeneracy, static_cast<int>(adj[chosen].size()));
        removed[chosen] = true;
        for (int v : adj[chosen])
        {
            adj[v].erase(chosen);
        }
    }
    assert(res.color_count <= (n == 0 ? 0 : degeneracy + 1));
    if (res.exact)
    {
        assert(res.color_count == (n == 0 ? 0 : graph.edge_count() == 0 ? 1 : 2));
    }
    assert(VertexColoring::run(graph).color == res.color);
}

int main()
{
    check(Graph(0));
    check(Graph(5));
    for (int n = 1; n <= 6; n++)
    {
        int pairs = n * (n - 1) / 2;
        for (int mask = 0; mask < (1 << pairs); mask++)
        {
            Graph graph(n);
            int bit = 0;
            for (int u = 1; u <= n; u++)
            {
                for (int v = u + 1; v <= n; v++, bit++)
                {
                    if (mask & (1 << bit))
                    {
                        graph.add_edge(u, v);
                    }
                }
            }
            check(graph);
        }
    }
    std::mt19937 rng(20261213);
    for (int trial = 0; trial < 1000; trial++)
    {
        int n = 2 + rng() % 40;
        Graph graph(n);
        for (int i = 0; i < 200; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            if (u != v)
            {
                graph.add_edge(u, v, static_cast<int>(rng() % 100) - 50);
            }
        }
        check(graph);
    }
    Graph mixed(12);
    mixed.add_edge(1, 2);
    mixed.add_edge(2, 3);
    mixed.add_edge(3, 1);
    for (int v = 5; v <= 11; v++)
    {
        mixed.add_edge(4, v);
        mixed.add_edge(v, 4);
    }
    check(mixed);
    auto saved = VertexColoring::run(mixed);
    assert(saved.color_count == 3 && !saved.exact);
    for (int v = 5; v <= 11; v++)
    {
        assert(saved.color[4] <= 2 && saved.color[v] <= 2);
    }
    mixed.add_edge(1, 12);
    assert(saved.color[12] == 1);
    check(mixed);
    Graph complete(100);
    for (int u = 1; u <= 100; u++)
    {
        for (int v = u + 1; v <= 100; v++)
        {
            complete.add_edge(u, v);
        }
    }
    check(complete);
    assert(VertexColoring::run(complete).color_count == 100);
    for (bool directed : {false, true})
    {
        Graph invalid(2, directed);
        if (!directed)
        {
            invalid.add_edge(1, 1);
        }
        bool thrown = false;
        try
        {
            VertexColoring::run(invalid);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }
    Graph chain(200000);
    for (int u = 1; u < 200000; u++)
    {
        chain.add_edge(u, u + 1);
    }
    assert(VertexColoring::run(chain).color_count == 2);
    chain.add_edge(1, 3);
    auto large = VertexColoring::run(chain);
    assert(large.color_count == 3 && !large.exact);
    for (const auto &edge : chain.get_edges())
    {
        assert(large.color[edge.from] != large.color[edge.to]);
    }
    std::cout << "All vertex-coloring tests passed.\n";
}
