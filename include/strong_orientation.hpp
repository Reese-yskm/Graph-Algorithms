#ifndef STRONG_ORIENTATION_HPP
#define STRONG_ORIENTATION_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Strong orientation of a connected bridgeless undirected graph. */
class StrongOrientation
{
public:
    /**
     * @brief Return a strongly connected directed graph with original edge ids and weights.
     * Supports parallel edges and self-loops. All vertices, including isolated
     * ones, count toward connectivity. A single vertex needs no edges.
     * @throws std::invalid_argument If the input is directed.
     * @throws std::domain_error If n == 0, disconnected, or containing a bridge.
     * @note Does not modify the input; callers must not modify it during the run.
     *       The returned graph owns independent storage.
     * Time and space: O(n + m), including the result.
     */
    static Graph run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Strong orientation requires an undirected graph");
        }
        int n = graph.vertex_count();
        if (n == 0)
        {
            throw std::domain_error("Strong orientation requires at least one vertex");
        }
        int m = graph.edge_count();
        std::size_t size = static_cast<std::size_t>(n) + 1;
        std::vector<int> dfn(size, 0), low(size, 0), pre(size, -1);
        std::vector<std::size_t> pos(size, 0);
        std::vector<std::pair<int, int>> direction(m, {0, 0});
        std::stack<int> st;
        int timer = 1;
        dfn[1] = low[1] = timer;
        st.push(1);

        while (!st.empty())
        {
            int u = st.top();
            const std::vector<int> &adj = graph.get_adj(u);
            if (pos[u] < adj.size())
            {
                int id = adj[pos[u]++];
                // Skip only this edge instance, not other edges to its endpoint.
                if (direction[id].first != 0)
                {
                    continue;
                }
                int v = graph.next_vertex(u, id);
                direction[id] = {u, v};
                if (dfn[v] == 0)
                {
                    // Tree edges go down; unused non-tree edges go to ancestors.
                    pre[v] = u;
                    dfn[v] = low[v] = ++timer;
                    st.push(v);
                }
                else
                {
                    low[u] = std::min(low[u], dfn[v]);
                }
            }
            else
            {
                st.pop();
                int p = pre[u];
                if (p != -1)
                {
                    if (low[u] > dfn[p])
                    {
                        throw std::domain_error("Graph contains a bridge");
                    }
                    low[p] = std::min(low[p], low[u]);
                }
            }
        }
        if (timer != n)
        {
            throw std::domain_error("Graph is disconnected");
        }

        Graph res(n, true);
        for (int id = 0; id < m; id++)
        {
            auto [u, v] = direction[id];
            res.add_edge(u, v, graph.get_edge(id).weight);
        }
        return res;
    }
};

#endif
