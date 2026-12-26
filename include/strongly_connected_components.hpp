#ifndef STRONGLY_CONNECTED_COMPONENTS_HPP
#define STRONGLY_CONNECTED_COMPONENTS_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief An independent SCC partition snapshot; vertex ids retain original numbering. */
struct SCCResult
{
    std::vector<std::vector<int>> components; ///< All SCC vertex lists; ordering is unspecified.
    std::vector<int> component_of;           ///< Vertex -> index in components; index 0 is unused and -1.
};

/** @brief Stateless Tarjan strongly connected components using iterative DFS. */
class StronglyConnectedComponents
{
public:
    /**
     * @brief Partition all vertices of a directed graph into SCCs.
     * Includes singleton and isolated vertices. Supports parallel edges and
     * self-loops; weights are ignored. For n == 0, returns no components.
     * @return Vertex lists and their zero-based component indices.
     * @throws std::invalid_argument If the input is undirected.
     * @note Does not modify the graph; callers must not modify it during the run.
     *       Results own their data and do not track later graph changes.
     * Time: O(n + m). Space: O(n), including the result.
     */
    static SCCResult run(const Graph &graph)
    {
        if (!graph.is_directed())
        {
            throw std::invalid_argument("SCC decomposition requires a directed graph");
        }
        int n = graph.vertex_count();
        std::size_t size = static_cast<std::size_t>(n) + 1;
        SCCResult res;
        res.component_of.assign(size, -1);
        std::vector<int> dfn(size, 0), low(size, 0);
        std::vector<std::size_t> pos(size, 0);
        std::vector<bool> instack(size, false);
        std::stack<int> calls;
        std::stack<int> vertices;
        int timer = 0;

        for (int root = 1; root <= n; root++)
        {
            if (dfn[root] != 0)
            {
                continue;
            }
            dfn[root] = low[root] = ++timer;
            instack[root] = true;
            calls.push(root);
            vertices.push(root);

            while (!calls.empty())
            {
                int u = calls.top();
                const std::vector<int> &adj = graph.get_adj(u);
                if (pos[u] < adj.size())
                {
                    int id = adj[pos[u]++];
                    int v = graph.next_vertex(u, id);
                    if (dfn[v] == 0)
                    {
                        dfn[v] = low[v] = ++timer;
                        instack[v] = true;
                        calls.push(v);
                        vertices.push(v);
                    }
                    else if (instack[v])
                    {
                        // Edges to an already completed SCC cannot lower low[u].
                        low[u] = std::min(low[u], dfn[v]);
                    }
                }
                else
                {
                    calls.pop();
                    // Extract an SCC only after all outgoing edges are processed.
                    if (low[u] == dfn[u])
                    {
                        int component = static_cast<int>(res.components.size());
                        std::vector<int> block;
                        while (true)
                        {
                            int v = vertices.top();
                            vertices.pop();
                            instack[v] = false;
                            res.component_of[v] = component;
                            block.push_back(v);
                            if (v == u)
                            {
                                break;
                            }
                        }
                        res.components.push_back(std::move(block));
                    }
                    if (!calls.empty())
                    {
                        int p = calls.top();
                        low[p] = std::min(low[p], low[u]);
                    }
                }
            }
        }
        return res;
    }
};

#endif
