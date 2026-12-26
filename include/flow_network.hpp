#ifndef FLOW_NETWORK_HPP
#define FLOW_NETWORK_HPP

#include "graph.hpp"

#include <limits>
#include <stdexcept>
#include <vector>

/**
 * @brief An owning directed network of nonnegative integer capacities.
 * Vertices use 1..n; edge ids use 0..m-1. Parallel, opposite and loop edges
 * remain independent. Residual edges belong to solvers, not this input model.
 * Copies own independent storage. Queries take O(1) time; storage is O(m).
 * Returned views require a live, unreplaced owner.
 */
class FlowNetwork
{
public:
    struct Edge
    {
        int from;           ///< Source vertex.
        int to;             ///< Target vertex.
        long long capacity; ///< Nonnegative original capacity.
    };

    /**
     * @brief Construct n vertices with no edges; n == 0 is allowed.
     * @throws std::invalid_argument If n is negative.
     * Time and space: O(1).
     */
    explicit FlowNetwork(int n) : n(n)
    {
        if (n < 0)
        {
            throw std::invalid_argument("Negative vertex count");
        }
    }

    /**
     * @brief Copy a directed graph, treating weights as capacities and preserving ids.
     * @throws std::invalid_argument If undirected or containing a negative weight.
     * Time and space: O(m). The original graph is not retained or modified.
     */
    explicit FlowNetwork(const Graph &graph) : FlowNetwork(graph.vertex_count())
    {
        if (!graph.is_directed())
        {
            throw std::invalid_argument("Flow network conversion requires a directed graph");
        }
        for (const Graph::Edge &edge : graph.get_edges())
        {
            add_edge(edge.from, edge.to, edge.weight);
        }
    }

    /** @brief Return the vertex count. */
    int vertex_count() const
    {
        return n;
    }

    /** @brief Return the number of original directed edges. */
    int edge_count() const
    {
        return static_cast<int>(edges.size());
    }

    /**
     * @brief Add a directed edge and return its stable id, the previous edge count.
     * Zero capacity, parallel edges and self-loops are allowed.
     * @throws std::out_of_range If an endpoint is outside 1..n.
     * @throws std::invalid_argument If capacity is negative.
     * @throws std::length_error If the edge count would exceed int range.
     * @warning Insertion may invalidate references and iterators to edge records.
     * Time: amortized O(1).
     */
    int add_edge(int u, int v, long long capacity)
    {
        if (u < 1 || u > n || v < 1 || v > n)
        {
            throw std::out_of_range("Invalid flow-network endpoint");
        }
        if (capacity < 0)
        {
            throw std::invalid_argument("Negative edge capacity");
        }
        if (edges.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        {
            throw std::length_error("Too many flow-network edges");
        }
        int id = static_cast<int>(edges.size());
        edges.push_back({u, v, capacity});
        return id;
    }

    /**
     * @brief Return a read-only edge reference, without copying.
     * @throws std::out_of_range If id is invalid.
     * @warning add_edge() may invalidate the reference.
     */
    const Edge &get_edge(int id) const
    {
        if (id < 0 || id >= edge_count())
        {
            throw std::out_of_range("Invalid flow-network edge id");
        }
        return edges[id];
    }

    /** @brief Return a read-only edge-table view ordered by id, not a snapshot. */
    const std::vector<Edge> &get_edges() const
    {
        return edges;
    }

private:
    int n;
    std::vector<Edge> edges;
};

#endif
