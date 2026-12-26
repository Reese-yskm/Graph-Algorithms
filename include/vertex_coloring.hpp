#ifndef VERTEX_COLORING_HPP
#define VERTEX_COLORING_HPP

#include "graph.hpp"
#include "vertex_coloring_result.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Exact bipartite coloring and smallest-last greedy coloring otherwise. */
class VertexColoring
{
public:
    /**
     * @brief Color every component independently, reusing colors across components.
     * Bipartite components use one color if isolated, otherwise two colors.
     * Other components use at most d_i+1 colors, where d_i is their degeneracy
     * after ignoring parallel edges. This is not a fixed-factor approximation
     * and need not minimize colors. exact is true only if all components are
     * bipartite; false does not mean the returned coloring is nonoptimal.
     * Supports parallel edges and empty graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Results own their data. Colors are contiguous starting at 1.
     * Time: O(n + m*log(n+m+2)). Space: O(n+m), including the result.
     */
    static VertexColoringResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Vertex coloring requires an undirected graph");
        }
        int n = graph.vertex_count();
        std::vector<std::vector<int>> adj(static_cast<std::size_t>(n) + 1);
        for (const Graph::Edge &edge : graph.get_edges())
        {
            if (edge.from == edge.to)
            {
                throw std::invalid_argument("A self-loop has no proper vertex coloring");
            }
            adj[edge.from].push_back(edge.to);
            adj[edge.to].push_back(edge.from);
        }
        for (auto &neighbors : adj)
        {
            std::sort(neighbors.begin(), neighbors.end());
            neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
        }
        VertexColoringResult res;
        res.color.assign(static_cast<std::size_t>(n) + 1, 0);
        std::vector<int> side(static_cast<std::size_t>(n) + 1, -1);
        std::vector<int> degree(static_cast<std::size_t>(n) + 1, 0);
        std::vector<bool> removed(static_cast<std::size_t>(n) + 1, false);
        std::vector<int> seen(static_cast<std::size_t>(n) + 1, 0);
        for (int root = 1; root <= n; root++)
        {
            if (side[root] != -1)
            {
                continue;
            }
            std::vector<int> vertices{root};
            side[root] = 0;
            bool bipartite = true;
            for (std::size_t head = 0; head < vertices.size(); head++)
            {
                int u = vertices[head];
                for (int v : adj[u])
                {
                    if (side[v] == -1)
                    {
                        side[v] = 1 - side[u];
                        vertices.push_back(v);
                    }
                    else if (side[v] == side[u])
                    {
                        bipartite = false;
                    }
                }
            }
            if (bipartite)
            {
                for (int u : vertices)
                {
                    res.color[u] = side[u] + 1;
                    res.color_count = std::max(res.color_count, res.color[u]);
                }
                continue;
            }
            res.exact = false;
            using Entry = std::pair<int, int>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
            for (int u : vertices)
            {
                degree[u] = static_cast<int>(adj[u].size());
                heap.push({degree[u], u});
            }
            std::vector<int> order;
            while (!heap.empty())
            {
                auto [current_degree, u] = heap.top();
                heap.pop();
                if (removed[u] || current_degree != degree[u])
                {
                    continue;
                }
                removed[u] = true;
                order.push_back(u);
                for (int v : adj[u])
                {
                    if (!removed[v])
                    {
                        heap.push({--degree[v], v});
                    }
                }
            }
            // Reverse removal order limits already colored neighbors to degeneracy.
            for (auto it = order.rbegin(); it != order.rend(); ++it)
            {
                int u = *it;
                for (int v : adj[u])
                {
                    seen[res.color[v]] = u;
                }
                int color = 1;
                while (seen[color] == u)
                {
                    color++;
                }
                res.color[u] = color;
                res.color_count = std::max(res.color_count, color);
            }
        }
        return res;
    }
};

#endif
