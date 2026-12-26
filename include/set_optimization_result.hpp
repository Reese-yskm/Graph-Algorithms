#ifndef SET_OPTIMIZATION_RESULT_HPP
#define SET_OPTIMIZATION_RESULT_HPP

#include <vector>

/**
 * @brief An independent vertex-set solution with an explicit quality guarantee.
 * For minimization, size <= factor * OPT; for maximization, OPT <= factor * size.
 * The factor concerns cardinality, not weight. Later graph changes do not update it.
 */
struct VertexSetResult
{
    std::vector<int> vertices;           ///< Selected original vertices, strictly increasing.
    bool exact = false;                  ///< Whether the whole solution is guaranteed optimal.
    double approximation_factor = 1.0;   ///< Overall worst-case factor, not observed error.
};

/** @brief An independent edge-set solution; quality fields use the same rules as VertexSetResult. */
struct EdgeSetResult
{
    std::vector<int> edge_ids;            ///< Selected original edge ids, strictly increasing.
    bool exact = false;
    double approximation_factor = 1.0;
};

#endif
