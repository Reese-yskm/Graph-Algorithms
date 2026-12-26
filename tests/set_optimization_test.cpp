#include "edge_sets.hpp"
#include "vertex_sets.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

struct Optimum
{
    int edge_independent = 0;
    int edge_cover = -1;
    int edge_dominating = 0;
    int vertex_independent = 0;
    int vertex_cover = 0;
    int vertex_dominating = 0;
};

Optimum brute_force(const Graph &graph)
{
    int n = graph.vertex_count();
    int m = graph.edge_count();
    int all = (1 << n) - 1;
    std::vector<int> adj(n, 0), endpoints(m, 0);
    for (int id = 0; id < m; id++)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        int u = edge.from - 1;
        int v = edge.to - 1;
        endpoints[id] = (1 << u) | (1 << v);
        adj[u] |= 1 << v;
        adj[v] |= 1 << u;
    }
    Optimum opt;
    opt.vertex_cover = opt.vertex_dominating = n;
    for (int mask = 0; mask < (1 << n); mask++)
    {
        int count = 0;
        int dominated = 0;
        bool independent = true;
        for (int u = 0; u < n; u++)
        {
            if (mask & (1 << u))
            {
                count++;
                independent = independent && (adj[u] & mask) == 0;
                dominated |= (1 << u) | adj[u];
            }
        }
        if (independent)
        {
            opt.vertex_independent = std::max(opt.vertex_independent, count);
        }
        bool cover = true;
        for (int ends : endpoints)
        {
            cover = cover && (ends & mask) != 0;
        }
        if (cover)
        {
            opt.vertex_cover = std::min(opt.vertex_cover, count);
        }
        if (dominated == all)
        {
            opt.vertex_dominating = std::min(opt.vertex_dominating, count);
        }
    }

    opt.edge_dominating = m;
    for (int mask = 0; mask < (1 << m); mask++)
    {
        int count = 0;
        int used = 0;
        bool independent = true;
        for (int id = 0; id < m; id++)
        {
            if (mask & (1 << id))
            {
                count++;
                independent = independent && (used & endpoints[id]) == 0;
                used |= endpoints[id];
            }
        }
        if (independent)
        {
            opt.edge_independent = std::max(opt.edge_independent, count);
        }
        if (used == all && (opt.edge_cover == -1 || count < opt.edge_cover))
        {
            opt.edge_cover = count;
        }
        bool dominating = true;
        for (int ends : endpoints)
        {
            dominating = dominating && (used & ends) != 0;
        }
        if (dominating)
        {
            opt.edge_dominating = std::min(opt.edge_dominating, count);
        }
    }
    return opt;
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

std::vector<bool> selected_vertices(int n, const std::vector<int> &vertices)
{
    std::vector<bool> selected(n + 1, false);
    int previous = 0;
    for (int u : vertices)
    {
        assert(u > previous && u <= n);
        selected[u] = true;
        previous = u;
    }
    return selected;
}

void check_quality(int actual, int optimum, bool exact, double factor, bool maximize)
{
    assert(factor >= 1.0);
    if (exact)
    {
        assert(factor == 1.0 && actual == optimum);
    }
    else if (maximize)
    {
        assert(actual <= optimum && optimum <= factor * actual + 1e-9);
    }
    else
    {
        assert(actual >= optimum && actual <= factor * optimum + 1e-9);
    }
}

void check_vertex_feasibility(const Graph &graph, const VertexSetResult &independent,
                              const VertexSetResult &cover, const VertexSetResult &dominating)
{
    int n = graph.vertex_count();
    auto in_independent = selected_vertices(n, independent.vertices);
    auto in_cover = selected_vertices(n, cover.vertices);
    auto in_dominating = selected_vertices(n, dominating.vertices);
    std::vector<bool> dominated = in_dominating;
    std::vector<bool> adjacent_to_independent = in_independent;
    for (const Graph::Edge &edge : graph.get_edges())
    {
        assert(!in_independent[edge.from] || !in_independent[edge.to]);
        assert(in_cover[edge.from] || in_cover[edge.to]);
        if (in_dominating[edge.from])
        {
            dominated[edge.to] = true;
        }
        if (in_dominating[edge.to])
        {
            dominated[edge.from] = true;
        }
        if (in_independent[edge.from])
        {
            adjacent_to_independent[edge.to] = true;
        }
        if (in_independent[edge.to])
        {
            adjacent_to_independent[edge.from] = true;
        }
    }
    for (int u = 1; u <= n; u++)
    {
        assert(dominated[u] && adjacent_to_independent[u]);
    }
}

void check_edge_ids(const Graph &graph, const EdgeSetResult &res)
{
    int previous = -1;
    for (int id : res.edge_ids)
    {
        assert(id > previous && id < graph.edge_count());
        previous = id;
    }
}

void check(const Graph &graph)
{
    auto opt = brute_force(graph);
    auto ei = EdgeIndependentSet::run(graph);
    auto ed = EdgeDominatingSet::run(graph);
    auto vi = VertexIndependentSet::run(graph);
    auto vc = VertexCover::run(graph);
    auto vd = VertexDominatingSet::run(graph);
    check_edge_ids(graph, ei);
    check_edge_ids(graph, ed);
    check_vertex_feasibility(graph, vi, vc, vd);
    check_quality(static_cast<int>(ei.edge_ids.size()), opt.edge_independent,
                  ei.exact, ei.approximation_factor, true);
    check_quality(static_cast<int>(ed.edge_ids.size()), opt.edge_dominating,
                  ed.exact, ed.approximation_factor, false);
    check_quality(static_cast<int>(vi.vertices.size()), opt.vertex_independent,
                  vi.exact, vi.approximation_factor, true);
    check_quality(static_cast<int>(vc.vertices.size()), opt.vertex_cover,
                  vc.exact, vc.approximation_factor, false);
    check_quality(static_cast<int>(vd.vertices.size()), opt.vertex_dominating,
                  vd.exact, vd.approximation_factor, false);

    std::vector<bool> saturated(graph.vertex_count() + 1, false);
    for (int id : ei.edge_ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        assert(!saturated[edge.from] && !saturated[edge.to]);
        saturated[edge.from] = saturated[edge.to] = true;
    }
    std::vector<bool> endpoints(graph.vertex_count() + 1, false);
    for (int id : ed.edge_ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        assert(!endpoints[edge.from] && !endpoints[edge.to]);
        endpoints[edge.from] = endpoints[edge.to] = true;
    }
    for (const Graph::Edge &edge : graph.get_edges())
    {
        assert(endpoints[edge.from] || endpoints[edge.to]);
    }
    if (opt.edge_cover == -1)
    {
        expect_throw<std::domain_error>([&] { EdgeCover::run(graph); });
    }
    else
    {
        auto ec = EdgeCover::run(graph);
        check_edge_ids(graph, ec);
        check_quality(static_cast<int>(ec.edge_ids.size()), opt.edge_cover,
                      ec.exact, ec.approximation_factor, false);
        std::vector<bool> covered(graph.vertex_count() + 1, false);
        for (int id : ec.edge_ids)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            covered[edge.from] = covered[edge.to] = true;
        }
        for (int u = 1; u <= graph.vertex_count(); u++)
        {
            assert(covered[u]);
        }
        assert(static_cast<int>(ec.edge_ids.size()) == graph.vertex_count() - opt.edge_independent);
    }
    bool bipartite = Bipartite::run(graph);
    assert(vi.exact == bipartite && vc.exact == bipartite);
    if (bipartite)
    {
        assert(vi.vertices.size() + vc.vertices.size() == static_cast<std::size_t>(graph.vertex_count()));
    }
    assert(EdgeIndependentSet::run(graph).edge_ids == ei.edge_ids);
    assert(VertexDominatingSet::run(graph).vertices == vd.vertices);
}

void check_rejected(const Graph &graph)
{
    expect_throw<std::invalid_argument>([&] { EdgeIndependentSet::run(graph); });
    expect_throw<std::invalid_argument>([&] { EdgeCover::run(graph); });
    expect_throw<std::invalid_argument>([&] { EdgeDominatingSet::run(graph); });
    expect_throw<std::invalid_argument>([&] { VertexIndependentSet::run(graph); });
    expect_throw<std::invalid_argument>([&] { VertexCover::run(graph); });
    expect_throw<std::invalid_argument>([&] { VertexDominatingSet::run(graph); });
}

void check_vertex_oracle(const Graph &graph)
{
    int n = graph.vertex_count();
    int all = (1 << n) - 1;
    std::vector<int> adj(n, 0), bit_index(1 << n, 0);
    for (int u = 0; u < n; u++)
    {
        bit_index[1 << u] = u;
    }
    for (const Graph::Edge &edge : graph.get_edges())
    {
        adj[edge.from - 1] |= 1 << (edge.to - 1);
        adj[edge.to - 1] |= 1 << (edge.from - 1);
    }
    std::vector<int> count(1 << n, 0), dominated(1 << n, 0);
    std::vector<bool> independent(1 << n, false);
    independent[0] = true;
    int alpha = 0;
    int gamma = n;
    for (int mask = 1; mask <= all; mask++)
    {
        int bit = mask & -mask;
        int u = bit_index[bit];
        int rest = mask ^ bit;
        count[mask] = count[rest] + 1;
        independent[mask] = independent[rest] && (adj[u] & rest) == 0;
        if (independent[mask])
        {
            alpha = std::max(alpha, count[mask]);
        }
        dominated[mask] = dominated[rest] | bit | adj[u];
        if (dominated[mask] == all)
        {
            gamma = std::min(gamma, count[mask]);
        }
    }
    auto vi = VertexIndependentSet::run(graph);
    auto vc = VertexCover::run(graph);
    auto vd = VertexDominatingSet::run(graph);
    check_vertex_feasibility(graph, vi, vc, vd);
    check_quality(static_cast<int>(vi.vertices.size()), alpha,
                  vi.exact, vi.approximation_factor, true);
    check_quality(static_cast<int>(vc.vertices.size()), n - alpha,
                  vc.exact, vc.approximation_factor, false);
    check_quality(static_cast<int>(vd.vertices.size()), gamma,
                  vd.exact, vd.approximation_factor, false);
}

int main()
{
    check(Graph(0));
    check(Graph(1));
    check(Graph(5));
    check_rejected(Graph(0, true));
    Graph loop(2);
    loop.add_edge(1, 1);
    check_rejected(loop);

    Graph path(4);
    path.add_edge(2, 3);
    path.add_edge(1, 2);
    path.add_edge(3, 4);
    check(path);
    assert(EdgeIndependentSet::run(path).edge_ids.size() == 2);
    assert(EdgeDominatingSet::run(path).edge_ids.size() == 1);
    Graph cycle(5);
    for (int u = 1; u <= 5; u++)
    {
        cycle.add_edge(u, u % 5 + 1);
    }
    check(cycle);
    assert(!VertexCover::run(cycle).exact);
    assert(!VertexIndependentSet::run(cycle).exact);

    // Interleaved ids: triangle + four-vertex path + high-degree star + isolate.
    Graph mixed(17);
    mixed.add_edge(1, 3);
    mixed.add_edge(3, 5);
    mixed.add_edge(5, 1);
    mixed.add_edge(2, 4);
    mixed.add_edge(6, 7);
    mixed.add_edge(4, 6);
    for (int v = 9; v <= 16; v++)
    {
        mixed.add_edge(8, v);
    }
    mixed.add_edge(16, 8, -100);
    auto mixed_independent = VertexIndependentSet::run(mixed);
    auto mixed_cover = VertexCover::run(mixed);
    check_vertex_oracle(mixed);
    assert(!mixed_independent.exact && !mixed_cover.exact);
    assert(mixed_independent.vertices.size() == 12 && mixed_cover.vertices.size() == 5);
    assert(set_optimization_detail::maximal_matching(mixed).size() * 2 == 8);
    assert(std::abs(mixed_independent.approximation_factor - 4.0 / 3.0) < 1e-12);
    assert(mixed_cover.approximation_factor == 2.0);
    auto selected_independent = selected_vertices(17, mixed_independent.vertices);
    auto selected_cover = selected_vertices(17, mixed_cover.vertices);
    int path_independent = 0;
    int path_cover = 0;
    for (int u : {2, 4, 6, 7})
    {
        path_independent += selected_independent[u];
        path_cover += selected_cover[u];
    }
    assert(path_independent == 2 && path_cover == 2);
    assert(selected_independent[17] && !selected_cover[17]);

    Graph parallel(5);
    parallel.add_edge(1, 2, -100);
    parallel.add_edge(1, 2, 100);
    parallel.add_edge(2, 3, 0);
    parallel.add_edge(3, 4, 1);
    check(parallel);
    auto saved = VertexIndependentSet::run(parallel);
    parallel.add_edge(4, 5);
    assert(saved.vertices.size() == 3);
    check(parallel);
    check(cycle);

    // Duplicate edges must not inflate vertex degrees, gains, or quality factors.
    Graph simple(3);
    simple.add_edge(1, 2);
    simple.add_edge(2, 3);
    Graph duplicates = simple;
    for (int i = 0; i < 8; i++)
    {
        duplicates.add_edge(1, 2);
        duplicates.add_edge(2, 3);
    }
    auto a = VertexDominatingSet::run(simple);
    auto b = VertexDominatingSet::run(duplicates);
    assert(a.vertices == b.vertices && a.approximation_factor == b.approximation_factor);
    assert(simple.edge_count() == 2 && duplicates.edge_count() == 18);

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
                        graph.add_edge(u, v, -10);
                    }
                    bit++;
                }
            }
            check(graph);
        }
    }
    std::mt19937 rng(20261213);
    for (int test = 0; test < 1000; test++)
    {
        int n = 1 + rng() % 8;
        Graph graph(n);
        if (n > 1)
        {
            int m = rng() % 11;
            for (int i = 0; i < m; i++)
            {
                int u = 1 + rng() % n;
                int v = 1 + rng() % n;
                if (v == u)
                {
                    v = v % n + 1;
                }
                graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
            }
        }
        check(graph);
    }

    // More vertices and denser graphs, without exponential enumeration of edges.
    for (int test = 0; test < 200; test++)
    {
        int n = 9 + rng() % 8;
        Graph graph(n);
        int threshold = 10 + rng() % 80;
        for (int u = 1; u <= n; u++)
        {
            for (int v = u + 1; v <= n; v++)
            {
                if (static_cast<int>(rng() % 100) < threshold)
                {
                    graph.add_edge(u, v);
                }
            }
        }
        check_vertex_oracle(graph);
    }

    // A nonbipartite component must not disable exact solutions elsewhere.
    for (int test = 0; test < 100; test++)
    {
        int left = 1 + rng() % 5;
        int right = 1 + rng() % 5;
        int n = left + right + 3;
        std::vector<int> labels(n);
        std::iota(labels.begin(), labels.end(), 1);
        std::shuffle(labels.begin(), labels.end(), rng);
        Graph graph(n);
        for (int u = 0; u < left; u++)
        {
            for (int v = 0; v < right; v++)
            {
                graph.add_edge(labels[u], labels[left + v]);
            }
        }
        int start = left + right;
        graph.add_edge(labels[start], labels[start + 1]);
        graph.add_edge(labels[start + 1], labels[start + 2]);
        graph.add_edge(labels[start + 2], labels[start]);
        auto independent = VertexIndependentSet::run(graph);
        auto cover = VertexCover::run(graph);
        assert(!independent.exact && !cover.exact);
        assert(independent.vertices.size() == static_cast<std::size_t>(1 + std::max(left, right)));
        assert(cover.vertices.size() == static_cast<std::size_t>(2 + std::min(left, right)));
        check_vertex_oracle(graph);
    }

    Graph large(100000);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1);
    }
    assert(EdgeIndependentSet::run(large).edge_ids.size() == 50000);
    assert(EdgeCover::run(large).edge_ids.size() == 50000);
    assert(EdgeDominatingSet::run(large).edge_ids.size() == 50000);
    auto vi = VertexIndependentSet::run(large);
    auto vc = VertexCover::run(large);
    auto vd = VertexDominatingSet::run(large);
    check_vertex_feasibility(large, vi, vc, vd);
    assert(vi.exact && vc.exact && vi.vertices.size() == 50000 && vc.vertices.size() == 50000);

    Graph odd_cycle(100001);
    for (int u = 1; u < odd_cycle.vertex_count(); u++)
    {
        odd_cycle.add_edge(u, u + 1);
    }
    odd_cycle.add_edge(100001, 1);
    vi = VertexIndependentSet::run(odd_cycle);
    vc = VertexCover::run(odd_cycle);
    vd = VertexDominatingSet::run(odd_cycle);
    check_vertex_feasibility(odd_cycle, vi, vc, vd);
    assert(!vi.exact && !vc.exact && vi.vertices.size() == 50000);

    // Many tiny components catch accidental whole-graph allocation per component.
    Graph many(60000);
    for (int i = 0; i < 10000; i++)
    {
        int u = 3 * i + 1;
        many.add_edge(u, u + 1);
        many.add_edge(u + 1, u + 2);
        many.add_edge(u + 2, u);
    }
    for (int u = 30001; u < 50000; u += 2)
    {
        many.add_edge(u, u + 1);
    }
    vi = VertexIndependentSet::run(many);
    vc = VertexCover::run(many);
    vd = VertexDominatingSet::run(many);
    check_vertex_feasibility(many, vi, vc, vd);
    assert(vi.vertices.size() == 30000 && vc.vertices.size() == 30000);
    assert(!vi.exact && !vc.exact);

    std::cout << "All independent-cover-dominating-set tests passed.\n";
    return 0;
}
