#include "floyd.hpp"
#include "johnson.hpp"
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

void check_paths(const Graph &graph, const AllPairsShortestPathResult &res)
{
    int n = graph.vertex_count();
    assert(res.state.size() == static_cast<std::size_t>(n) + 1);
    for (int source = 1; source <= n; source++)
    {
        for (int target = 1; target <= n; target++)
        {
            if (res.state[source][target] == ShortestPathState::NegativeInfinity)
            {
                assert(res.dist[source][target] == 0);
                assert(res.pre[source][target] == -1 && res.pre_edge[source][target] == -1);
                expect_throw<std::domain_error>([&] { res.path(source, target); });
                continue;
            }
            auto path = res.path(source, target);
            if (res.state[source][target] == ShortestPathState::Unreachable)
            {
                assert(path.empty() && res.dist[source][target] == 0);
                assert(res.pre[source][target] == -1 && res.pre_edge[source][target] == -1);
                continue;
            }
            assert(!path.empty() && path.size() <= static_cast<std::size_t>(n));
            assert(path.front() == source && path.back() == target);
            long long sum = 0;
            for (std::size_t i = 1; i < path.size(); i++)
            {
                int id = res.pre_edge[source][path[i]];
                assert(res.pre[source][path[i]] == path[i - 1]);
                assert(graph.next_vertex(path[i - 1], id) == path[i]);
                sum = shortest_path_detail::checked_add(sum, graph.get_edge(id).weight);
            }
            assert(sum == res.dist[source][target]);
        }
    }
}

void check(const Graph &graph)
{
    auto floyd = Floyd::run(graph);
    check_paths(graph, floyd);
    bool negative = false;
    for (int source = 1; source <= graph.vertex_count(); source++)
    {
        auto single = BellmanFord::run(graph, source);
        assert(single.state == floyd.state[source]);
        assert(single.dist == floyd.dist[source]);
        negative = negative || single.has_negative_cycle();
    }
    assert(negative == floyd.has_negative_cycle());
    auto again = Floyd::run(graph);
    assert(again.state == floyd.state && again.dist == floyd.dist);
    if (negative)
    {
        expect_throw<std::domain_error>([&] { Johnson::run(graph); });
    }
    else
    {
        auto johnson = Johnson::run(graph);
        assert(!johnson.has_negative_cycle());
        assert(johnson.state == floyd.state && johnson.dist == floyd.dist);
        check_paths(graph, johnson);
        auto repeated = Johnson::run(graph);
        assert(repeated.state == johnson.state && repeated.dist == johnson.dist);
    }
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    Graph sample(4, true);
    sample.add_edge(1, 2, 2);
    sample.add_edge(1, 3, 3);
    sample.add_edge(2, 3, -1);
    sample.add_edge(3, 1, -1);
    sample.add_edge(2, 4, -1);
    sample.add_edge(3, 4, -2);
    check(sample);
    auto res = Johnson::run(sample);
    assert(res.dist[1][4] == -1);
    assert((res.path(1, 4) == std::vector<int>{1, 2, 3, 4}));
    assert(res.path(4, 1).empty());
    assert((res.path(4, 4) == std::vector<int>{4}));
    assert(sample.edge_count() == 6 && sample.get_edge(2).weight == -1);

    Graph graph(4);
    graph.add_edge(2, 1, 8);
    graph.add_edge(1, 2, 3);
    graph.add_edge(2, 3, 0);
    graph.add_edge(3, 3, 0);
    check(graph);
    auto saved = Floyd::run(graph);
    graph.add_edge(1, 3, 1);
    assert(saved.dist[1][3] == 3 && Floyd::run(graph).dist[1][3] == 1);
    check(sample);

    Graph negative(7, true);
    negative.add_edge(1, 2, 1);
    negative.add_edge(2, 3, -2);
    negative.add_edge(3, 2, 1);
    negative.add_edge(3, 4, 2);
    negative.add_edge(1, 5, -1);
    negative.add_edge(5, 6, 3);
    check(negative);
    auto affected = Floyd::run(negative);
    assert(affected.state[1][4] == ShortestPathState::NegativeInfinity);
    assert(affected.state[1][1] == ShortestPathState::Finite);
    assert(affected.dist[1][6] == 2);
    assert(affected.state[7][2] == ShortestPathState::Unreachable);
    Graph loop(1);
    loop.add_edge(1, 1, -1);
    check(loop);
    Graph undirected_negative(2);
    undirected_negative.add_edge(1, 2, -1);
    check(undirected_negative);

    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    for (long long weight : {maximum, minimum})
    {
        Graph boundary(3, true);
        boundary.add_edge(1, 2, weight);
        boundary.add_edge(2, 3, 0);
        auto a = Floyd::run(boundary);
        auto b = Johnson::run(boundary);
        assert(a.dist == b.dist && a.state == b.state);
        assert(a.dist[1][3] == weight);
        check_paths(boundary, a);
        check_paths(boundary, b);
    }
    Graph overflow(3, true);
    overflow.add_edge(1, 2, maximum);
    overflow.add_edge(2, 3, 1);
    expect_throw<std::overflow_error>([&] { Floyd::run(overflow); });
    expect_throw<std::overflow_error>([&] { Johnson::run(overflow); });
    Graph underflow(3, true);
    underflow.add_edge(1, 2, minimum);
    underflow.add_edge(2, 3, -1);
    expect_throw<std::overflow_error>([&] { Floyd::run(underflow); });
    expect_throw<std::overflow_error>([&] { Johnson::run(underflow); });
    assert(shortest_path_detail::checked_subtract(minimum, minimum) == 0);
    expect_throw<std::overflow_error>([&] { shortest_path_detail::checked_subtract(0, minimum); });
    expect_throw<std::out_of_range>([&] { res.path(0, 1); });
    expect_throw<std::out_of_range>([&] { res.path(1, 5); });
    expect_throw<std::out_of_range>([] { Floyd::run(Graph(0)).path(1, 1); });
    auto detached = []
    {
        Graph temporary(2);
        temporary.add_edge(1, 2, 7);
        return Johnson::run(temporary);
    }();
    assert((detached.path(2, 1) == std::vector<int>{2, 1}));

    std::mt19937 rng(20261213);
    for (int test = 0; test < 1000; test++)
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
        check(random_graph);
    }

    // Generate negative edges without negative cycles via hidden potentials.
    for (int test = 0; test < 500; test++)
    {
        int n = 1 + rng() % 10;
        Graph random_graph(n, true);
        std::vector<int> h(n + 1);
        for (int u = 1; u <= n; u++)
        {
            h[u] = static_cast<int>(rng() % 41) - 20;
        }
        int m = rng() % 40;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            int weight = static_cast<int>(rng() % 10) - h[u] + h[v];
            random_graph.add_edge(u, v, weight);
        }
        check(random_graph);
    }

    Graph dense(80, true);
    for (int u = 1; u <= 80; u++)
    {
        for (int v = 1; v <= 80; v++)
        {
            dense.add_edge(u, v, (u + v) % 7);
        }
    }
    auto dense_floyd = Floyd::run(dense);
    auto dense_johnson = Johnson::run(dense);
    assert(dense_floyd.dist == dense_johnson.dist);
    check_paths(dense, dense_floyd);
    check_paths(dense, dense_johnson);

    Graph chain(500, true);
    for (int u = 499; u >= 1; u--)
    {
        chain.add_edge(u, u + 1, -1);
    }
    auto sparse = Johnson::run(chain);
    assert(sparse.dist[1][500] == -499 && sparse.path(1, 500).size() == 500);
    assert(sparse.state[500][1] == ShortestPathState::Unreachable);

    std::cout << "All all-pairs shortest-path tests passed.\n";
    return 0;
}
