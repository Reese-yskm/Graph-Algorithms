#include "minimum_weight_perfect_matching.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

const long long inf = 1000000000000LL;

long long solve_mask(int mask, const std::vector<std::vector<long long>> &cost,
                     std::vector<long long> &memo)
{
    if (memo[mask] != inf + 1)
    {
        return memo[mask];
    }
    int u = 0;
    while (!(mask & (1 << u)))
    {
        u++;
    }
    int rest = mask ^ (1 << u);
    long long best = inf;
    for (int v = u + 1; v < static_cast<int>(cost.size()); v++)
    {
        if ((rest & (1 << v)) && cost[u][v] != inf)
        {
            long long tail = solve_mask(rest ^ (1 << v), cost, memo);
            if (tail != inf)
            {
                best = std::min(best, cost[u][v] + tail);
            }
        }
    }
    return memo[mask] = best;
}

long long brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    std::vector<std::vector<long long>> cost(n, std::vector<long long>(n, inf));
    for (const Graph::Edge &edge : graph.get_edges())
    {
        if (edge.from != edge.to)
        {
            int u = edge.from - 1;
            int v = edge.to - 1;
            cost[u][v] = cost[v][u] = std::min(cost[u][v], edge.weight);
        }
    }
    std::vector<long long> memo(1 << n, inf + 1);
    memo[0] = 0;
    return solve_mask((1 << n) - 1, cost, memo);
}

void check_result(const Graph &graph, const WeightedMatchingResult &res)
{
    int n = graph.vertex_count();
    assert(res.size == n / 2 && res.edge_ids.size() == static_cast<std::size_t>(res.size));
    assert(res.match.size() == static_cast<std::size_t>(n) + 1 && res.match[0] == -1);
    std::vector<bool> used(n + 1, false);
    long long total = 0;
    for (int id : res.edge_ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        assert(edge.from != edge.to && !used[edge.from] && !used[edge.to]);
        used[edge.from] = used[edge.to] = true;
        assert(res.match[edge.from] == edge.to && res.match[edge.to] == edge.from);
        total = weighted_matching_detail::add(total, edge.weight);
    }
    for (int u = 1; u <= n; u++)
    {
        assert(used[u]);
    }
    assert(total == res.total_weight);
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
    long long expected = brute_force(graph);
    if (expected == inf)
    {
        expect_throw<std::domain_error>([&] { MinimumWeightPerfectMatching::run(graph); });
    }
    else
    {
        auto res = MinimumWeightPerfectMatching::run(graph);
        check_result(graph, res);
        assert(res.total_weight == expected);
        auto again = MinimumWeightPerfectMatching::run(graph);
        assert(again.match == res.match && again.edge_ids == res.edge_ids);
    }
}

int main()
{
    check(Graph(0));
    check(Graph(2));
    expect_throw<std::domain_error>([] { MinimumWeightPerfectMatching::run(Graph(3)); });
    expect_throw<std::invalid_argument>([] { MinimumWeightPerfectMatching::run(Graph(2, true)); });
    Graph loops(2);
    loops.add_edge(1, 1, -1000);
    loops.add_edge(2, 2, -1000);
    check(loops);

    // The heaviest edge cannot replace the requirement to cover all vertices.
    Graph sparse(4);
    sparse.add_edge(1, 2, -1000);
    sparse.add_edge(1, 3, 5);
    sparse.add_edge(2, 4, 6);
    sparse.add_edge(1, 3, 100);
    sparse.add_edge(1, 1, -5000);
    check(sparse);
    assert(MinimumWeightPerfectMatching::run(sparse).total_weight == 11);
    assert(sparse.edge_count() == 5 && sparse.get_edge(0).weight == -1000);

    for (long long weight : {std::numeric_limits<long long>::min(),
                             std::numeric_limits<long long>::max()})
    {
        Graph boundary(2);
        boundary.add_edge(1, 2, weight);
        auto res = MinimumWeightPerfectMatching::run(boundary);
        check_result(boundary, res);
        assert(res.total_weight == weight);
    }
    Graph overflow(4);
    overflow.add_edge(1, 2, std::numeric_limits<long long>::max());
    overflow.add_edge(3, 4, std::numeric_limits<long long>::max());
    expect_throw<std::overflow_error>([&] { MinimumWeightPerfectMatching::run(overflow); });

    // All simple graphs on six vertices, with deterministic signed edge costs.
    for (int mask = 0; mask < (1 << 15); mask++)
    {
        Graph graph(6);
        int bit = 0;
        for (int u = 1; u <= 6; u++)
        {
            for (int v = u + 1; v <= 6; v++)
            {
                if (mask & (1 << bit))
                {
                    graph.add_edge(u, v, (u * 17 + v * 31 + mask % 7) % 23 - 11);
                }
                bit++;
            }
        }
        check(graph);
    }

    std::mt19937 rng(20261213);
    for (int test = 0; test < 4000; test++)
    {
        int n = 2 * (1 + rng() % 6);
        Graph graph(n);
        if (test % 2 == 0)
        {
            for (int u = 1; u <= n; u++)
            {
                for (int v = u + 1; v <= n; v++)
                {
                    graph.add_edge(u, v, static_cast<int>(rng() % 101) - 50);
                }
            }
        }
        else
        {
            int m = rng() % 60;
            for (int i = 0; i < m; i++)
            {
                int u = 1 + rng() % n;
                int v = 1 + rng() % n;
                graph.add_edge(u, v, static_cast<int>(rng() % 101) - 50);
            }
        }
        check(graph);
    }

    Graph complete(200);
    long long expected = 0;
    for (int u = 1; u <= 200; u++)
    {
        for (int v = u + 1; v <= 200; v++)
        {
            bool paired = u % 2 == 1 && v == u + 1;
            complete.add_edge(u, v, paired ? -1 : 1000 + static_cast<int>(rng() % 100));
            if (paired)
            {
                expected--;
            }
        }
    }
    auto res = MinimumWeightPerfectMatching::run(complete);
    check_result(complete, res);
    assert(res.total_weight == expected);

    std::cout << "All minimum-weight perfect-matching tests passed.\n";
    return 0;
}
