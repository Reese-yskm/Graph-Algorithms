#ifndef EDGE_COLORING_RESULT_HPP
#define EDGE_COLORING_RESULT_HPP

#include <vector>

/** @brief An independent proper edge-coloring snapshot in original edge order. */
struct EdgeColoringResult
{
    int color_count = 0;      ///< Number of used colors; 0 for an edgeless graph.
    std::vector<int> color;   ///< Original edge id -> color in 1..color_count.
};

#endif
