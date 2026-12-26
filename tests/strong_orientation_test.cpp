#include "strong_orientation.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

bool reaches_all(const std::vector<std::vector<int>> &adj)
{
    int n = static_cast<int>(adj.size()) - 1;
    if (n == 0)
    {
        return false;
    }
    std::vector<bool> visited(n + 1, false);
    std::vector<int> st{1};
    visited[1] = true;
    int count = 0;
    while (!st.empty())
    {
        int u = st.back();
        st.pop_back();
        count++;
        for (int v : adj[u])
        {
            if (!visited[v])
            {
                visited[v] = true;
                st.push_back(v);
            }
        }
    }
    return count == n;
}

bool connected_without_edge(const Graph &graph, int removed)
{
    std::vector<std::vector<int>> adj(graph.vertex_count() + 1);
    for (int id = 0; id < graph.edge_count(); id++)
    {
        if (id != removed)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            adj[edge.from].push_back(edge.to);
            adj[edge.to].push_back(edge.from);
        }
    }
    return reaches_all(adj);
}

bool possible_by_deletion(const Graph &graph)
{
    if (!connected_without_edge(graph, -1))
    {
        return false;
    }
    for (int id = 0; id < graph.edge_count(); id++)
    {
        if (!connected_without_edge(graph, id))
        {
            return false;
        }
    }
    return true;
}

bool brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    int m = graph.edge_count();
    for (int mask = 0; mask < (1 << m); mask++)
    {
        std::vector<std::vector<int>> forward(n + 1), backward(n + 1);
        for (int id = 0; id < m; id++)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            int u = edge.from;
            int v = edge.to;
            if (mask & (1 << id))
            {
                std::swap(u, v);
            }
            forward[u].push_back(v);
            backward[v].push_back(u);
        }
        if (reaches_all(forward) && reaches_all(backward))
        {
            return true;
        }
    }
    return false;
}

void check_result(const Graph &graph, const Graph &res)
{
    assert(res.is_directed() && !graph.is_directed());
    assert(res.vertex_count() == graph.vertex_count());
    assert(res.edge_count() == graph.edge_count());
    std::vector<std::vector<int>> forward(res.vertex_count() + 1), backward(res.vertex_count() + 1);
    for (int id = 0; id < graph.edge_count(); id++)
    {
        const Graph::Edge &old = graph.get_edge(id);
        const Graph::Edge &edge = res.get_edge(id);
        assert(edge.weight == old.weight);
        assert((edge.from == old.from && edge.to == old.to) ||
               (edge.from == old.to && edge.to == old.from));
        forward[edge.from].push_back(edge.to);
        backward[edge.to].push_back(edge.from);
    }
    assert(reaches_all(forward) && reaches_all(backward));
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

void check(const Graph &graph)
{
    bool possible = possible_by_deletion(graph);
    if (graph.edge_count() <= 8)
    {
        assert(possible == brute_force(graph));
    }
    if (!possible)
    {
        expect_throw<std::domain_error>([&] { StrongOrientation::run(graph); });
        return;
    }
    auto res = StrongOrientation::run(graph);
    check_result(graph, res);
    auto repeated = StrongOrientation::run(graph);
    for (int id = 0; id < res.edge_count(); id++)
    {
        assert(res.get_edge(id).from == repeated.get_edge(id).from);
        assert(res.get_edge(id).to == repeated.get_edge(id).to);
    }
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(2));
    expect_throw<std::invalid_argument>([] { StrongOrientation::run(Graph(0, true)); });
    Graph directed(2, true);
    directed.add_edge(1, 2);
    expect_throw<std::invalid_argument>([&] { StrongOrientation::run(directed); });

    Graph parallel(2);
    parallel.add_edge(1, 2, -5);
    parallel.add_edge(1, 2, 100);
    parallel.add_edge(1, 1, 0);
    check(parallel);
    auto pair = StrongOrientation::run(parallel);
    assert(pair.get_edge(0).from == pair.get_edge(1).to);
    assert(pair.get_edge(0).to == pair.get_edge(1).from);
    assert(parallel.get_adj(1).size() == 4);
    Graph loop(1);
    loop.add_edge(1, 1, -10);
    check(loop);
    Graph isolated(3);
    isolated.add_edge(1, 2);
    isolated.add_edge(1, 2);
    check(isolated);

    // A cut vertex is allowed: two triangles share vertex 3, but no edge is a bridge.
    Graph figure_eight(5);
    figure_eight.add_edge(1, 2);
    figure_eight.add_edge(2, 3);
    figure_eight.add_edge(3, 1);
    figure_eight.add_edge(3, 4);
    figure_eight.add_edge(4, 5);
    figure_eight.add_edge(5, 3);
    check(figure_eight);
    auto saved = StrongOrientation::run(figure_eight);
    figure_eight.add_edge(1, 1, 7);
    assert(saved.edge_count() == 6 && figure_eight.edge_count() == 7);
    check(figure_eight);
    Graph bridge(6);
    bridge.add_edge(1, 2);
    bridge.add_edge(2, 3);
    bridge.add_edge(3, 1);
    bridge.add_edge(3, 4);
    bridge.add_edge(4, 5);
    bridge.add_edge(5, 6);
    bridge.add_edge(6, 4);
    check(bridge);

    // Exhaust all simple graphs on up to five vertices.
    for (int n = 1; n <= 5; n++)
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
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 10;
        Graph graph(n);
        int m = rng() % 35;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        check(graph);
    }

    Graph cycle(100000);
    for (int u = 1; u < cycle.vertex_count(); u++)
    {
        cycle.add_edge(u, u + 1);
    }
    expect_throw<std::domain_error>([&] { StrongOrientation::run(cycle); });
    cycle.add_edge(100000, 1);
    check_result(cycle, StrongOrientation::run(cycle));

    std::cout << "All strong-orientation tests passed.\n";
    return 0;
}
