#include "prim.hpp"
#include "kruskal.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <random>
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

int component_count(const Graph &graph, const std::vector<int> &ids)
{
    int n = graph.vertex_count();
    std::vector<std::vector<int>> adj(n + 1);
    for (int id : ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        adj[edge.from].push_back(edge.to);
        adj[edge.to].push_back(edge.from);
    }
    std::vector<bool> visited(n + 1, false);
    int count = 0;
    for (int root = 1; root <= n; root++)
    {
        if (visited[root])
        {
            continue;
        }
        count++;
        visited[root] = true;
        std::vector<int> st{root};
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
    }
    return count;
}

std::vector<int> all_edges(const Graph &graph)
{
    std::vector<int> ids(graph.edge_count());
    std::iota(ids.begin(), ids.end(), 0);
    return ids;
}

void check_result(const Graph &graph, const SpanningTreeResult &res)
{
    int components = component_count(graph, all_edges(graph));
    assert(res.components == components);
    assert(res.is_tree() == (components == 1));
    assert(static_cast<int>(res.edge_ids.size()) == graph.vertex_count() - components);
    assert(component_count(graph, res.edge_ids) == components);
    std::vector<bool> used(graph.edge_count(), false);
    long long weight = 0;
    for (int id : res.edge_ids)
    {
        assert(id >= 0 && id < graph.edge_count() && !used[id]);
        used[id] = true;
        const Graph::Edge &edge = graph.get_edge(id);
        assert(edge.from != edge.to);
        weight = spanning_tree_detail::checked_add(weight, edge.weight);
    }
    assert(res.total_weight == weight);
}

long long brute_force(const Graph &graph)
{
    int components = component_count(graph, all_edges(graph));
    int required = graph.vertex_count() - components;
    bool found = false;
    long long best = 0;
    for (int mask = 0; mask < (1 << graph.edge_count()); mask++)
    {
        std::vector<int> ids;
        long long weight = 0;
        for (int id = 0; id < graph.edge_count(); id++)
        {
            if (mask & (1 << id))
            {
                ids.push_back(id);
                weight += graph.get_edge(id).weight;
            }
        }
        if (static_cast<int>(ids.size()) == required &&
            component_count(graph, ids) == components)
        {
            if (!found || weight < best)
            {
                found = true;
                best = weight;
            }
        }
    }
    assert(found);
    return best;
}

void check(const Graph &graph, bool brute = true)
{
    auto prim = Prim::run(graph);
    auto kruskal = Kruskal::run(graph);
    check_result(graph, prim);
    check_result(graph, kruskal);
    assert(prim.total_weight == kruskal.total_weight);
    if (brute)
    {
        assert(prim.total_weight == brute_force(graph));
    }
    assert(Prim::run(graph).edge_ids == prim.edge_ids);
    assert(Kruskal::run(graph).edge_ids == kruskal.edge_ids);
}

void check_disjoint_set()
{
    DisjointSet empty(0);
    assert(empty.component_count() == 0);
    expect_throw<std::out_of_range>([&] { empty.find(1); });
    expect_throw<std::invalid_argument>([] { DisjointSet invalid(-1); });
    DisjointSet sets(5);
    assert(sets.component_count() == 5 && sets.component_size(1) == 1);
    assert(sets.unite(1, 2) && sets.unite(3, 4));
    assert(!sets.unite(2, 1) && !sets.unite(5, 5));
    assert(sets.unite(2, 4));
    assert(sets.connected(1, 3) && !sets.connected(1, 5));
    assert(sets.component_count() == 2 && sets.component_size(4) == 4);
    DisjointSet copy = sets;
    assert(copy.unite(1, 5));
    assert(copy.component_count() == 1 && sets.component_count() == 2);
    expect_throw<std::out_of_range>([&] { sets.find(0); });
    expect_throw<std::out_of_range>([&] { sets.unite(1, 6); });
    expect_throw<std::out_of_range>([&] { sets.connected(-1, 1); });
    expect_throw<std::out_of_range>([&] { sets.component_size(6); });
    assert(sets.component_count() == 2);
    DisjointSet large(100000);
    for (int u = 1; u < 100000; u++)
    {
        assert(large.unite(u, u + 1));
    }
    assert(large.component_count() == 1 && large.component_size(100000) == 100000);
}

int main()
{
    check_disjoint_set();
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    assert(!Prim::run(Graph(0)).is_tree());
    assert(Prim::run(Graph(1)).is_tree());

    Graph graph(5);
    graph.add_edge(1, 2, 4);
    graph.add_edge(1, 2, -2);
    graph.add_edge(2, 3, 1);
    graph.add_edge(1, 3, 5);
    graph.add_edge(3, 3, -100);
    graph.add_edge(4, 4, -100);
    check(graph);
    auto saved = Prim::run(graph);
    assert(saved.total_weight == -1 && saved.components == 3);
    assert(graph.edge_count() == 6 && graph.get_adj(5).empty());
    graph.add_edge(3, 4, 0);
    assert(saved.components == 3 && Prim::run(graph).components == 2);
    check(graph);

    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    for (long long weight : {maximum, minimum})
    {
        Graph boundary(2);
        boundary.add_edge(1, 2, weight);
        boundary.add_edge(1, 1, minimum);
        check(boundary, false);
        assert(Prim::run(boundary).total_weight == weight);
    }
    for (bool positive : {true, false})
    {
        Graph overflow(3);
        overflow.add_edge(1, 2, positive ? maximum : minimum);
        overflow.add_edge(2, 3, positive ? 1 : -1);
        expect_throw<std::overflow_error>([&] { Prim::run(overflow); });
        expect_throw<std::overflow_error>([&] { Kruskal::run(overflow); });
    }
    for (int n : {0, 2})
    {
        Graph directed(n, true);
        expect_throw<std::invalid_argument>([&] { Prim::run(directed); });
        expect_throw<std::invalid_argument>([&] { Kruskal::run(directed); });
    }

    std::mt19937 rng(20261213);
    for (int test = 0; test < 1000; test++)
    {
        int n = 1 + rng() % 7;
        Graph random_graph(n);
        int m = rng() % 13;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            int weight = static_cast<int>(rng() % 21) - 10;
            random_graph.add_edge(u, v, weight);
        }
        check(random_graph);
    }

    Graph dense(200);
    for (int u = 1; u <= 200; u++)
    {
        for (int v = u + 1; v <= 200; v++)
        {
            dense.add_edge(u, v, static_cast<int>(rng() % 2001) - 1000);
        }
    }
    check(dense, false);

    Graph chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1, 1000000000LL);
    }
    check(chain, false);
    assert(Prim::run(chain).total_weight == 99999000000000LL);

    std::cout << "All spanning-tree and disjoint-set tests passed.\n";
    return 0;
}
