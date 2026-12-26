#include "edmonds_karp.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <queue>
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

long long brute_force_cut(const FlowNetwork &network, int source, int sink)
{
    long long best = std::numeric_limits<long long>::max();
    for (int mask = 0; mask < (1 << network.vertex_count()); mask++)
    {
        if (!(mask & (1 << (source - 1))) || (mask & (1 << (sink - 1))))
        {
            continue;
        }
        long long capacity = 0;
        for (const FlowNetwork::Edge &edge : network.get_edges())
        {
            if ((mask & (1 << (edge.from - 1))) && !(mask & (1 << (edge.to - 1))))
            {
                capacity += edge.capacity;
            }
        }
        best = std::min(best, capacity);
    }
    return best;
}

void check_result(const FlowNetwork &network, const MaxFlowResult &res)
{
    int n = network.vertex_count();
    assert(res.flow.size() == static_cast<std::size_t>(network.edge_count()));
    assert(res.source_side.size() == static_cast<std::size_t>(n) + 1);
    assert(res.source_side[res.source] && !res.source_side[res.sink]);
    std::vector<long long> balance(n + 1, 0);
    std::vector<std::vector<int>> residual(n + 1);
    long long cut = 0;
    for (int id = 0; id < network.edge_count(); id++)
    {
        const FlowNetwork::Edge &edge = network.get_edge(id);
        long long flow = res.flow[id];
        assert(flow >= 0 && flow <= edge.capacity);
        if (edge.from == edge.to)
        {
            assert(flow == 0);
        }
        balance[edge.from] -= flow;
        balance[edge.to] += flow;
        if (flow < edge.capacity)
        {
            residual[edge.from].push_back(edge.to);
        }
        if (flow > 0)
        {
            residual[edge.to].push_back(edge.from);
        }
        if (res.source_side[edge.from] && !res.source_side[edge.to])
        {
            assert(flow == edge.capacity);
            cut += edge.capacity;
        }
    }
    assert(cut == res.value);
    for (int u = 1; u <= n; u++)
    {
        long long expected = u == res.source ? -res.value : (u == res.sink ? res.value : 0);
        assert(balance[u] == expected);
    }
    std::vector<bool> reached(n + 1, false);
    reached[res.source] = true;
    std::queue<int> q;
    q.push(res.source);
    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        for (int v : residual[u])
        {
            if (!reached[v])
            {
                reached[v] = true;
                q.push(v);
            }
        }
    }
    assert(reached == res.source_side);
}

void check(const FlowNetwork &network, int source, int sink)
{
    auto res = EdmondsKarp::run(network, source, sink);
    check_result(network, res);
    assert(res.value == brute_force_cut(network, source, sink));
    auto repeated = EdmondsKarp::run(network, source, sink);
    assert(res.flow == repeated.flow && res.source_side == repeated.source_side);
}

int main()
{
    FlowNetwork empty(0);
    assert(empty.vertex_count() == 0 && empty.edge_count() == 0);
    expect_throw<std::invalid_argument>([] { FlowNetwork invalid(-1); });
    expect_throw<std::out_of_range>([&] { empty.add_edge(1, 1, 1); });
    expect_throw<std::out_of_range>([&] { EdmondsKarp::run(empty, 1, 2); });
    check(FlowNetwork(2), 1, 2);
    FlowNetwork zero(2);
    zero.add_edge(1, 2, 0);
    check(zero, 1, 2);

    FlowNetwork sample(7);
    for (const auto &edge : std::vector<std::vector<int>>{
             {1, 2, 5}, {1, 3, 6}, {1, 4, 5}, {2, 3, 2}, {2, 5, 3},
             {3, 2, 2}, {3, 4, 3}, {3, 5, 3}, {3, 6, 7}, {4, 6, 5},
             {5, 6, 1}, {6, 5, 1}, {5, 7, 8}, {6, 7, 7}})
    {
        sample.add_edge(edge[0], edge[1], edge[2]);
    }
    check(sample, 1, 7);
    assert(EdmondsKarp::run(sample, 1, 7).value == 14);
    assert(sample.edge_count() == 14 && sample.get_edge(0).capacity == 5);

    // The second augmentation must undo edge 2 -> 4 via its reverse residual edge.
    FlowNetwork reroute(6);
    reroute.add_edge(1, 2, 1);
    reroute.add_edge(1, 3, 1);
    reroute.add_edge(2, 4, 1);
    reroute.add_edge(2, 5, 1);
    reroute.add_edge(3, 4, 1);
    reroute.add_edge(4, 6, 1);
    reroute.add_edge(5, 6, 1);
    check(reroute, 1, 6);
    auto routed = EdmondsKarp::run(reroute, 1, 6);
    assert(routed.value == 2 && routed.flow[2] == 0 && routed.flow[3] == 1);
    FlowNetwork parallel(3);
    parallel.add_edge(1, 2, 3);
    parallel.add_edge(1, 2, 5);
    parallel.add_edge(2, 1, 9);
    parallel.add_edge(2, 3, 20);
    parallel.add_edge(1, 1, 100);
    parallel.add_edge(2, 2, 100);
    parallel.add_edge(3, 3, 100);
    check(parallel, 1, 3);
    assert(EdmondsKarp::run(parallel, 1, 3).value == 8);
    check(parallel, 3, 1);

    auto saved = EdmondsKarp::run(parallel, 1, 3);
    FlowNetwork copy = parallel;
    copy.add_edge(1, 3, 1);
    assert(parallel.edge_count() == 7 && copy.edge_count() == 8);
    assert(EdmondsKarp::run(copy, 1, 3).value == 9 && saved.value == 8);
    check(sample, 1, 7);
    expect_throw<std::out_of_range>([&] { parallel.add_edge(0, 1, 1); });
    expect_throw<std::out_of_range>([&] { parallel.get_edge(-1); });
    expect_throw<std::out_of_range>([&] { parallel.get_edge(7); });
    expect_throw<std::invalid_argument>([&] { parallel.add_edge(1, 2, -1); });
    expect_throw<std::invalid_argument>([&] { EdmondsKarp::run(parallel, 1, 1); });
    expect_throw<std::out_of_range>([&] { EdmondsKarp::run(parallel, 0, 3); });
    expect_throw<std::out_of_range>([&] { EdmondsKarp::run(parallel, 1, 4); });

    Graph graph(3, true);
    graph.add_edge(1, 2, 4);
    graph.add_edge(2, 3, 3);
    FlowNetwork converted(graph);
    assert(converted.edge_count() == 2 && converted.get_edge(0).capacity == 4);
    graph.add_edge(1, 3, 100);
    assert(converted.edge_count() == 2);
    assert(EdmondsKarp::run(converted, 1, 3).value == 3);
    expect_throw<std::invalid_argument>([] { FlowNetwork invalid(Graph(2)); });
    Graph negative(2, true);
    negative.add_edge(1, 2, -1);
    expect_throw<std::invalid_argument>([&] { FlowNetwork invalid(negative); });

    const long long maximum = std::numeric_limits<long long>::max();
    FlowNetwork boundary(2);
    boundary.add_edge(1, 2, maximum);
    auto high = EdmondsKarp::run(boundary, 1, 2);
    check_result(boundary, high);
    assert(high.value == maximum);
    boundary.add_edge(1, 2, 1);
    expect_throw<std::overflow_error>([&] { EdmondsKarp::run(boundary, 1, 2); });
    FlowNetwork huge_capacity(4);
    huge_capacity.add_edge(1, 2, maximum);
    huge_capacity.add_edge(1, 3, maximum);
    huge_capacity.add_edge(2, 4, 1);
    huge_capacity.add_edge(3, 4, 1);
    auto small = EdmondsKarp::run(huge_capacity, 1, 4);
    check_result(huge_capacity, small);
    assert(small.value == 2);

    std::mt19937 rng(20261213);
    for (int test = 0; test < 2000; test++)
    {
        int n = 2 + rng() % 7;
        FlowNetwork network(n);
        int m = rng() % 40;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            network.add_edge(u, v, rng() % 21);
        }
        int source = 1 + rng() % n;
        int sink = 1 + rng() % n;
        if (sink == source)
        {
            sink = sink % n + 1;
        }
        check(network, source, sink);
    }

    FlowNetwork chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1, 1);
    }
    auto large = EdmondsKarp::run(chain, 1, 100000);
    check_result(chain, large);
    assert(large.value == 1);

    std::cout << "All max-flow and flow-network tests passed.\n";
    return 0;
}
