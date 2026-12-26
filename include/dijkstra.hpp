#ifndef DIJKSTRA_HPP
#define DIJKSTRA_HPP

#include "graph.hpp"
#include "shortest_path_result.hpp"

#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Stateless heap-based Dijkstra shortest paths. */
class Dijkstra
{
public:
    /**
     * @brief Compute single-source shortest paths with nonnegative weights.
     * Supports directed/undirected graphs, parallel edges and self-loops.
     * @throws std::out_of_range If source is invalid, including an empty graph.
     * @throws std::invalid_argument If any edge has negative weight, even if unreachable.
     * @throws std::overflow_error If any examined distance sum exceeds long long.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + m*log(m + 1)). Space: O(n + m), including the heap and result.
     */
    static ShortestPathResult run(const Graph &graph, int source)
    {
        ShortestPathResult res = shortest_path_detail::make_result(graph.vertex_count(), source);
        for (const Graph::Edge &edge : graph.get_edges())
        {
            if (edge.weight < 0)
            {
                throw std::invalid_argument("Dijkstra requires nonnegative edge weights");
            }
        }

        using Entry = std::pair<long long, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
        heap.push({0, source});
        while (!heap.empty())
        {
            auto [cur, u] = heap.top();
            heap.pop();
            if (cur != res.dist[u])
            {
                continue;
            }
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                long long next = shortest_path_detail::checked_add(cur, graph.get_edge(id).weight);
                if (res.state[v] == ShortestPathState::Unreachable || next < res.dist[v])
                {
                    res.state[v] = ShortestPathState::Finite;
                    res.dist[v] = next;
                    res.pre[v] = u;
                    res.pre_edge[v] = id;
                    heap.push({next, v});
                }
            }
        }
        return res;
    }
};

#endif
