#ifndef MAX_FLOW_RESULT_HPP
#define MAX_FLOW_RESULT_HPP

#include <vector>

/**
 * @brief An independent maximum-flow and minimum-cut snapshot.
 * No network reference is retained. Later network changes do not update results.
 */
struct MaxFlowResult
{
    int source;                    ///< Source vertex.
    int sink;                      ///< Sink vertex, distinct from source.
    long long value = 0;            ///< Maximum flow value, equal to minimum cut capacity.
    std::vector<long long> flow;    ///< Original edge id -> flow in 0..capacity; loop flows are 0.
    std::vector<bool> source_side;  ///< Residual reachability from source, indexed by 1..n.
};

#endif
