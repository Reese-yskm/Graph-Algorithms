#include "bipartite.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <type_traits>

bool brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    for (int mask = 0; mask < (1 << n); mask++)
    {
        bool valid = true;
        for (const Graph::Edge &edge : graph.get_edges())
        {
            int a = (mask >> (edge.from - 1)) & 1;
            int b = (mask >> (edge.to - 1)) & 1;
            if (a == b)
            {
                valid = false;
                break;
            }
        }
        if (valid)
        {
            return true;
        }
    }
    return false;
}

int main()
{
    static_assert(std::is_same_v<decltype(Bipartite::run(Graph(0))), bool>);
    assert(Bipartite::run(Graph(0)));
    assert(Bipartite::run(Graph(1)));
    assert(Bipartite::run(Graph(5)));

    Graph singleton(1);
    singleton.add_edge(1, 1);
    assert(!Bipartite::run(singleton));

    Graph parallel(2);
    parallel.add_edge(1, 2, -100);
    parallel.add_edge(1, 2, 0);
    assert(Bipartite::run(parallel));
    assert(Bipartite::run(parallel));
    assert(parallel.edge_count() == 2 && parallel.get_adj(1).size() == 2);

    Graph cycle(4);
    cycle.add_edge(1, 2);
    cycle.add_edge(2, 3);
    cycle.add_edge(3, 4);
    cycle.add_edge(4, 1);
    assert(Bipartite::run(cycle));
    cycle.add_edge(1, 3);
    assert(!Bipartite::run(cycle));
    assert(Bipartite::run(parallel));

    // The odd cycle is outside the component containing vertex 1.
    Graph disconnected(7);
    disconnected.add_edge(1, 2);
    disconnected.add_edge(4, 5);
    disconnected.add_edge(5, 6);
    disconnected.add_edge(6, 4);
    assert(!Bipartite::run(disconnected));
    Graph later_loop(4);
    later_loop.add_edge(1, 2);
    later_loop.add_edge(4, 4);
    assert(!Bipartite::run(later_loop));

    Graph complete_bipartite(7);
    for (int u = 1; u <= 3; u++)
    {
        for (int v = 4; v <= 7; v++)
        {
            complete_bipartite.add_edge(u, v);
        }
    }
    assert(Bipartite::run(complete_bipartite));

    for (int n : {0, 2})
    {
        Graph directed(n, true);
        if (n != 0)
        {
            directed.add_edge(1, 2);
        }
        bool thrown = false;
        try
        {
            Bipartite::run(directed);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }

    // Exhaust all simple graphs on five vertices and all their colorings.
    for (int mask = 0; mask < (1 << 10); mask++)
    {
        Graph graph(5);
        int bit = 0;
        for (int u = 1; u <= 5; u++)
        {
            for (int v = u + 1; v <= 5; v++)
            {
                if (mask & (1 << bit))
                {
                    graph.add_edge(u, v);
                }
                bit++;
            }
        }
        assert(Bipartite::run(graph) == brute_force(graph));
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 1000; test++)
    {
        int n = 1 + rng() % 10;
        Graph graph(n);
        int m = rng() % 25;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        assert(Bipartite::run(graph) == brute_force(graph));
    }

    Graph large(100000);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1);
    }
    assert(Bipartite::run(large));
    large.add_edge(1, 3);
    assert(!Bipartite::run(large));

    std::cout << "All bipartite tests passed.\n";
    return 0;
}
