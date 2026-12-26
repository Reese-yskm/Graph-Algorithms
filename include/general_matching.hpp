#ifndef GENERAL_MATCHING_HPP
#define GENERAL_MATCHING_HPP

#include "graph.hpp"

#include <algorithm>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <vector>

/** @brief An independent maximum-cardinality matching snapshot. */
struct GeneralMatchingResult
{
    int size = 0;               ///< Number of matching edges.
    std::vector<int> match;      ///< Original partner id, or -1; index 0 unused.
    std::vector<int> edge_ids;   ///< Selected original edge ids; order is unspecified.
};

/** @brief Stateless Edmonds blossom matching for general undirected graphs. */
class GeneralMatching
{
public:
    /**
     * @brief Find a maximum-cardinality matching without a supplied partition.
     * Parallel edges are supported; self-loops and weights are ignored.
     * Returns original vertex and edge ids; edgeless graphs have size 0.
     * @throws std::invalid_argument If the graph is directed.
     * @note Does not modify the graph; callers must not modify it during the run.
     *       Maximizes edge count, not weight. Results do not track later changes.
     * Time: O(n^3 + n*m), or O(n^3) for simple graphs. Space: O(n).
     */
    static GeneralMatchingResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("General matching requires an undirected graph");
        }
        Solver solver(graph);
        return solver.solve();
    }

private:
    // One solver lives only for the duration of run(); no state escapes it.
    class Solver
    {
    public:
        explicit Solver(const Graph &graph)
            : graph(graph), n(graph.vertex_count()),
              match(static_cast<std::size_t>(n) + 1, 0),
              pre(static_cast<std::size_t>(n) + 1, 0),
              base(static_cast<std::size_t>(n) + 1, 0),
              used(static_cast<std::size_t>(n) + 1, false),
              flower(static_cast<std::size_t>(n) + 1, false)
        {
        }

        GeneralMatchingResult solve()
        {
            for (int u = 1; u <= n; u++)
            {
                if (match[u] == 0)
                {
                    augment(u);
                }
            }

            GeneralMatchingResult res;
            res.match.assign(static_cast<std::size_t>(n) + 1, -1);
            for (int u = 1; u <= n; u++)
            {
                if (match[u] == 0)
                {
                    continue;
                }
                res.match[u] = match[u];
                if (u < match[u])
                {
                    // Any parallel edge between the matched endpoints is valid.
                    for (int id : graph.get_adj(u))
                    {
                        if (graph.next_vertex(u, id) == match[u])
                        {
                            res.edge_ids.push_back(id);
                            break;
                        }
                    }
                }
            }
            res.size = static_cast<int>(res.edge_ids.size());
            return res;
        }

    private:
        const Graph &graph;
        int n;
        std::vector<int> match, pre, base;
        std::vector<bool> used, flower;

        int lca(int u, int v)
        {
            std::vector<bool> seen(static_cast<std::size_t>(n) + 1, false);
            while (true)
            {
                u = base[u];
                seen[u] = true;
                if (match[u] == 0)
                {
                    break;
                }
                u = pre[match[u]];
            }
            while (true)
            {
                v = base[v];
                if (seen[v])
                {
                    return v;
                }
                v = pre[match[v]];
            }
        }

        void mark_path(int u, int b, int child)
        {
            while (base[u] != b)
            {
                flower[base[u]] = true;
                flower[base[match[u]]] = true;
                // Redirect predecessors so augmentation also works inside the blossom.
                pre[u] = child;
                child = match[u];
                u = pre[match[u]];
            }
        }

        bool augment(int root)
        {
            std::fill(used.begin(), used.end(), false);
            std::fill(pre.begin(), pre.end(), 0);
            std::iota(base.begin(), base.end(), 0);
            std::queue<int> q;
            q.push(root);
            used[root] = true;

            while (!q.empty())
            {
                int u = q.front();
                q.pop();
                for (int id : graph.get_adj(u))
                {
                    int v = graph.next_vertex(u, id);
                    if (base[u] == base[v] || match[u] == v)
                    {
                        continue;
                    }
                    if (v == root || (match[v] != 0 && pre[match[v]] != 0))
                    {
                        int b = lca(u, v);
                        std::fill(flower.begin(), flower.end(), false);
                        mark_path(u, b, v);
                        mark_path(v, b, u);
                        for (int x = 1; x <= n; x++)
                        {
                            if (flower[base[x]])
                            {
                                base[x] = b;
                                if (!used[x])
                                {
                                    used[x] = true;
                                    q.push(x);
                                }
                            }
                        }
                    }
                    else if (pre[v] == 0)
                    {
                        pre[v] = u;
                        if (match[v] == 0)
                        {
                            int x = v;
                            while (x != 0)
                            {
                                int p = pre[x];
                                int next = match[p];
                                match[x] = p;
                                match[p] = x;
                                x = next;
                            }
                            return true;
                        }
                        // Only outer vertices enter the search queue.
                        int next = match[v];
                        used[next] = true;
                        q.push(next);
                    }
                }
            }
            return false;
        }
    };
};

#endif
