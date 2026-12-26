#ifndef ARTICULATION_POINTS_HPP
#define ARTICULATION_POINTS_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <vector>

/** @brief Stateless articulation-point detection using iterative DFS. */
class ArticulationPoints
{
public:
    /**
     * @brief Return all cut vertices in increasing order, without duplicates.
     * Supports disconnected undirected graphs, parallel edges and self-loops.
     * Returns empty if there are no cut vertices, including for an empty graph.
     * @throws std::invalid_argument If the graph is directed.
     * @note Ignores weights and does not modify the graph. Callers must not
     *       modify it during the run. All search state is local to this call.
     * Time: O(n + m). Space: O(n), including the result.
     */
    static std::vector<int> run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Articulation points require an undirected graph");
        }

        int n = graph.vertex_count();
        std::size_t size = static_cast<std::size_t>(n) + 1;
        std::vector<int> dfn(size, 0), low(size, 0);
        std::vector<int> pre(size, -1), pre_edge(size, -1);
        std::vector<int> child(size, 0);
        std::vector<std::size_t> pos(size, 0);
        std::vector<bool> iscut(size, false);
        std::stack<int> st;
        int timer = 0;

        for (int root = 1; root <= n; root++)
        {
            if (dfn[root] != 0)
            {
                continue;
            }
            dfn[root] = low[root] = ++timer;
            st.push(root);

            while (!st.empty())
            {
                int u = st.top();
                const std::vector<int> &adj = graph.get_adj(u);
                if (pos[u] < adj.size())
                {
                    int id = adj[pos[u]++];
                    // Skip only the tree edge, not other edges to the parent.
                    if (id == pre_edge[u])
                    {
                        continue;
                    }
                    int v = graph.next_vertex(u, id);
                    if (dfn[v] == 0)
                    {
                        pre[v] = u;
                        pre_edge[v] = id;
                        child[u]++;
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
                    // Popping u simulates returning from its recursive call.
                    st.pop();
                    int p = pre[u];
                    if (p == -1)
                    {
                        iscut[u] = child[u] >= 2;
                    }
                    else
                    {
                        low[p] = std::min(low[p], low[u]);
                        if (pre[p] != -1 && low[u] >= dfn[p])
                        {
                            iscut[p] = true;
                        }
                    }
                }
            }
        }

        std::vector<int> res;
        for (int u = 1; u <= n; u++)
        {
            if (iscut[u])
            {
                res.push_back(u);
            }
        }
        return res;
    }
};

#endif
