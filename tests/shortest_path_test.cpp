#include "dijkstra.hpp"
#include "bellman_ford.hpp"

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

void check_paths(const Graph &graph, const ShortestPathResult &res)
{
    bool negative = false;
    for (int v = 1; v <= graph.vertex_count(); v++)
    {
        if (res.state[v] == ShortestPathState::NegativeInfinity)
        {
            negative = true;
            assert(res.dist[v] == 0 && res.pre[v] == -1 && res.pre_edge[v] == -1);
            expect_throw<std::domain_error>([&] { res.path_to(v); });
            continue;
        }
        auto path = res.path_to(v);
        if (res.state[v] == ShortestPathState::Unreachable)
        {
            assert(path.empty());
            assert(res.dist[v] == 0 && res.pre[v] == -1 && res.pre_edge[v] == -1);
            continue;
        }
        assert(!path.empty() && path.size() <= static_cast<std::size_t>(graph.vertex_count()));
        assert(path.front() == res.source && path.back() == v);
        long long sum = 0;
        for (std::size_t i = 1; i < path.size(); i++)
        {
            int id = res.pre_edge[path[i]];
            assert(res.pre[path[i]] == path[i - 1]);
            assert(graph.next_vertex(path[i - 1], id) == path[i]);
            sum = shortest_path_detail::checked_add(sum, graph.get_edge(id).weight);
        }
        assert(sum == res.dist[v]);
    }
    assert(res.has_negative_cycle() == negative);
}

void compare_floyd(const Graph &graph)
{
    int n = graph.vertex_count();
    const long long inf = 1000000000;
    std::vector<std::vector<long long>> dist(n + 1, std::vector<long long>(n + 1, inf));
    bool nonnegative = true;
    for (int u = 1; u <= n; u++)
    {
        dist[u][u] = 0;
    }
    for (const Graph::Edge &edge : graph.get_edges())
    {
        nonnegative = nonnegative && edge.weight >= 0;
        dist[edge.from][edge.to] = std::min(dist[edge.from][edge.to], edge.weight);
        if (!graph.is_directed())
        {
            dist[edge.to][edge.from] = std::min(dist[edge.to][edge.from], edge.weight);
        }
    }
    for (int k = 1; k <= n; k++)
    {
        for (int u = 1; u <= n; u++)
        {
            for (int v = 1; v <= n; v++)
            {
                if (dist[u][k] != inf && dist[k][v] != inf)
                {
                    dist[u][v] = std::min(dist[u][v], dist[u][k] + dist[k][v]);
                }
            }
        }
    }
    for (int source = 1; source <= n; source++)
    {
        auto res = BellmanFord::run(graph, source);
        check_paths(graph, res);
        for (int v = 1; v <= n; v++)
        {
            bool affected = false;
            for (int k = 1; k <= n; k++)
            {
                if (dist[source][k] != inf && dist[k][k] < 0 && dist[k][v] != inf)
                {
                    affected = true;
                }
            }
            ShortestPathState state = affected ? ShortestPathState::NegativeInfinity :
                (dist[source][v] == inf ? ShortestPathState::Unreachable : ShortestPathState::Finite);
            assert(res.state[v] == state);
            if (state == ShortestPathState::Finite)
            {
                assert(res.dist[v] == dist[source][v]);
            }
        }
        if (nonnegative)
        {
            auto dj = Dijkstra::run(graph, source);
            check_paths(graph, dj);
            assert(dj.state == res.state && dj.dist == res.dist);
        }
    }
}

int main()
{
    compare_floyd(Graph(1));
    compare_floyd(Graph(5));
    Graph graph(5, true);
    graph.add_edge(1, 2, 10);
    graph.add_edge(1, 3, 1);
    graph.add_edge(3, 2, 2);
    graph.add_edge(2, 4, 0);
    graph.add_edge(1, 2, 5);
    graph.add_edge(3, 3, 0);
    compare_floyd(graph);
    auto saved = Dijkstra::run(graph, 1);
    assert((saved.path_to(4) == std::vector<int>{1, 3, 2, 4}));
    assert(saved.dist[4] == 3 && saved.path_to(5).empty());
    assert(graph.edge_count() == 6 && graph.get_adj(1).size() == 3);
    assert(Dijkstra::run(graph, 1).pre == saved.pre);
    graph.add_edge(1, 4, 1);
    assert(saved.dist[4] == 3 && Dijkstra::run(graph, 1).dist[4] == 1);

    Graph negative(7, true);
    negative.add_edge(1, 2, 1);
    negative.add_edge(2, 3, -2);
    negative.add_edge(3, 2, 1);
    negative.add_edge(3, 4, 2);
    negative.add_edge(1, 5, -1);
    negative.add_edge(5, 6, 3);
    compare_floyd(negative);
    auto res = BellmanFord::run(negative, 1);
    assert(res.has_negative_cycle());
    assert(res.state[1] == ShortestPathState::Finite);
    assert(res.state[2] == ShortestPathState::NegativeInfinity);
    assert(res.state[4] == ShortestPathState::NegativeInfinity);
    assert(res.dist[5] == -1 && res.dist[6] == 2);
    assert(res.state[7] == ShortestPathState::Unreachable);
    assert((res.path_to(6) == std::vector<int>{1, 5, 6}));
    expect_throw<std::invalid_argument>([&] { Dijkstra::run(negative, 1); });

    Graph unreachable_cycle(4, true);
    unreachable_cycle.add_edge(1, 2, 5);
    unreachable_cycle.add_edge(3, 4, -1);
    unreachable_cycle.add_edge(4, 3, 0);
    compare_floyd(unreachable_cycle);
    assert(!BellmanFord::run(unreachable_cycle, 1).has_negative_cycle());
    expect_throw<std::invalid_argument>([&] { Dijkstra::run(unreachable_cycle, 1); });
    Graph loop(1);
    loop.add_edge(1, 1, -1);
    compare_floyd(loop);
    expect_throw<std::domain_error>([&] { BellmanFord::run(loop, 1).path_to(1); });
    Graph undirected(3);
    undirected.add_edge(1, 2, -1);
    compare_floyd(undirected);

    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    Graph boundary(3, true);
    boundary.add_edge(1, 2, maximum);
    boundary.add_edge(2, 3, 0);
    auto high = Dijkstra::run(boundary, 1);
    check_paths(boundary, high);
    assert(high.dist[3] == maximum && high.state[3] == ShortestPathState::Finite);
    assert(BellmanFord::run(boundary, 1).dist == high.dist);
    Graph low_graph(3, true);
    low_graph.add_edge(1, 2, minimum);
    low_graph.add_edge(2, 3, 0);
    auto low = BellmanFord::run(low_graph, 1);
    check_paths(low_graph, low);
    assert(low.dist[3] == minimum && !low.has_negative_cycle());
    boundary.add_edge(2, 3, 1);
    expect_throw<std::overflow_error>([&] { Dijkstra::run(boundary, 1); });
    expect_throw<std::overflow_error>([&] { BellmanFord::run(boundary, 1); });
    low_graph.add_edge(2, 3, -1);
    expect_throw<std::overflow_error>([&] { BellmanFord::run(low_graph, 1); });

    for (int source : {0, 6})
    {
        expect_throw<std::out_of_range>([&] { Dijkstra::run(graph, source); });
        expect_throw<std::out_of_range>([&] { BellmanFord::run(graph, source); });
        expect_throw<std::out_of_range>([&] { saved.path_to(source); });
    }
    expect_throw<std::out_of_range>([] { Dijkstra::run(Graph(0), 1); });
    expect_throw<std::out_of_range>([] { BellmanFord::run(Graph(0), 1); });
    auto detached = []
    {
        Graph temporary(2);
        temporary.add_edge(1, 2, 7);
        return Dijkstra::run(temporary, 1);
    }();
    assert((detached.path_to(2) == std::vector<int>{1, 2}));
    assert(Dijkstra::run(graph, 1).dist[4] == 1);

    std::mt19937 rng(20261213);
    for (int test = 0; test < 1500; test++)
    {
        int n = 1 + rng() % 8;
        Graph random_graph(n, rng() % 2 == 1);
        int m = rng() % 25;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            int weight = static_cast<int>(rng() % 14) - (test % 2 == 0 ? 5 : 0);
            random_graph.add_edge(u, v, weight);
        }
        compare_floyd(random_graph);
    }

    Graph chain(100000, true);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1, 1000000000LL);
    }
    auto large = Dijkstra::run(chain, 1);
    assert(large.dist[100000] == 99999000000000LL);
    assert(large.path_to(100000).size() == 100000);

    // Reverse insertion order forces all n-1 Bellman-Ford rounds.
    Graph reverse_chain(500, true);
    for (int u = 499; u >= 1; u--)
    {
        reverse_chain.add_edge(u, u + 1, -1);
    }
    auto rounds = BellmanFord::run(reverse_chain, 1);
    assert(rounds.dist[500] == -499 && !rounds.has_negative_cycle());
    assert(rounds.path_to(500).size() == 500);

    std::cout << "All shortest-path tests passed.\n";
    return 0;
}
