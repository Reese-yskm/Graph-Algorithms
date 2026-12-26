#ifndef KRUSKAL_HPP
#define KRUSKAL_HPP

#include "graph.hpp"
#include "disjoint_set.hpp"
#include "spanning_tree_result.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <vector>

/** @brief Stateless Kruskal minimum spanning forest. */
class Kruskal
{
public:
    /**
     * @brief Return a minimum spanning forest covering all vertices.
     * Supports disconnected graphs, negative weights and parallel edges; ignores
     * self-loops. For n == 0, returns weight 0, components 0 and no edges.
     * @throws std::invalid_argument If the graph is directed.
     * @throws std::overflow_error If an intermediate selected-weight sum exceeds long long.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + m*log(m + 1)). Space: O(n + m), including the result.
     */
    static SpanningTreeResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Kruskal requires an undirected graph");
        }
        std::vector<int> ids(graph.edge_count());
        std::iota(ids.begin(), ids.end(), 0);
        std::sort(ids.begin(), ids.end(), [&](int a, int b)
        {
            long long wa = graph.get_edge(a).weight;
            long long wb = graph.get_edge(b).weight;
            return wa != wb ? wa < wb : a < b;
        });

        DisjointSet sets(graph.vertex_count());
        SpanningTreeResult res;
        for (int id : ids)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            if (sets.unite(edge.from, edge.to))
            {
                res.total_weight = spanning_tree_detail::checked_add(res.total_weight, edge.weight);
                res.edge_ids.push_back(id);
            }
        }
        res.components = sets.component_count();
        return res;
    }
};

#endif
