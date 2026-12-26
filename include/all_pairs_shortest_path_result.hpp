#ifndef ALL_PAIRS_SHORTEST_PATH_RESULT_HPP
#define ALL_PAIRS_SHORTEST_PATH_RESULT_HPP

#include "shortest_path_result.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

/**
 * @brief An independent all-pairs snapshot; matrices use 1..n in both dimensions.
 * No graph reference is retained. Later graph changes do not update results.
 * @warning path() requires an unmodified result produced by a solver.
 */
struct AllPairsShortestPathResult
{
    std::vector<std::vector<ShortestPathState>> state; ///< Status of each ordered pair.
    std::vector<std::vector<long long>> dist;          ///< Valid only for Finite pairs; otherwise 0.
    std::vector<std::vector<int>> pre;                 ///< Predecessor on a source-row path; -1 if none.
    std::vector<std::vector<int>> pre_edge;            ///< Original predecessor edge ids; -1 if none.

    /** @brief Return whether any negative cycle exists, in O(n) time. */
    bool has_negative_cycle() const
    {
        for (std::size_t u = 1; u < state.size(); u++)
        {
            if (state[u][u] == ShortestPathState::NegativeInfinity)
            {
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Return a shortest vertex path including both endpoints.
     * Returns empty if unreachable, or {source} for a finite diagonal pair.
     * @throws std::out_of_range If either vertex is invalid.
     * @throws std::domain_error If the pair is affected by a negative cycle.
     * Time and output space: O(k) for k path vertices; O(1) if unreachable.
     */
    std::vector<int> path(int source, int target) const
    {
        if (source < 1 || target < 1 ||
            static_cast<std::size_t>(source) >= state.size() ||
            static_cast<std::size_t>(target) >= state.size())
        {
            throw std::out_of_range("Invalid path endpoint");
        }
        if (state[source][target] == ShortestPathState::Unreachable)
        {
            return {};
        }
        if (state[source][target] == ShortestPathState::NegativeInfinity)
        {
            throw std::domain_error("Pair is affected by a negative cycle");
        }
        std::vector<int> vertices;
        for (int v = target; v != -1; v = pre[source][v])
        {
            vertices.push_back(v);
        }
        std::reverse(vertices.begin(), vertices.end());
        return vertices;
    }
};

namespace shortest_path_detail
{
inline AllPairsShortestPathResult make_all_pairs_result(int n)
{
    std::size_t size = static_cast<std::size_t>(n) + 1;
    AllPairsShortestPathResult res;
    res.state.assign(size, std::vector<ShortestPathState>(size, ShortestPathState::Unreachable));
    res.dist.assign(size, std::vector<long long>(size, 0));
    res.pre.assign(size, std::vector<int>(size, -1));
    res.pre_edge.assign(size, std::vector<int>(size, -1));
    for (int u = 1; u <= n; u++)
    {
        res.state[u][u] = ShortestPathState::Finite;
    }
    return res;
}
}

#endif
