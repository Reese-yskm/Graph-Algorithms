#ifndef BIPARTITE_HPP
#define BIPARTITE_HPP

#include "graph.hpp"

#include <queue>
#include <stdexcept>
#include <vector>

/** @brief Stateless bipartite testing using BFS coloring. */
class Bipartite
{
public:
    /**
     * @brief Return whether an undirected graph admits a two-coloring.
     * Checks all components. Empty graphs are bipartite; self-loops are not.
     * Parallel edges are supported and weights are ignored.
     * @throws std::invalid_argument If the graph is directed.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + m). Space: O(n).
     */
    static bool run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Bipartite testing requires an undirected graph");
        }

        int n = graph.vertex_count();
        std::vector<int> color(static_cast<std::size_t>(n) + 1, -1);
        std::queue<int> q;
        for (int source = 1; source <= n; source++)
        {
            if (color[source] != -1)
            {
                continue;
            }
            color[source] = 0;
            q.push(source);

            while (!q.empty())
            {
                int u = q.front();
                q.pop();
                for (int id : graph.get_adj(u))
                {
                    int v = graph.next_vertex(u, id);
                    if (color[v] == -1)
                    {
                        color[v] = 1 - color[u];
                        q.push(v);
                    }
                    else if (color[v] == color[u])
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }
};

#endif
