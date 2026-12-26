#ifndef BELLMAN_FORD_HPP
#define BELLMAN_FORD_HPP

#include "graph.hpp"
#include "shortest_path_result.hpp"

#include <queue>
#include <stdexcept>
#include <vector>

/** @brief Stateless Bellman-Ford shortest paths with negative-cycle propagation. */
class BellmanFord
{
public:
    /**
     * @brief Compute shortest paths, marking vertices affected by reachable negative cycles.
     * Supports directed/undirected graphs, parallel edges and self-loops.
     * Only vertices downstream of a source-reachable negative cycle get
     * NegativeInfinity; unaffected finite paths remain available.
     * @throws std::out_of_range If source is invalid, including an empty graph.
     * @throws std::overflow_error If any examined distance sum exceeds long long,
     *         including during negative-cycle detection; no partial result is returned.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + n*m). Space: O(n), including the result.
     */
    static ShortestPathResult run(const Graph &graph, int source)
    {
        int n = graph.vertex_count();
        ShortestPathResult res = shortest_path_detail::make_result(n, source);
        for (int round = 1; round < n; round++)
        {
            bool changed = false;
            auto relax = [&](int u, int v, long long weight, int id)
            {
                if (res.state[u] == ShortestPathState::Unreachable)
                {
                    return;
                }
                long long next = shortest_path_detail::checked_add(res.dist[u], weight);
                if (res.state[v] == ShortestPathState::Unreachable || next < res.dist[v])
                {
                    res.state[v] = ShortestPathState::Finite;
                    res.dist[v] = next;
                    res.pre[v] = u;
                    res.pre_edge[v] = id;
                    changed = true;
                }
            };
            for (int id = 0; id < graph.edge_count(); id++)
            {
                const Graph::Edge &edge = graph.get_edge(id);
                relax(edge.from, edge.to, edge.weight, id);
                if (!graph.is_directed() && edge.from != edge.to)
                {
                    relax(edge.to, edge.from, edge.weight, id);
                }
            }
            if (!changed)
            {
                break;
            }
        }

        std::vector<bool> affected(static_cast<std::size_t>(n) + 1, false);
        std::queue<int> q;
        auto seed = [&](int u, int v, long long weight)
        {
            if (res.state[u] == ShortestPathState::Unreachable)
            {
                return;
            }
            long long next = shortest_path_detail::checked_add(res.dist[u], weight);
            if (!affected[v] &&
                (res.state[v] == ShortestPathState::Unreachable || next < res.dist[v]))
            {
                affected[v] = true;
                q.push(v);
            }
        };
        for (const Graph::Edge &edge : graph.get_edges())
        {
            seed(edge.from, edge.to, edge.weight);
            if (!graph.is_directed() && edge.from != edge.to)
            {
                seed(edge.to, edge.from, edge.weight);
            }
        }
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                if (!affected[v])
                {
                    affected[v] = true;
                    q.push(v);
                }
            }
        }
        for (int u = 1; u <= n; u++)
        {
            if (affected[u])
            {
                res.state[u] = ShortestPathState::NegativeInfinity;
                res.dist[u] = 0;
                res.pre[u] = res.pre_edge[u] = -1;
            }
        }
        return res;
    }
};

#endif
