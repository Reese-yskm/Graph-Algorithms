#ifndef BFS_HPP
#define BFS_HPP

#include "graph.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <vector>

/**
 * @brief An independent snapshot of one BFS run; no graph reference is retained.
 * Arrays use 1..n, with index 0 unused. Later graph changes do not update results.
 * @warning path_to() requires an unmodified result produced by BFS::run().
 */
struct BFSResult
{
    int source;                 ///< Starting vertex.
    std::vector<int> dist;      ///< Minimum edge counts; -1 if unreachable, 0 at source.
    std::vector<int> pre;       ///< Predecessor vertices; -1 at source or if unreachable.
    std::vector<int> pre_edge;  ///< Predecessor edge ids; same -1 convention as pre.
    std::vector<int> order;     ///< Reachable vertices in dequeue order, without duplicates.

    /**
     * @brief Return the recorded vertex path, including both endpoints.
     * Returns {source} for the source, or empty if target was unreachable.
     * @throws std::out_of_range If target is invalid.
     * Time and output space: O(k) for k path vertices; O(1) if unreachable.
     */
    std::vector<int> path_to(int target) const
    {
        if (target < 1 || static_cast<std::size_t>(target) >= dist.size())
        {
            throw std::out_of_range("Invalid target vertex");
        }
        if (dist[target] == -1)
        {
            return {};
        }

        std::vector<int> path;
        for (int v = target; v != -1; v = pre[v])
        {
            path.push_back(v);
        }
        std::reverse(path.begin(), path.end());
        return path;
    }
};

/** @brief Stateless breadth-first search. */
class BFS
{
public:
    /**
     * @brief Compute minimum edge counts from source, ignoring weights.
     * @param source Starting vertex in 1..n.
     * @return An independent BFSResult for the reachable component.
     * @throws std::out_of_range If source is invalid, including an empty graph.
     * @note Supports directed graphs, parallel edges and self-loops. Does not
     *       modify the graph; callers must not modify it during the run.
     *       Path ties follow adjacency insertion order.
     * Time: O(n + m). Space: O(n), including the result.
     */
    static BFSResult run(const Graph &graph, int source)
    {
        int n = graph.vertex_count();
        if (source < 1 || source > n)
        {
            throw std::out_of_range("Invalid source vertex");
        }

        BFSResult res;
        res.source = source;
        res.dist.assign(static_cast<std::size_t>(n) + 1, -1);
        res.pre.assign(static_cast<std::size_t>(n) + 1, -1);
        res.pre_edge.assign(static_cast<std::size_t>(n) + 1, -1);

        std::queue<int> q;
        q.push(source);
        res.dist[source] = 0;

        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            res.order.push_back(u);

            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                if (res.dist[v] != -1)
                {
                    continue;
                }

                // Distance also marks discovery, so each vertex enters once.
                res.dist[v] = res.dist[u] + 1;
                res.pre[v] = u;
                res.pre_edge[v] = id;
                q.push(v);
            }
        }

        return res;
    }
};

#endif
