#ifndef FLOYD_HPP
#define FLOYD_HPP

#include "graph.hpp"
#include "all_pairs_shortest_path_result.hpp"

#include <vector>

/** @brief Stateless Floyd-Warshall all-pairs shortest paths. */
class Floyd
{
public:
    /**
     * @brief Compute all-pairs paths, marking pairs affected by negative cycles.
     * Supports directed/undirected graphs, parallel edges and self-loops.
     * Empty graphs return matrices with only the unused index 0.
     * @throws std::overflow_error If any examined distance sum exceeds long long,
     *         including computations involving negative cycles.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n^3 + m). Space: O(n^2), including the result.
     */
    static AllPairsShortestPathResult run(const Graph &graph)
    {
        int n = graph.vertex_count();
        AllPairsShortestPathResult res = shortest_path_detail::make_all_pairs_result(n);
        auto add_arc = [&](int u, int v, long long weight, int id)
        {
            if (res.state[u][v] == ShortestPathState::Unreachable || weight < res.dist[u][v])
            {
                res.state[u][v] = ShortestPathState::Finite;
                res.dist[u][v] = weight;
                res.pre[u][v] = u;
                res.pre_edge[u][v] = id;
            }
        };
        for (int id = 0; id < graph.edge_count(); id++)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            add_arc(edge.from, edge.to, edge.weight, id);
            if (!graph.is_directed() && edge.from != edge.to)
            {
                add_arc(edge.to, edge.from, edge.weight, id);
            }
        }

        for (int k = 1; k <= n; k++)
        {
            for (int u = 1; u <= n; u++)
            {
                if (res.state[u][k] == ShortestPathState::Unreachable)
                {
                    continue;
                }
                for (int v = 1; v <= n; v++)
                {
                    if (res.state[k][v] == ShortestPathState::Unreachable)
                    {
                        continue;
                    }
                    long long next = shortest_path_detail::checked_add(res.dist[u][k], res.dist[k][v]);
                    if (res.state[u][v] == ShortestPathState::Unreachable || next < res.dist[u][v])
                    {
                        res.state[u][v] = ShortestPathState::Finite;
                        res.dist[u][v] = next;
                        res.pre[u][v] = res.pre[k][v];
                        res.pre_edge[u][v] = res.pre_edge[k][v];
                    }
                }
            }
        }

        std::vector<int> negative;
        for (int k = 1; k <= n; k++)
        {
            if (res.dist[k][k] < 0)
            {
                negative.push_back(k);
            }
        }
        for (int k : negative)
        {
            for (int u = 1; u <= n; u++)
            {
                if (res.state[u][k] == ShortestPathState::Unreachable)
                {
                    continue;
                }
                for (int v = 1; v <= n; v++)
                {
                    if (res.state[k][v] != ShortestPathState::Unreachable)
                    {
                        res.state[u][v] = ShortestPathState::NegativeInfinity;
                    }
                }
            }
        }
        for (int u = 1; u <= n; u++)
        {
            for (int v = 1; v <= n; v++)
            {
                if (res.state[u][v] == ShortestPathState::NegativeInfinity)
                {
                    res.dist[u][v] = 0;
                    res.pre[u][v] = res.pre_edge[u][v] = -1;
                }
            }
        }
        return res;
    }
};

#endif
