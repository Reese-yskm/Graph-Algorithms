#include "general_matching.hpp"
#include "bipartite_matching.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

int solve_mask(int mask, const std::vector<int> &adj, std::vector<int> &memo)
{
    if (memo[mask] != -1)
    {
        return memo[mask];
    }
    int u = 0;
    while (!(mask & (1 << u)))
    {
        u++;
    }
    int rest = mask ^ (1 << u);
    int best = solve_mask(rest, adj, memo);
    for (int v = u + 1; v < static_cast<int>(adj.size()); v++)
    {
        if ((rest & (1 << v)) && (adj[u] & (1 << v)))
        {
            best = std::max(best, 1 + solve_mask(rest ^ (1 << v), adj, memo));
        }
    }
    return memo[mask] = best;
}

int brute_force(const Graph &graph)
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
    std::vector<int> memo(1 << n, -1);
    memo[0] = 0;
    return solve_mask((1 << n) - 1, adj, memo);
}

void check_result(const Graph &graph, const GeneralMatchingResult &res)
{
    int n = graph.vertex_count();
    assert(res.match.size() == static_cast<std::size_t>(n) + 1);
    assert(res.match[0] == -1);
    assert(res.edge_ids.size() == static_cast<std::size_t>(res.size));
    std::vector<bool> used(n + 1, false);
    for (int id : res.edge_ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        int u = edge.from;
        int v = edge.to;
        assert(u != v && !used[u] && !used[v]);
        used[u] = used[v] = true;
        assert(res.match[u] == v && res.match[v] == u);
    }
    for (int u = 1; u <= n; u++)
    {
        assert(used[u] == (res.match[u] != -1));
    }
}

void check(const Graph &graph)
{
    auto res = GeneralMatching::run(graph);
    check_result(graph, res);
    assert(res.size == brute_force(graph));
    auto again = GeneralMatching::run(graph);
    assert(res.match == again.match && res.edge_ids == again.edge_ids);
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    Graph loops(3);
    loops.add_edge(1, 1);
    loops.add_edge(2, 2);
    check(loops);
    assert(GeneralMatching::run(loops).size == 0);

    Graph odd_cycle(5);
    for (int u = 1; u <= 5; u++)
    {
        odd_cycle.add_edge(u, u % 5 + 1, -100);
    }
    check(odd_cycle);
    assert(GeneralMatching::run(odd_cycle).size == 2);

    Graph graph(8);
    graph.add_edge(1, 2);
    graph.add_edge(2, 3);
    graph.add_edge(3, 1);
    graph.add_edge(3, 4);
    graph.add_edge(4, 5);
    graph.add_edge(5, 6);
    graph.add_edge(6, 4);
    graph.add_edge(1, 2, 100);
    graph.add_edge(7, 7);
    check(graph);
    assert(GeneralMatching::run(graph).size == 3);
    assert(graph.edge_count() == 9 && graph.get_adj(8).empty());

    Graph path(4);
    path.add_edge(1, 2);
    auto saved = GeneralMatching::run(path);
    path.add_edge(3, 4);
    assert(saved.size == 1 && saved.match[3] == -1);
    assert(GeneralMatching::run(path).size == 2);
    check(graph);
    check_result(path, saved);

    for (int n : {0, 2})
    {
        Graph directed(n, true);
        bool thrown = false;
        try
        {
            GeneralMatching::run(directed);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }

    // Exhaust all simple graphs with up to six vertices.
    for (int n = 1; n <= 6; n++)
    {
        int pairs = n * (n - 1) / 2;
        for (int mask = 0; mask < (1 << pairs); mask++)
        {
            Graph small(n);
            int bit = 0;
            for (int u = 1; u <= n; u++)
            {
                for (int v = u + 1; v <= n; v++)
                {
                    if (mask & (1 << bit))
                    {
                        small.add_edge(u, v);
                    }
                    bit++;
                }
            }
            check(small);
        }
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 12;
        Graph random_graph(n);
        int m = rng() % 50;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(random_graph);
    }

    // On bipartite graphs, blossom and Hopcroft-Karp must agree.
    for (int test = 0; test < 200; test++)
    {
        Graph bipartite(100);
        std::vector<int> color(101);
        for (int u = 1; u <= 100; u++)
        {
            color[u] = rng() % 2;
        }
        for (int i = 0; i < 500; i++)
        {
            int u = 1 + rng() % 100;
            int v = 1 + rng() % 100;
            if (color[u] != color[v])
            {
                bipartite.add_edge(u, v);
            }
        }
        auto res = GeneralMatching::run(bipartite);
        check_result(bipartite, res);
        assert(res.size == BipartiteMatching::run(bipartite).size);
    }

    Graph complete(301);
    for (int u = 1; u <= 301; u++)
    {
        for (int v = u + 1; v <= 301; v++)
        {
            complete.add_edge(u, v);
        }
    }
    auto dense = GeneralMatching::run(complete);
    check_result(complete, dense);
    assert(dense.size == 150);

    Graph chain(1000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1);
    }
    auto sparse = GeneralMatching::run(chain);
    check_result(chain, sparse);
    assert(sparse.size == 500);

    std::cout << "All general-matching tests passed.\n";
    return 0;
}
