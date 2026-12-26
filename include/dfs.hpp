#ifndef DFS_HPP
#define DFS_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <vector>

/**
 * @brief An independent DFS snapshot; arrays use 1..n, with index 0 unused.
 * No graph reference is retained. Later graph changes do not update results.
 * @warning path_to() requires an unmodified result produced by DFS::run().
 */
struct DFSResult
{
    int source;                 ///< Starting vertex.
    std::vector<bool> visited;  ///< Whether each vertex was reached.
    std::vector<int> pre;       ///< Parent vertices; -1 at source or if unreachable.
    std::vector<int> pre_edge;  ///< Parent edge ids; same -1 convention as pre.
    std::vector<int> order;     ///< First-visit order, without duplicates.

    /**
     * @brief Return the DFS tree path, including both endpoints; not necessarily shortest.
     * Returns {source} for the source, or empty if target was unreachable.
     * @throws std::out_of_range If target is invalid.
     * Time and output space: O(k) for k path vertices; O(1) if unreachable.
     */
    std::vector<int> path_to(int target) const
    {
        if (target < 1 || static_cast<std::size_t>(target) >= visited.size())
        {
            throw std::out_of_range("Invalid target vertex");
        }
        if (!visited[target])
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

/** @brief Stateless depth-first search using an explicit stack. */
class DFS
{
public:
    /**
     * @brief Visit vertices reachable from source, ignoring weights.
     * @param source Starting vertex in 1..n.
     * @return An independent DFSResult matching recursive DFS in adjacency order.
     * @throws std::out_of_range If source is invalid, including an empty graph.
     * @note Supports directed graphs, parallel edges and self-loops. Does not
     *       modify the graph; callers must not modify it during the run.
     * Time: O(n + m). Space: O(n), including the result.
     */
    static DFSResult run(const Graph &graph, int source)
    {
        int n = graph.vertex_count();
        if (source < 1 || source > n)
        {
            throw std::out_of_range("Invalid source vertex");
        }

        DFSResult res;
        res.source = source;
        res.visited.assign(static_cast<std::size_t>(n) + 1, false);
        res.pre.assign(static_cast<std::size_t>(n) + 1, -1);
        res.pre_edge.assign(static_cast<std::size_t>(n) + 1, -1);

        std::vector<std::size_t> pos(static_cast<std::size_t>(n) + 1, 0);
        std::stack<int> st;
        st.push(source);
        res.visited[source] = true;
        res.order.push_back(source);

        while (!st.empty())
        {
            int u = st.top();
            const std::vector<int> &adj = graph.get_adj(u);
            if (pos[u] == adj.size())
            {
                st.pop();
                continue;
            }

            // Save the next edge before descending, as a recursive call would.
            int id = adj[pos[u]++];
            int v = graph.next_vertex(u, id);
            if (res.visited[v])
            {
                continue;
            }

            res.visited[v] = true;
            res.pre[v] = u;
            res.pre_edge[v] = id;
            res.order.push_back(v);
            st.push(v);
        }

        return res;
    }
};

#endif
