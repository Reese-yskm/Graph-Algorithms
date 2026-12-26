#include "bipartite_matching.hpp"
#include "bipartite.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

int brute_force(const Graph &graph, const std::vector<int> &left)
{
    std::vector<bool> is_left(graph.vertex_count() + 1, false);
    for (int u : left)
    {
        is_left[u] = true;
    }
    std::vector<int> right_index(graph.vertex_count() + 1, -1);
    int right_size = 0;
    for (int u = 1; u <= graph.vertex_count(); u++)
    {
        if (!is_left[u])
        {
            right_index[u] = right_size++;
        }
    }
    std::vector<int> dp(1 << right_size, -1);
    dp[0] = 0;
    for (int u : left)
    {
        std::vector<int> next = dp;
        for (int mask = 0; mask < (1 << right_size); mask++)
        {
            if (dp[mask] == -1)
            {
                continue;
            }
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                assert(right_index[v] != -1);
                int bit = 1 << right_index[v];
                if (!(mask & bit))
                {
                    next[mask | bit] = std::max(next[mask | bit], dp[mask] + 1);
                }
            }
        }
        dp = std::move(next);
    }
    return *std::max_element(dp.begin(), dp.end());
}

void check_result(const Graph &graph, const BipartiteMatchingResult &res)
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
        assert(u != v);
        assert(!used[u] && !used[v]);
        used[u] = used[v] = true;
        assert(res.match[u] == v && res.match[v] == u);
    }
    for (int u = 1; u <= n; u++)
    {
        assert(used[u] == (res.match[u] != -1));
    }
}

void check(const Graph &graph, const std::vector<int> &known_left)
{
    BipartiteMatchingResult res = BipartiteMatching::run(graph);
    check_result(graph, res);
    assert(res.size == brute_force(graph, known_left));
    auto again = BipartiteMatching::run(graph);
    assert(again.match == res.match && again.edge_ids == res.edge_ids);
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

int main()
{
    check(Graph(0), {});
    check(Graph(5), {});
    check(Graph(5), {1, 2, 3, 4, 5});
    check(Graph(5), {1, 2});

    Graph graph(4);
    graph.add_edge(1, 3, -100);
    graph.add_edge(1, 4, 0);
    graph.add_edge(3, 2, 100);
    graph.add_edge(1, 3);
    check(graph, {1, 2});
    auto saved = BipartiteMatching::run(graph);
    assert(saved.size == 2);
    assert(saved.match[1] == 4 && saved.match[2] == 3);
    assert(graph.edge_count() == 4 && graph.get_adj(1).size() == 3);

    Graph other(6);
    other.add_edge(1, 6);
    check(other, {1, 2, 3, 4});
    check(graph, {1, 2});
    other.add_edge(2, 5);
    assert(BipartiteMatching::run(other).size == 2);
    check_result(graph, saved);

    expect_throw<std::invalid_argument>([] { BipartiteMatching::run(Graph(0, true)); });
    Graph directed(2, true);
    directed.add_edge(1, 2);
    expect_throw<std::invalid_argument>([&] { BipartiteMatching::run(directed); });
    Graph non_contiguous(3);
    non_contiguous.add_edge(1, 2);
    non_contiguous.add_edge(2, 3);
    check(non_contiguous, {1, 3});
    auto original_ids = BipartiteMatching::run(non_contiguous);
    assert(original_ids.size == 1 && original_ids.match.size() == 4);
    Graph invalid(6);
    invalid.add_edge(1, 2);
    invalid.add_edge(4, 5);
    invalid.add_edge(5, 6);
    invalid.add_edge(6, 4);
    expect_throw<std::invalid_argument>([&] { BipartiteMatching::run(invalid); });
    Graph loop(2);
    loop.add_edge(1, 1);
    expect_throw<std::invalid_argument>([&] { BipartiteMatching::run(loop); });
    Graph later_loop(4);
    later_loop.add_edge(1, 2);
    later_loop.add_edge(4, 4);
    expect_throw<std::invalid_argument>([&] { BipartiteMatching::run(later_loop); });

    // Exhaust every simple graph with three vertices on each side.
    for (int mask = 0; mask < (1 << 9); mask++)
    {
        Graph small(6);
        for (int u = 1; u <= 3; u++)
        {
            for (int v = 1; v <= 3; v++)
            {
                if (mask & (1 << ((u - 1) * 3 + v - 1)))
                {
                    small.add_edge(u, 3 + v);
                }
            }
        }
        check(small, {1, 2, 3});
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 2000; test++)
    {
        int left = rng() % 9;
        int right = rng() % 9;
        Graph random_graph(left + right);
        std::vector<int> labels;
        for (int u = 1; u <= left + right; u++)
        {
            labels.push_back(u);
        }
        std::shuffle(labels.begin(), labels.end(), rng);
        std::vector<int> known_left(labels.begin(), labels.begin() + left);
        if (left > 0 && right > 0)
        {
            int m = rng() % 60;
            for (int i = 0; i < m; i++)
            {
                int u = labels[rng() % left];
                int v = labels[left + rng() % right];
                if (rng() % 2 == 1)
                {
                    std::swap(u, v);
                }
                random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
            }
        }
        check(random_graph, known_left);
    }

    // Arbitrary graphs must agree with the separate bipartite predicate.
    for (int test = 0; test < 500; test++)
    {
        int n = 1 + rng() % 10;
        Graph arbitrary(n);
        int m = rng() % 25;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            arbitrary.add_edge(u, v);
        }
        if (Bipartite::run(arbitrary))
        {
            check_result(arbitrary, BipartiteMatching::run(arbitrary));
        }
        else
        {
            expect_throw<std::invalid_argument>([&] { BipartiteMatching::run(arbitrary); });
        }
    }

    // Phase two must traverse an alternating path through every left vertex.
    const int k = 50000;
    Graph large(2 * k);
    for (int u = 1; u < k; u++)
    {
        large.add_edge(u, k + u);
        large.add_edge(u, k + u + 1);
    }
    large.add_edge(k, k + 1);
    auto res = BipartiteMatching::run(large);
    check_result(large, res);
    assert(res.size == k && res.match[k] == k + 1);
    for (int u = 1; u < k; u++)
    {
        assert(res.match[u] == k + u + 1);
    }

    std::cout << "All bipartite-matching tests passed.\n";
    return 0;
}
