#ifndef MINIMUM_WEIGHT_PERFECT_MATCHING_HPP
#define MINIMUM_WEIGHT_PERFECT_MATCHING_HPP

#include "graph.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace weighted_matching_detail
{
inline long long add(long long a, long long b)
{
    if ((b > 0 && a > std::numeric_limits<long long>::max() - b) ||
        (b < 0 && a < std::numeric_limits<long long>::min() - b))
    {
        throw std::overflow_error("Weighted matching arithmetic exceeds long long range");
    }
    return a + b;
}

inline long long subtract(long long a, long long b)
{
    if ((b > 0 && a < std::numeric_limits<long long>::min() + b) ||
        (b < 0 && a > std::numeric_limits<long long>::max() + b))
    {
        throw std::overflow_error("Weighted matching arithmetic exceeds long long range");
    }
    return a - b;
}

inline long long multiply(long long a, long long b)
{
    // All products in the dual algorithm have nonnegative operands.
    if (a < 0 || b < 0)
    {
        throw std::logic_error("Negative dual multiplication operand");
    }
    if (b != 0 && a > std::numeric_limits<long long>::max() / b)
    {
        throw std::overflow_error("Weighted matching arithmetic exceeds long long range");
    }
    return a * b;
}
}

/** @brief An independent minimum-weight perfect matching snapshot. */
struct WeightedMatchingResult
{
    long long total_weight = 0; ///< Sum of original selected weights.
    int size = 0;              ///< Number of selected edges, n / 2.
    std::vector<int> match;     ///< Original partner ids; index 0 is unused and -1.
    std::vector<int> edge_ids;  ///< Selected original edge ids; order is unspecified.
};

/** @brief Minimum-weight perfect matching using a primal-dual blossom solver. */
class MinimumWeightPerfectMatching
{
public:
    /**
     * @brief Minimize weight among matchings that cover every vertex.
     * Negative weights and parallel edges are supported; self-loops are ignored.
     * For n == 0, returns an empty matching of weight 0.
     * @throws std::invalid_argument If directed.
     * @throws std::domain_error If no perfect matching exists, including odd n.
     * @throws std::length_error If blossom node indices cannot fit in int.
     * @throws std::overflow_error If any transformation, dual calculation or
     *         selected-weight sum exceeds long long; no partial result is returned.
     * @note Does not modify the graph; callers must not modify it during the run.
     *       Dense storage and blossom-nesting recursion suit moderate-size graphs.
     * Time: O(n^3 + m). Space: O(n^2), including the result.
     */
    static WeightedMatchingResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Perfect matching requires an undirected graph");
        }
        int n = graph.vertex_count();
        if (n % 2 != 0)
        {
            throw std::domain_error("A perfect matching requires an even vertex count");
        }
        if (n > (std::numeric_limits<int>::max() - 1) / 2)
        {
            throw std::length_error("Too many blossom nodes");
        }
        Solver solver(graph);
        return solver.solve();
    }

private:
    struct Arc
    {
        int from = 0;
        int to = 0;
        long long weight = 0;
    };

    class Solver
    {
    public:
        explicit Solver(const Graph &graph)
            : graph(graph), n(graph.vertex_count()), nodes(n)
        {
            std::size_t size = static_cast<std::size_t>(2 * n) + 1;
            g.assign(size, std::vector<Arc>(size));
            original_id.assign(n + 1, std::vector<int>(n + 1, -1));
            inside.assign(size, std::vector<int>(n + 1, 0));
            flower.resize(size);
            mate.assign(size, 0);
            base.assign(size, 0);
            parent.assign(size, 0);
            state.assign(size, -1);
            slack.assign(size, 0);
            seen.assign(size, 0);
            label.assign(size, 0);
            for (int u = 0; u <= 2 * n; u++)
            {
                for (int v = 0; v <= 2 * n; v++)
                {
                    g[u][v] = {u, v, 0};
                }
            }
            for (int id = 0; id < graph.edge_count(); id++)
            {
                const Graph::Edge &edge = graph.get_edge(id);
                if (edge.from == edge.to)
                {
                    continue;
                }
                int previous = original_id[edge.from][edge.to];
                if (previous == -1 || edge.weight < graph.get_edge(previous).weight)
                {
                    original_id[edge.from][edge.to] = id;
                    original_id[edge.to][edge.from] = id;
                }
            }
            initialize_weights();
        }

        WeightedMatchingResult solve()
        {
            while (augment_phase())
            {
            }
            WeightedMatchingResult res;
            res.match.assign(n + 1, -1);
            for (int u = 1; u <= n; u++)
            {
                if (mate[u] == 0 || mate[u] > n || mate[mate[u]] != u)
                {
                    throw std::domain_error("Graph has no perfect matching");
                }
                res.match[u] = mate[u];
                if (u < mate[u])
                {
                    int id = original_id[u][mate[u]];
                    if (id == -1)
                    {
                        throw std::logic_error("Matching contains a nonexistent edge");
                    }
                    res.edge_ids.push_back(id);
                    res.total_weight = weighted_matching_detail::add(
                        res.total_weight, graph.get_edge(id).weight);
                }
            }
            res.size = static_cast<int>(res.edge_ids.size());
            return res;
        }

    private:
        const Graph &graph;
        int n, nodes;
        std::vector<std::vector<Arc>> g;
        std::vector<std::vector<int>> original_id, inside, flower;
        std::vector<int> mate, base, parent, state, slack;
        std::vector<std::size_t> seen;
        std::vector<long long> label;
        std::size_t clock = 0;
        std::queue<int> q;

        void initialize_weights()
        {
            bool found = false;
            long long minimum = 0, maximum = 0, count = 0;
            for (int u = 1; u <= n; u++)
            {
                for (int v = u + 1; v <= n; v++)
                {
                    int id = original_id[u][v];
                    if (id != -1)
                    {
                        long long weight = graph.get_edge(id).weight;
                        minimum = found ? std::min(minimum, weight) : weight;
                        maximum = found ? std::max(maximum, weight) : weight;
                        found = true;
                        count++;
                    }
                }
            }
            long long range = weighted_matching_detail::subtract(maximum, minimum);
            bool complete = count == static_cast<long long>(n) * (n - 1) / 2;
            // Positive complete graphs force a perfect optimum. Sparse graphs
            // need a larger bonus to prioritize cardinality before original cost.
            long long bonus = complete ? 1 : weighted_matching_detail::add(
                weighted_matching_detail::multiply(n / 2, range), 1);
            long long largest = 0;
            for (int u = 1; u <= n; u++)
            {
                base[u] = u;
                inside[u][u] = u;
                for (int v = u + 1; v <= n; v++)
                {
                    int id = original_id[u][v];
                    if (id == -1)
                    {
                        continue;
                    }
                    long long weight = weighted_matching_detail::add(bonus,
                        weighted_matching_detail::subtract(maximum, graph.get_edge(id).weight));
                    g[u][v] = {u, v, weight};
                    g[v][u] = {v, u, weight};
                    largest = std::max(largest, weight);
                }
            }
            for (int u = 1; u <= n; u++)
            {
                label[u] = largest;
            }
        }

        long long delta(const Arc &edge) const
        {
            return weighted_matching_detail::subtract(
                weighted_matching_detail::add(label[edge.from], label[edge.to]),
                weighted_matching_detail::multiply(edge.weight, 2));
        }

        void update_slack(int u, int b)
        {
            if (slack[b] == 0 || delta(g[u][b]) < delta(g[slack[b]][b]))
            {
                slack[b] = u;
            }
        }

        void reset_slack(int b)
        {
            slack[b] = 0;
            for (int u = 1; u <= n; u++)
            {
                if (g[u][b].weight > 0 && base[u] != b && state[base[u]] == 0)
                {
                    update_slack(u, b);
                }
            }
        }

        void enqueue(int b)
        {
            if (b <= n)
            {
                q.push(b);
                return;
            }
            for (int child : flower[b])
            {
                enqueue(child);
            }
        }

        void set_base(int b, int root)
        {
            base[b] = root;
            if (b > n)
            {
                for (int child : flower[b])
                {
                    set_base(child, root);
                }
            }
        }

        int orient_flower(int b, int entry)
        {
            int index = static_cast<int>(std::find(flower[b].begin(), flower[b].end(), entry)
                                         - flower[b].begin());
            if (index % 2 == 1)
            {
                std::reverse(flower[b].begin() + 1, flower[b].end());
                index = static_cast<int>(flower[b].size()) - index;
            }
            return index;
        }

        void set_match(int u, int v)
        {
            mate[u] = g[u][v].to;
            if (u <= n)
            {
                return;
            }
            int entry = inside[u][g[u][v].from];
            int index = orient_flower(u, entry);
            for (int i = 0; i < index; i++)
            {
                set_match(flower[u][i], flower[u][i ^ 1]);
            }
            set_match(entry, v);
            std::rotate(flower[u].begin(), flower[u].begin() + index, flower[u].end());
        }

        void augment(int u, int v)
        {
            while (true)
            {
                int next = base[mate[u]];
                set_match(u, v);
                if (next == 0)
                {
                    return;
                }
                int previous = base[parent[next]];
                set_match(next, previous);
                u = previous;
                v = next;
            }
        }

        int lca(int u, int v)
        {
            ++clock;
            while (u != 0 || v != 0)
            {
                if (u != 0)
                {
                    if (seen[u] == clock)
                    {
                        return u;
                    }
                    seen[u] = clock;
                    u = base[mate[u]];
                    if (u != 0)
                    {
                        u = base[parent[u]];
                    }
                }
                std::swap(u, v);
            }
            return 0;
        }

        void contract(int u, int root, int v)
        {
            int b = n + 1;
            while (b <= nodes && base[b] != 0)
            {
                b++;
            }
            if (b > nodes)
            {
                nodes++;
            }
            label[b] = 0;
            state[b] = 0;
            mate[b] = mate[root];
            flower[b].clear();
            flower[b].push_back(root);
            auto append_path = [&](int x)
            {
                while (x != root)
                {
                    flower[b].push_back(x);
                    int y = base[mate[x]];
                    flower[b].push_back(y);
                    enqueue(y);
                    x = base[parent[y]];
                }
            };
            append_path(u);
            std::reverse(flower[b].begin() + 1, flower[b].end());
            append_path(v);
            set_base(b, b);
            for (int x = 1; x <= nodes; x++)
            {
                g[b][x] = {b, x, 0};
                g[x][b] = {x, b, 0};
            }
            std::fill(inside[b].begin(), inside[b].end(), 0);
            for (int child : flower[b])
            {
                for (int x = 1; x <= nodes; x++)
                {
                    if (g[child][x].weight > 0 &&
                        (g[b][x].weight == 0 || delta(g[child][x]) < delta(g[b][x])))
                    {
                        g[b][x] = g[child][x];
                        g[x][b] = g[x][child];
                    }
                }
                for (int x = 1; x <= n; x++)
                {
                    if (inside[child][x] != 0)
                    {
                        inside[b][x] = child;
                    }
                }
            }
            reset_slack(b);
        }

        void expand(int b)
        {
            for (int child : flower[b])
            {
                set_base(child, child);
            }
            int entry = inside[b][g[b][parent[b]].from];
            int index = orient_flower(b, entry);
            for (int i = 0; i < index; i += 2)
            {
                int inner = flower[b][i];
                int outer = flower[b][i + 1];
                parent[inner] = g[outer][inner].from;
                state[inner] = 1;
                state[outer] = 0;
                slack[inner] = 0;
                reset_slack(outer);
                enqueue(outer);
            }
            state[entry] = 1;
            parent[entry] = parent[b];
            for (int i = index + 1; i < static_cast<int>(flower[b].size()); i++)
            {
                int child = flower[b][i];
                state[child] = -1;
                reset_slack(child);
            }
            base[b] = 0;
        }

        bool tight_edge(Arc edge)
        {
            int u = base[edge.from];
            int v = base[edge.to];
            if (state[v] == -1)
            {
                parent[v] = edge.from;
                state[v] = 1;
                int next = base[mate[v]];
                slack[v] = slack[next] = 0;
                state[next] = 0;
                enqueue(next);
            }
            else if (state[v] == 0)
            {
                int root = lca(u, v);
                if (root == 0)
                {
                    augment(u, v);
                    augment(v, u);
                    return true;
                }
                contract(u, root, v);
            }
            return false;
        }

        bool augment_phase()
        {
            std::fill(state.begin(), state.end(), -1);
            std::fill(slack.begin(), slack.end(), 0);
            q = std::queue<int>();
            for (int b = 1; b <= nodes; b++)
            {
                if (base[b] == b && mate[b] == 0)
                {
                    parent[b] = 0;
                    state[b] = 0;
                    enqueue(b);
                }
            }
            if (q.empty())
            {
                return false;
            }
            while (true)
            {
                while (!q.empty())
                {
                    int u = q.front();
                    q.pop();
                    if (state[base[u]] == 1)
                    {
                        continue;
                    }
                    for (int v = 1; v <= n; v++)
                    {
                        if (g[u][v].weight == 0 || base[u] == base[v])
                        {
                            continue;
                        }
                        if (delta(g[u][v]) == 0)
                        {
                            if (tight_edge(g[u][v]))
                            {
                                return true;
                            }
                        }
                        else
                        {
                            update_slack(u, base[v]);
                        }
                    }
                }

                long long step = std::numeric_limits<long long>::max();
                for (int u = 1; u <= n; u++)
                {
                    if (state[base[u]] == 0)
                    {
                        step = std::min(step, label[u]);
                    }
                }
                for (int b = n + 1; b <= nodes; b++)
                {
                    if (base[b] == b && state[b] == 1)
                    {
                        step = std::min(step, label[b] / 2);
                    }
                }
                for (int b = 1; b <= nodes; b++)
                {
                    if (base[b] == b && slack[b] != 0)
                    {
                        long long gap = delta(g[slack[b]][b]);
                        if (state[b] == -1)
                        {
                            step = std::min(step, gap);
                        }
                        else if (state[b] == 0)
                        {
                            step = std::min(step, gap / 2);
                        }
                    }
                }
                if (step == std::numeric_limits<long long>::max())
                {
                    return false;
                }
                for (int u = 1; u <= n; u++)
                {
                    if (state[base[u]] == 0)
                    {
                        if (label[u] <= step)
                        {
                            return false;
                        }
                        label[u] = weighted_matching_detail::subtract(label[u], step);
                    }
                    else if (state[base[u]] == 1)
                    {
                        label[u] = weighted_matching_detail::add(label[u], step);
                    }
                }
                long long twice = weighted_matching_detail::multiply(step, 2);
                for (int b = n + 1; b <= nodes; b++)
                {
                    if (base[b] == b)
                    {
                        if (state[b] == 0)
                        {
                            label[b] = weighted_matching_detail::add(label[b], twice);
                        }
                        else if (state[b] == 1)
                        {
                            label[b] = weighted_matching_detail::subtract(label[b], twice);
                        }
                    }
                }
                q = std::queue<int>();
                for (int b = 1; b <= nodes; b++)
                {
                    if (base[b] == b && slack[b] != 0 && base[slack[b]] != b &&
                        delta(g[slack[b]][b]) == 0 && tight_edge(g[slack[b]][b]))
                    {
                        return true;
                    }
                }
                for (int b = n + 1; b <= nodes; b++)
                {
                    if (base[b] == b && state[b] == 1 && label[b] == 0)
                    {
                        expand(b);
                    }
                }
            }
        }
    };
};

#endif
