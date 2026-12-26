#ifndef EDGE_SETS_HPP
#define EDGE_SETS_HPP

#include "graph.hpp"
#include "set_optimization_detail.hpp"
#include "set_optimization_result.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

/** @brief Exact maximum edge-independent set (maximum-cardinality matching). */
class EdgeIndependentSet
{
public:
    /**
     * @brief Return a maximum matching, selecting HK for bipartite graphs or blossom otherwise.
     * Supports parallel edges, disconnected and empty graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O((n+m)*sqrt(n+1)) if bipartite, O(n^3+n*m) otherwise. Space: O(n+m).
     */
    static EdgeSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        auto matching = set_optimization_detail::maximum_matching(graph);
        EdgeSetResult res;
        res.edge_ids = std::move(matching.edge_ids);
        std::sort(res.edge_ids.begin(), res.edge_ids.end());
        res.exact = true;
        return res;
    }
};

/** @brief Exact minimum-cardinality edge cover, based on maximum matching. */
class EdgeCover
{
public:
    /**
     * @brief Cover every vertex with as few edges as possible; n == 0 returns empty.
     * Supports parallel edges and disconnected graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @throws std::domain_error If an isolated vertex makes edge cover impossible.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O((n+m)*sqrt(n+1)) if bipartite, O(n^3+n*m) otherwise. Space: O(n+m).
     */
    static EdgeSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        int n = graph.vertex_count();
        for (int u = 1; u <= n; u++)
        {
            if (graph.get_adj(u).empty())
            {
                throw std::domain_error("Isolated vertices prevent an edge cover");
            }
        }
        auto matching = set_optimization_detail::maximum_matching(graph);
        std::vector<bool> selected(graph.edge_count(), false);
        for (int id : matching.edge_ids)
        {
            selected[id] = true;
        }
        for (int u = 1; u <= n; u++)
        {
            if (matching.match[u] == -1)
            {
                selected[graph.get_adj(u).front()] = true;
            }
        }
        EdgeSetResult res;
        res.exact = true;
        for (int id = 0; id < graph.edge_count(); id++)
        {
            if (selected[id])
            {
                res.edge_ids.push_back(id);
            }
        }
        return res;
    }
};

/** @brief A 2-approximate minimum edge dominating set, obtained by maximal matching. */
class EdgeDominatingSet
{
public:
    /**
     * @brief Select edges such that every edge is selected or shares an endpoint with one.
     * Supports parallel edges, isolated vertices and empty graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time and space: O(n+m), including the result.
     */
    static EdgeSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        EdgeSetResult res;
        res.edge_ids = set_optimization_detail::maximal_matching(graph);
        res.exact = graph.edge_count() == 0;
        res.approximation_factor = res.exact ? 1.0 : 2.0;
        return res;
    }
};

#endif
