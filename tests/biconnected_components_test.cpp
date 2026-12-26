#include "biconnected_components.hpp"
#include "articulation_points.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

using Blocks = std::vector<std::vector<int>>;

Blocks normalize(Blocks blocks)
{
    for (auto &block : blocks)
    {
        assert(!block.empty());
        std::sort(block.begin(), block.end());
        assert(std::adjacent_find(block.begin(), block.end()) == block.end());
    }
    std::sort(blocks.begin(), blocks.end());
    assert(std::adjacent_find(blocks.begin(), blocks.end()) == blocks.end());
    return blocks;
}

bool connected(int mask, const std::vector<int> &adj)
{
    if (mask == 0)
    {
        return true;
    }
    int first = mask & -mask;
    int seen = first;
    int pending = first;
    while (pending != 0)
    {
        int bit = pending & -pending;
        pending ^= bit;
        int u = 0;
        while ((1 << u) != bit)
        {
            u++;
        }
        int next = adj[u] & mask & ~seen;
        seen |= next;
        pending |= next;
    }
    return seen == mask;
}

// Enumerate maximal connected induced subgraphs with no cut vertex.
Blocks brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    std::vector<int> adj(n, 0);
    for (const Graph::Edge &edge : graph.get_edges())
    {
        if (edge.from != edge.to)
        {
            adj[edge.from - 1] |= 1 << (edge.to - 1);
            adj[edge.to - 1] |= 1 << (edge.from - 1);
        }
    }
    std::vector<int> valid;
    for (int mask = 1; mask < (1 << n); mask++)
    {
        if (!connected(mask, adj))
        {
            continue;
        }
        bool good = true;
        for (int u = 0; u < n; u++)
        {
            if ((mask & (1 << u)) && !connected(mask ^ (1 << u), adj))
            {
                good = false;
                break;
            }
        }
        if (good)
        {
            valid.push_back(mask);
        }
    }
    Blocks res;
    for (int mask : valid)
    {
        bool maximal = true;
        for (int other : valid)
        {
            if (other != mask && (mask & other) == mask)
            {
                maximal = false;
                break;
            }
        }
        if (maximal)
        {
            std::vector<int> block;
            for (int u = 0; u < n; u++)
            {
                if (mask & (1 << u))
                {
                    block.push_back(u + 1);
                }
            }
            res.push_back(block);
        }
    }
    return normalize(res);
}

void check(const Graph &graph)
{
    Blocks blocks = normalize(BiconnectedComponents::run(graph));
    assert(blocks == brute_force(graph));
    assert(blocks == normalize(BiconnectedComponents::run(graph)));
    std::vector<int> count(graph.vertex_count() + 1, 0);
    for (const auto &block : blocks)
    {
        for (int u : block)
        {
            assert(u >= 1 && u <= graph.vertex_count());
            count[u]++;
        }
    }
    std::vector<int> cuts;
    for (int u = 1; u <= graph.vertex_count(); u++)
    {
        assert(count[u] > 0);
        if (count[u] > 1)
        {
            cuts.push_back(u);
        }
    }
    assert(cuts == ArticulationPoints::run(graph));
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    Graph loops(2);
    loops.add_edge(1, 1);
    loops.add_edge(1, 1);
    loops.add_edge(2, 2);
    check(loops);
    assert((normalize(BiconnectedComponents::run(loops)) == Blocks{{1}, {2}}));

    Graph graph(8);
    graph.add_edge(1, 2, -5);
    graph.add_edge(2, 3, 0);
    graph.add_edge(3, 1, 100);
    graph.add_edge(3, 4);
    graph.add_edge(4, 5);
    graph.add_edge(5, 3);
    graph.add_edge(3, 4);
    graph.add_edge(3, 3);
    graph.add_edge(5, 6);
    graph.add_edge(8, 8);
    check(graph);
    assert((normalize(BiconnectedComponents::run(graph)) ==
            Blocks{{1, 2, 3}, {3, 4, 5}, {5, 6}, {7}, {8}}));
    assert(graph.edge_count() == 10 && graph.get_adj(7).empty());

    Graph parallel(2);
    parallel.add_edge(1, 2);
    parallel.add_edge(1, 2);
    check(parallel);
    assert((normalize(BiconnectedComponents::run(parallel)) == Blocks{{1, 2}}));
    Graph star(5);
    for (int u = 2; u <= 5; u++)
    {
        star.add_edge(1, u);
    }
    check(star);

    Graph chain(3);
    chain.add_edge(1, 2);
    chain.add_edge(2, 3);
    Blocks saved = BiconnectedComponents::run(chain);
    chain.add_edge(1, 3);
    assert((normalize(saved) == Blocks{{1, 2}, {2, 3}}));
    assert((normalize(BiconnectedComponents::run(chain)) == Blocks{{1, 2, 3}}));
    check(graph);

    for (int n : {0, 2})
    {
        Graph directed(n, true);
        bool thrown = false;
        try
        {
            BiconnectedComponents::run(directed);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 500; test++)
    {
        int n = 1 + rng() % 8;
        Graph random_graph(n);
        int m = rng() % 25;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(random_graph);
    }

    Graph large(100000);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1);
    }
    Blocks blocks = normalize(BiconnectedComponents::run(large));
    assert(blocks.size() == 99999);
    for (std::size_t i = 0; i < blocks.size(); i++)
    {
        int u = static_cast<int>(i) + 1;
        assert((blocks[i] == std::vector<int>{u, u + 1}));
    }
    large.add_edge(100000, 1);
    blocks = BiconnectedComponents::run(large);
    assert(blocks.size() == 1 && blocks[0].size() == 100000);

    std::cout << "All biconnected-component tests passed.\n";
    return 0;
}
