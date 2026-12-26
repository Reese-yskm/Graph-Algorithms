#include "chinese_postman.hpp"

#include <cassert>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <tuple>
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

// Independent oracle: shortest walk in (current vertex, covered-edge mask) states.
long long brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    int m = graph.edge_count();
    if (m == 0)
    {
        return 0;
    }
    const long long inf = 1000000000000LL;
    int start = graph.get_edge(0).from;
    std::vector<std::vector<long long>> dist(1 << m, std::vector<long long>(n + 1, inf));
    using Entry = std::tuple<long long, int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
    dist[0][start] = 0;
    heap.push({0, 0, start});
    while (!heap.empty())
    {
        auto [cur, mask, u] = heap.top();
        heap.pop();
        if (cur != dist[mask][u])
        {
            continue;
        }
        if (mask == (1 << m) - 1 && u == start)
        {
            return cur;
        }
        for (int id : graph.get_adj(u))
        {
            int v = graph.next_vertex(u, id);
            int next_mask = mask | (1 << id);
            long long next = cur + graph.get_edge(id).weight;
            if (next < dist[next_mask][v])
            {
                dist[next_mask][v] = next;
                heap.push({next, next_mask, v});
            }
        }
    }
    return -1;
}

void check_result(const Graph &graph, const ChinesePostmanResult &res)
{
    if (graph.vertex_count() == 0)
    {
        assert(res.vertices.empty() && res.edge_ids.empty() && res.total_weight == 0);
        return;
    }
    assert(res.vertices.size() == res.edge_ids.size() + 1);
    assert(res.vertices.front() == res.vertices.back());
    for (int u : res.vertices)
    {
        assert(u >= 1 && u <= graph.vertex_count());
    }
    std::vector<int> used(graph.edge_count(), 0);
    long long total = 0;
    long long base = 0;
    for (const Graph::Edge &edge : graph.get_edges())
    {
        base = weighted_matching_detail::add(base, edge.weight);
    }
    for (std::size_t i = 0; i < res.edge_ids.size(); i++)
    {
        int id = res.edge_ids[i];
        assert(id >= 0 && id < graph.edge_count());
        assert(graph.next_vertex(res.vertices[i], id) == res.vertices[i + 1]);
        used[id]++;
        total = weighted_matching_detail::add(total, graph.get_edge(id).weight);
    }
    for (int count : used)
    {
        assert(count >= 1);
    }
    assert(total == res.total_weight && res.added_weight == total - base);
}

void check(const Graph &graph)
{
    long long expected = brute_force(graph);
    if (expected == -1)
    {
        expect_throw<std::domain_error>([&] { ChinesePostman::run(graph); });
        return;
    }
    auto res = ChinesePostman::run(graph);
    check_result(graph, res);
    assert(res.total_weight == expected);
    auto again = ChinesePostman::run(graph);
    assert(res.vertices == again.vertices && res.edge_ids == again.edge_ids);
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    Graph path(4);
    path.add_edge(1, 2, 2);
    path.add_edge(2, 3, 3);
    check(path);
    assert(ChinesePostman::run(path).total_weight == 10);
    Graph parallel(3);
    parallel.add_edge(1, 2, 8);
    parallel.add_edge(1, 2, 1);
    parallel.add_edge(1, 2, 3);
    parallel.add_edge(2, 2, 5);
    check(parallel);
    assert(ChinesePostman::run(parallel).total_weight == 18);
    assert(parallel.edge_count() == 4 && parallel.get_edge(0).weight == 8);
    auto saved = ChinesePostman::run(parallel);
    parallel.add_edge(1, 2, 0);
    assert(saved.total_weight == 18);
    check(parallel);
    Graph loops(2);
    loops.add_edge(2, 2, 3);
    loops.add_edge(2, 2, 0);
    check(loops);
    Graph disconnected(4);
    disconnected.add_edge(1, 2, 1);
    disconnected.add_edge(3, 4, 1);
    check(disconnected);
    Graph separate_loops(2);
    separate_loops.add_edge(1, 1, 1);
    separate_loops.add_edge(2, 2, 1);
    check(separate_loops);

    Graph negative(2);
    negative.add_edge(1, 2, -1);
    expect_throw<std::invalid_argument>([&] { ChinesePostman::run(negative); });
    expect_throw<std::invalid_argument>([] { ChinesePostman::run(Graph(0, true)); });
    Graph boundary(1);
    boundary.add_edge(1, 1, std::numeric_limits<long long>::max());
    auto large_loop = ChinesePostman::run(boundary);
    check_result(boundary, large_loop);
    Graph overflow(2);
    overflow.add_edge(1, 2, std::numeric_limits<long long>::max());
    expect_throw<std::overflow_error>([&] { ChinesePostman::run(overflow); });

    std::mt19937 rng(20261213);
    for (int test = 0; test < 1000; test++)
    {
        int n = 1 + rng() % 6;
        Graph graph(n);
        int m = rng() % 10;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            graph.add_edge(u, v, rng() % 10);
        }
        check(graph);
    }

    // Eight odd vertices ensure more than the trivial one-pair correction.
    Graph star(9);
    for (int v = 2; v <= 9; v++)
    {
        star.add_edge(1, v, v);
    }
    auto res = ChinesePostman::run(star);
    check_result(star, res);
    assert(res.total_weight == 88 && res.added_weight == 44);

    // Larger weighted matching and path expansion on an even-order complete graph.
    Graph complete(30);
    long long base = 0;
    for (int u = 1; u <= 30; u++)
    {
        for (int v = u + 1; v <= 30; v++)
        {
            int weight = (u + v) % 2 == 1 ? 1 : 2;
            complete.add_edge(u, v, weight);
            base += weight;
        }
    }
    auto dense = ChinesePostman::run(complete);
    check_result(complete, dense);
    assert(dense.total_weight == base + 15);

    Graph chain(100000);
    for (int u = 1; u < chain.vertex_count(); u++)
    {
        chain.add_edge(u, u + 1, 1);
    }
    auto large = ChinesePostman::run(chain);
    check_result(chain, large);
    assert(large.total_weight == 199998 && large.edge_ids.size() == 199998);

    std::cout << "All Chinese-postman tests passed.\n";
    return 0;
}
