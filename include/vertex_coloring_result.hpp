#ifndef VERTEX_COLORING_RESULT_HPP
#define VERTEX_COLORING_RESULT_HPP

#include <vector>

/** @brief An owning proper vertex-coloring snapshot. */
struct VertexColoringResult
{
    int color_count = 0;      ///< Used colors; 0 when there are no vertices.
    std::vector<int> color;   ///< Vertex 1..n -> color in 1..color_count; index 0 is unused.
    bool exact = true;       ///< True when every component used an exact bipartite branch.
};

#endif
