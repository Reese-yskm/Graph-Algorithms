#ifndef JOHNSON_HPP
#define JOHNSON_HPP

#include "graph.hpp"
#include "dijkstra.hpp"
#include "all_pairs_shortest_path_result.hpp"

#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Stateless Johnson all-pairs shortest paths using reweighting. */
class Johnson
{
public:
    /**
     * @brief Compute all-pairs shortest paths, allowing negative edges but no negative cycle.
     * Supports directed/undirected graphs, parallel edges and self-loops.
     * Results retain original vertex and edge ids; n == 0 is allowed.
     * @throws std::domain_error If any component contains a negative cycle.
     * @throws std::overflow_error If any examined intermediate value exceeds
     *         long long, including potential calculation, reweighting and restoration.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n^2 + n*m*log(m + 2)). Space: O(n^2 + m), including the result.
     */
    static AllPairsShortestPathResult run(const Graph &graph)
    {
        int n = graph.vertex_count();
        std::vector<long long> h = compute_potentials(graph);
        Graph reweighted(n, graph.is_directed());
        for (const Graph::Edge &edge : graph.get_edges())
        {
            long long weight = shortest_path_detail::checked_add(edge.weight, h[edge.from]);
            weight = shortest_path_detail::checked_subtract(weight, h[edge.to]);
            // Same insertion order preserves the original edge ids.
            reweighted.add_edge(edge.from, edge.to, weight);
        }

        AllPairsShortestPathResult res = shortest_path_detail::make_all_pairs_result(n);
        for (int source = 1; source <= n; source++)
        {
            ShortestPathResult row = Dijkstra::run(reweighted, source);
            for (int v = 1; v <= n; v++)
            {
                if (row.state[v] == ShortestPathState::Finite)
                {
                    long long shift = shortest_path_detail::checked_subtract(h[v], h[source]);
                    row.dist[v] = shortest_path_detail::checked_add(row.dist[v], shift);
                }
            }
            res.state[source] = std::move(row.state);
            res.dist[source] = std::move(row.dist);
            res.pre[source] = std::move(row.pre);
            res.pre_edge[source] = std::move(row.pre_edge);
        }
        return res;
    }

private:
    static std::vector<long long> compute_potentials(const Graph &graph)
    {
        int n = graph.vertex_count();
        // All-zero initialization simulates a zero-edge super-source to every vertex.
        std::vector<long long> h(static_cast<std::size_t>(n) + 1, 0);
        for (int round = 0; round < n; round++)
        {
            bool changed = false;
            auto relax = [&](int u, int v, long long weight)
            {
                long long next = shortest_path_detail::checked_add(h[u], weight);
                if (next < h[v])
                {
                    h[v] = next;
                    changed = true;
                }
            };
            for (const Graph::Edge &edge : graph.get_edges())
            {
                relax(edge.from, edge.to, edge.weight);
                if (!graph.is_directed() && edge.from != edge.to)
                {
                    relax(edge.to, edge.from, edge.weight);
                }
            }
            if (!changed)
            {
                break;
            }
            if (round == n - 1)
            {
                throw std::domain_error("Johnson requires a graph without negative cycles");
            }
        }
        return h;
    }
};

#endif
