#ifndef BICONNECTED_COMPONENTS_HPP
#define BICONNECTED_COMPONENTS_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Stateless vertex-biconnected block decomposition using iterative DFS. */
class BiconnectedComponents
{
public:
    /**
     * @brief Return blocks as vertex lists, with no prescribed ordering.
     * Vertices are unique within each block; cut vertices may occur in several.
     * Supports disconnected graphs and parallel edges. Bridges form two-vertex
     * blocks. Self-loops are ignored; isolated or loop-only vertices form
     * singleton blocks. An empty graph returns no blocks. Weights are ignored.
     * @throws std::invalid_argument If the graph is directed.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time and space: O(n + m), including the result.
     */
    static std::vector<std::vector<int>> run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Block decomposition requires an undirected graph");
        }

        int n = graph.vertex_count();
        std::size_t size = static_cast<std::size_t>(n) + 1;
        std::vector<int> dfn(size, 0), low(size, 0);
        std::vector<int> pre(size, -1), pre_edge(size, -1);
        std::vector<std::size_t> pos(size, 0), seen(size, 0);
        std::stack<int> st;
        std::stack<int> edge_stack;
        std::vector<std::vector<int>> res;
        int timer = 0;
        std::size_t block_id = 0;

        for (int root = 1; root <= n; root++)
        {
            if (dfn[root] != 0)
            {
                continue;
            }
            int root_children = 0;
            dfn[root] = low[root] = ++timer;
            st.push(root);

            while (!st.empty())
            {
                int u = st.top();
                const std::vector<int> &adj = graph.get_adj(u);
                if (pos[u] < adj.size())
                {
                    int id = adj[pos[u]++];
                    if (id == pre_edge[u])
                    {
                        continue;
                    }
                    int v = graph.next_vertex(u, id);
                    if (v == u)
                    {
                        continue;
                    }
                    if (dfn[v] == 0)
                    {
                        edge_stack.push(id);
                        pre[v] = u;
                        pre_edge[v] = id;
                        if (u == root)
                        {
                            root_children++;
                        }
                        dfn[v] = low[v] = ++timer;
                        st.push(v);
                    }
                    else if (dfn[v] < dfn[u])
                    {
                        // Push each non-tree edge only toward its ancestor.
                        edge_stack.push(id);
                        low[u] = std::min(low[u], dfn[v]);
                    }
                }
                else
                {
                    st.pop();
                    int p = pre[u];
                    if (p == -1)
                    {
                        if (root_children == 0)
                        {
                            res.push_back({u});
                        }
                        continue;
                    }

                    low[p] = std::min(low[p], low[u]);
                    // Block extraction uses the same test even when p is a root.
                    if (low[u] >= dfn[p])
                    {
                        ++block_id;
                        std::vector<int> block;
                        while (true)
                        {
                            int id = edge_stack.top();
                            edge_stack.pop();
                            const Graph::Edge &edge = graph.get_edge(id);
                            for (int v : {edge.from, edge.to})
                            {
                                // A vertex may be included again in another block.
                                if (seen[v] != block_id)
                                {
                                    seen[v] = block_id;
                                    block.push_back(v);
                                }
                            }
                            if (id == pre_edge[u])
                            {
                                break;
                            }
                        }
                        res.push_back(std::move(block));
                    }
                }
            }
        }
        return res;
    }
};

#endif
