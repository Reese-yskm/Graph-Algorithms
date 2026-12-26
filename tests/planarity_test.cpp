#include "planarity.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

// On at most six vertices, a forbidden minor needs at most one contraction.
bool small_reference(const Graph &graph)
{
    int n = graph.vertex_count();
    bool adj[7][7] = {};
    for (const auto &edge : graph.get_edges())
    {
        adj[edge.from][edge.to] = adj[edge.to][edge.from] = true;
    }
    for (int mask = 0; mask < (1 << n); mask++)
    {
        std::vector<int> vertices;
        for (int u = 1; u <= n; u++)
        {
            if (mask & (1 << (u - 1)))
            {
                vertices.push_back(u);
            }
        }
        if (vertices.size() == 5)
        {
            bool clique = true;
            for (int u : vertices)
            {
                for (int v : vertices)
                {
                    if (u != v && !adj[u][v])
                    {
                        clique = false;
                    }
                }
            }
            if (clique)
            {
                return false;
            }
        }
        if (n == 6 && vertices.size() == 3)
        {
            bool complete = true;
            for (int u : vertices)
            {
                for (int v = 1; v <= n; v++)
                {
                    if (!(mask & (1 << (v - 1))) && !adj[u][v])
                    {
                        complete = false;
                    }
                }
            }
            if (complete)
            {
                return false;
            }
        }
    }
    if (n == 6)
    {
        for (int u = 1; u <= n; u++)
        {
            for (int v = u + 1; v <= n; v++)
            {
                if (!adj[u][v])
                {
                    continue;
                }
                bool clique = true;
                for (int x = 1; x <= n; x++)
                {
                    if (x == v)
                    {
                        continue;
                    }
                    for (int y = x + 1; y <= n; y++)
                    {
                        if (y == v)
                        {
                            continue;
                        }
                        bool edge = x == u ? adj[u][y] || adj[v][y]
                                           : y == u ? adj[x][u] || adj[x][v] : adj[x][y];
                        clique = clique && edge;
                    }
                }
                if (clique)
                {
                    return false;
                }
            }
        }
    }
    return true;
}

void check(const Graph &graph, bool expected)
{
    int m = graph.edge_count();
    assert(Planarity::run(graph) == expected);
    assert(Planarity::run(graph) == expected);
    assert(graph.edge_count() == m);
}

Graph subdivide(const Graph &base, int count)
{
    Graph graph(base.vertex_count() + base.edge_count() * count);
    int next = base.vertex_count() + 1;
    for (const auto &edge : base.get_edges())
    {
        int u = edge.from;
        for (int i = 0; i < count; i++)
        {
            graph.add_edge(u, next);
            u = next++;
        }
        graph.add_edge(u, edge.to);
    }
    return graph;
}

int main()
{
    check(Graph(0), true);
    check(Graph(5), true);
    bool thrown = false;
    try
    {
        Planarity::run(Graph(0, true));
    }
    catch (const std::invalid_argument &)
    {
        thrown = true;
    }
    assert(thrown);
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
            check(graph, small_reference(graph));
        }
    }
    Graph k5(5), k33(6), octahedron(6);
    for (int u = 1; u <= 5; u++)
    {
        for (int v = u + 1; v <= 5; v++)
        {
            k5.add_edge(u, v);
        }
    }
    for (int u = 1; u <= 3; u++)
    {
        for (int v = 4; v <= 6; v++)
        {
            k33.add_edge(u, v);
        }
    }
    for (int u = 1; u <= 6; u++)
    {
        for (int v = u + 1; v <= 6; v++)
        {
            if ((u - 1) / 2 != (v - 1) / 2)
            {
                octahedron.add_edge(u, v);
            }
        }
    }
    for (int count : {0, 1, 3, 10})
    {
        check(subdivide(k5, count), false);
        check(subdivide(k33, count), false);
        check(subdivide(octahedron, count), true);
    }
    Graph wheel(100);
    for (int u = 2; u <= 100; u++)
    {
        wheel.add_edge(1, u);
        wheel.add_edge(u, u == 100 ? 2 : u + 1);
    }
    check(wheel, true);
    Graph multi(6);
    for (int u = 1; u <= 6; u++)
    {
        multi.add_edge(u, u, -100);
    }
    for (const auto &edge : octahedron.get_edges())
    {
        for (int i = 0; i < 20; i++)
        {
            multi.add_edge(edge.to, edge.from, i);
        }
    }
    check(multi, true);
    for (const auto &edge : k33.get_edges())
    {
        multi.add_edge(edge.from, edge.to);
    }
    check(multi, false);
    std::mt19937 rng(20261213);
    for (int trial = 0; trial < 300; trial++)
    {
        Graph graph(51);
        for (int b = 0; b < 10; b++)
        {
            int root = 1 + rng() % (1 + 5 * b);
            std::vector<int> vertices{root};
            for (int j = 0; j < 5; j++)
            {
                vertices.push_back(2 + 5 * b + j);
            }
            for (int u = 0; u < 6; u++)
            {
                for (int v = u + 1; v < 6; v++)
                {
                    if (u / 2 != v / 2)
                    {
                        graph.add_edge(vertices[u], vertices[v]);
                    }
                }
            }
        }
        check(graph, true);
        for (const auto &edge : k33.get_edges())
        {
            graph.add_edge(edge.from, edge.to);
        }
        check(graph, false);
    }
    Graph grid(2500);
    for (int r = 0; r < 50; r++)
    {
        for (int c = 0; c < 50; c++)
        {
            int u = r * 50 + c + 1;
            if (r > 0)
            {
                grid.add_edge(u, u - 50);
            }
            if (c > 0)
            {
                grid.add_edge(u, u - 1);
            }
        }
    }
    check(grid, true);
    Graph chain(100000);
    for (int u = 1; u < 100000; u++)
    {
        chain.add_edge(u, u + 1);
    }
    check(chain, true);
    Graph disconnected(100010);
    for (const auto &edge : chain.get_edges())
    {
        disconnected.add_edge(edge.from, edge.to);
    }
    for (const auto &edge : k33.get_edges())
    {
        disconnected.add_edge(edge.from + 100000, edge.to + 100000);
    }
    check(disconnected, false);
    std::cout << "All planarity tests passed.\n";
}
