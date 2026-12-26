#ifndef SHORTEST_PATH_RESULT_HPP
#define SHORTEST_PATH_RESULT_HPP

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

enum class ShortestPathState
{
    Unreachable,
    Finite,
    NegativeInfinity
};

/**
 * @brief An independent single-source shortest-path snapshot, indexed by 1..n.
 * No graph reference is retained. Later graph changes do not update results.
 * @warning path_to() requires an unmodified result produced by a solver.
 */
struct ShortestPathResult
{
    int source;                          ///< Starting vertex.
    std::vector<ShortestPathState> state; ///< Reachability and negative-cycle status.
    std::vector<long long> dist;          ///< Valid only for Finite vertices; otherwise 0.
    std::vector<int> pre;                 ///< Parent vertex; -1 at finite source or if not Finite.
    std::vector<int> pre_edge;            ///< Parent edge id; same -1 convention as pre.

    /** @brief Return whether a source-reachable negative cycle exists, in O(n) time. */
    bool has_negative_cycle() const
    {
        return std::find(state.begin(), state.end(), ShortestPathState::NegativeInfinity)
               != state.end();
    }

    /**
     * @brief Return a shortest vertex path including both endpoints.
     * Returns empty if unreachable, or {source} for a finite source.
     * @throws std::out_of_range If target is invalid.
     * @throws std::domain_error If no finite shortest path exists due to a negative cycle.
     * Time and output space: O(k) for k path vertices; O(1) if unreachable.
     */
    std::vector<int> path_to(int target) const
    {
        if (target < 1 || static_cast<std::size_t>(target) >= state.size())
        {
            throw std::out_of_range("Invalid target vertex");
        }
        if (state[target] == ShortestPathState::Unreachable)
        {
            return {};
        }
        if (state[target] == ShortestPathState::NegativeInfinity)
        {
            throw std::domain_error("Target is affected by a negative cycle");
        }
        std::vector<int> path;
        for (int v = target; v != -1; v = pre[v])
        {
            path.push_back(v);
        }
        std::reverse(path.begin(), path.end());
        return path;
    }
};

namespace shortest_path_detail
{
inline ShortestPathResult make_result(int n, int source)
{
    if (source < 1 || source > n)
    {
        throw std::out_of_range("Invalid source vertex");
    }
    ShortestPathResult res;
    res.source = source;
    std::size_t size = static_cast<std::size_t>(n) + 1;
    res.state.assign(size, ShortestPathState::Unreachable);
    res.dist.assign(size, 0);
    res.pre.assign(size, -1);
    res.pre_edge.assign(size, -1);
    res.state[source] = ShortestPathState::Finite;
    return res;
}

inline long long checked_add(long long a, long long b)
{
    if ((b > 0 && a > std::numeric_limits<long long>::max() - b) ||
        (b < 0 && a < std::numeric_limits<long long>::min() - b))
    {
        throw std::overflow_error("Shortest-path arithmetic exceeds long long range");
    }
    return a + b;
}

inline long long checked_subtract(long long a, long long b)
{
    if ((b > 0 && a < std::numeric_limits<long long>::min() + b) ||
        (b < 0 && a > std::numeric_limits<long long>::max() + b))
    {
        throw std::overflow_error("Shortest-path arithmetic exceeds long long range");
    }
    return a - b;
}
}

#endif
