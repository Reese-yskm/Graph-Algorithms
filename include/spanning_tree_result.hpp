#ifndef SPANNING_TREE_RESULT_HPP
#define SPANNING_TREE_RESULT_HPP

#include <limits>
#include <stdexcept>
#include <vector>

/** @brief An independent minimum spanning forest snapshot. */
struct SpanningTreeResult
{
    long long total_weight = 0;  ///< Sum of the selected edge weights.
    int components = 0;          ///< Connected components, including isolated vertices.
    std::vector<int> edge_ids;   ///< Selected original edge ids; order is unspecified.

    /** @brief Return whether the forest is one tree; true for n == 1, false for n == 0. */
    bool is_tree() const
    {
        return components == 1;
    }
};

namespace spanning_tree_detail
{
inline long long checked_add(long long a, long long b)
{
    if ((b > 0 && a > std::numeric_limits<long long>::max() - b) ||
        (b < 0 && a < std::numeric_limits<long long>::min() - b))
    {
        throw std::overflow_error("Spanning forest weight exceeds long long range");
    }
    return a + b;
}
}

#endif
