#ifndef PRIM_HPP
#define PRIM_HPP

#include "graph.hpp"
#include "spanning_tree_result.hpp"

#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Stateless heap-based Prim minimum spanning forest. */
class Prim
{
public:
    /**
     * @brief Return a minimum spanning forest covering all vertices.
     * Supports disconnected graphs, negative weights and parallel edges; ignores
     * self-loops. For n == 0, returns weight 0, components 0 and no edges.
     * @throws std::invalid_argument If the graph is directed.
     * @throws std::overflow_error If an intermediate selected-weight sum exceeds long long.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + m*log(m + 1)). Space: O(n + m), including the heap and result.
     */
    static SpanningTreeResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Prim requires an undirected graph");
        }
        int n = graph.vertex_count();
        SpanningTreeResult res;
        std::vector<bool> intree(static_cast<std::size_t>(n) + 1, false);
        using Entry = std::pair<long long, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
        auto add_vertex = [&](int u)
        {
            intree[u] = true;
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                if (!intree[v])
                {
                    heap.push({graph.get_edge(id).weight, id});
                }
            }
        };
        for (int root = 1; root <= n; root++)
        {
            if (intree[root])
            {
                continue;
            }
            res.components++;
            add_vertex(root);
            while (!heap.empty())
            {
                auto [weight, id] = heap.top();
                heap.pop();
                const Graph::Edge &edge = graph.get_edge(id);
                int v = intree[edge.from] ? edge.to : edge.from;
                if (intree[v])
                {
                    continue;
                }
                res.total_weight = spanning_tree_detail::checked_add(res.total_weight, weight);
                res.edge_ids.push_back(id);
                add_vertex(v);
            }
        }
        return res;
    }
};

#endif
