#include "euler_trail.hpp"

#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include <utility>
#include <vector>

bool exists(const Graph &graph)
{
    int n = graph.vertex_count();
    if (n == 0)
    {
        return false;
    }
    std::vector<int> degree(n + 1, 0);
    std::vector<std::vector<int>> adj(n + 1);
    for (const Graph::Edge &edge : graph.get_edges())
    {
        degree[edge.from]++;
        degree[edge.to]++;
        adj[edge.from].push_back(edge.to);
        adj[edge.to].push_back(edge.from);
    }
    int start = -1;
    int odd = 0;
    for (int u = 1; u <= n; u++)
    {
        odd += degree[u] % 2;
        if (degree[u] > 0)
        {
            start = u;
        }
    }
    if (start == -1)
    {
        return true;
    }
    if (odd != 0 && odd != 2)
    {
        return false;
    }
    std::vector<bool> visited(n + 1, false);
    std::vector<int> st{start};
    visited[start] = true;
    while (!st.empty())
    {
        int u = st.back();
        st.pop_back();
        for (int v : adj[u])
        {
            if (!visited[v])
            {
                visited[v] = true;
                st.push_back(v);
            }
        }
    }
    for (int u = 1; u <= n; u++)
    {
        if (degree[u] > 0 && !visited[u])
        {
            return false;
        }
    }
    return true;
}

void check(const Graph &graph)
{
    std::vector<int> trail = EulerTrail::run(graph);
    assert(!trail.empty() == exists(graph));
    assert(EulerTrail::run(graph) == trail);
    if (trail.empty())
    {
        return;
    }
    assert(trail.size() == static_cast<std::size_t>(graph.edge_count()) + 1);
    for (int u : trail)
    {
        assert(u >= 1 && u <= graph.vertex_count());
    }

    // Count edge multiplicities, including loops, independently of traversal ids.
    std::map<std::pair<int, int>, int> remaining;
    for (const Graph::Edge &edge : graph.get_edges())
    {
        remaining[std::minmax(edge.from, edge.to)]++;
    }
    for (std::size_t i = 1; i < trail.size(); i++)
    {
        auto key = std::minmax(trail[i - 1], trail[i]);
        auto it = remaining.find(key);
        assert(it != remaining.end() && it->second > 0);
        it->second--;
    }
    for (const auto &entry : remaining)
    {
        assert(entry.second == 0);
    }
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    assert((EulerTrail::run(Graph(5)) == std::vector<int>{1}));

    Graph loops(3);
    loops.add_edge(2, 2, -1);
    loops.add_edge(2, 2, 0);
    check(loops);
    assert((EulerTrail::run(loops) == std::vector<int>{2, 2, 2}));

    Graph parallel(4);
    parallel.add_edge(2, 3);
    parallel.add_edge(2, 3, 100);
    check(parallel);
    assert(parallel.edge_count() == 2 && parallel.get_adj(2).size() == 2);
    parallel.add_edge(2, 3);
    check(parallel);
    assert(EulerTrail::run(parallel).front() != EulerTrail::run(parallel).back());

    Graph disconnected(4);
    disconnected.add_edge(1, 2);
    disconnected.add_edge(1, 2);
    disconnected.add_edge(3, 4);
    disconnected.add_edge(3, 4);
    check(disconnected);
    assert(EulerTrail::run(disconnected).empty());
    Graph mixed(3);
    mixed.add_edge(1, 2);
    mixed.add_edge(3, 3);
    check(mixed);
    assert(EulerTrail::run(mixed).empty());

    Graph star(4);
    star.add_edge(1, 2);
    star.add_edge(1, 3);
    star.add_edge(1, 4);
    check(star);
    assert(EulerTrail::run(star).empty());

    for (int n : {0, 2})
    {
        Graph directed(n, true);
        bool thrown = false;
        try
        {
            EulerTrail::run(directed);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 12;
        Graph graph(n);
        int m = rng() % 40;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(graph);
    }

    // Random walks produce multigraphs with a known Euler trail.
    for (int test = 0; test < 100; test++)
    {
        Graph graph(20);
        int u = 1 + rng() % 20;
        for (int i = 0; i < 300; i++)
        {
            int v = 1 + rng() % 20;
            graph.add_edge(u, v);
            u = v;
        }
        assert(exists(graph));
        check(graph);
    }

    Graph chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1);
    }
    check(chain);

    std::cout << "All Euler-trail tests passed.\n";
    return 0;
}
