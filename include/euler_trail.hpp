#ifndef EULER_TRAIL_HPP
#define EULER_TRAIL_HPP

#include "graph.hpp"

#include <algorithm>
#include <stack>
#include <stdexcept>
#include <vector>

/** @brief Stateless undirected Euler-trail construction using Hierholzer's algorithm. */
class EulerTrail
{
public:
    /**
     * @brief Return a vertex sequence using every edge exactly once.
     * Supports parallel edges and self-loops; weights are ignored. Isolated
     * vertices need not appear. Returns empty if no trail exists or n == 0;
     * returns {1} when n > 0 and m == 0. A nonempty result has m + 1 vertices.
     * @throws std::invalid_argument If the graph is directed.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time and space: O(n + m), including the result.
     */
    static std::vector<int> run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("EulerTrail requires an undirected graph");
        }

        int n = graph.vertex_count();
        int m = graph.edge_count();
        if (n == 0)
        {
            return {};
        }
        if (m == 0)
        {
            return {1};
        }

        int start = -1;
        int odd = 0;
        for (int u = 1; u <= n; u++)
        {
            std::size_t degree = graph.get_adj(u).size();
            if (start == -1 && degree > 0)
            {
                start = u;
            }
            if (degree % 2 == 1)
            {
                odd++;
                start = u;
            }
        }
        if (odd != 0 && odd != 2)
        {
            return {};
        }

        std::vector<bool> used(m, false);
        std::vector<std::size_t> pos(static_cast<std::size_t>(n) + 1, 0);
        std::stack<int> st;
        std::vector<int> trail;
        st.push(start);

        while (!st.empty())
        {
            int u = st.top();
            const std::vector<int> &adj = graph.get_adj(u);
            while (pos[u] < adj.size() && used[adj[pos[u]]])
            {
                pos[u]++;
            }
            if (pos[u] == adj.size())
            {
                trail.push_back(u);
                st.pop();
            }
            else
            {
                int id = adj[pos[u]++];
                used[id] = true;
                st.push(graph.next_vertex(u, id));
            }
        }

        // Any unvisited edge component makes the trail too short.
        if (trail.size() != static_cast<std::size_t>(m) + 1)
        {
            return {};
        }
        std::reverse(trail.begin(), trail.end());
        return trail;
    }
};

#endif
