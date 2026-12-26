#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <limits>
#include <stdexcept>
#include <vector>

/**
 * @brief An owning adjacency-list graph with integer weights.
 * Vertices use 1..n; edge ids use 0..m-1. Parallel edges and self-loops are kept.
 * Copies are independent. Weight restrictions are the algorithm's responsibility.
 * Returned views require a live, unreplaced owner. Queries take O(1) time;
 * total storage is O(n + m).
 */
class Graph
{
public:
    /** @brief One edge; its table index is its id. */
    struct Edge
    {
        int from;         ///< Source, or first undirected endpoint.
        int to;           ///< Target, or second undirected endpoint.
        long long weight; ///< Integer weight.
    };

    /**
     * @brief Construct an edgeless graph; n == 0 is allowed.
     * @param directed True for directed edges; false for undirected edges.
     * @throws std::invalid_argument If n is negative.
     * Time and space: O(n).
     */
    explicit Graph(int n, bool directed = false)
        : n(n), directed(directed)
    {
        if (n < 0)
        {
            throw std::invalid_argument("Negative vertex count");
        }
        adj.resize(static_cast<std::size_t>(n) + 1);
    }

    /** @brief Return the vertex count. */
    int vertex_count() const
    {
        return n;
    }

    /** @brief Return the edge count; each self-loop or parallel edge counts once. */
    int edge_count() const
    {
        return static_cast<int>(edges.size());
    }

    /** @brief Return whether edges are directed. */
    bool is_directed() const
    {
        return directed;
    }

    /**
     * @brief Add an edge and return its stable id, the previous edge count.
     * Endpoints must be in 1..n. Weight defaults to 1; any long long is accepted.
     * @throws std::out_of_range If an endpoint is invalid.
     * @throws std::length_error If the edge count would exceed the int range.
     * @warning Insertion may invalidate references and iterators to stored
     *          elements. Keep ids across insertions; do not insert while iterating.
     * Time: amortized O(1).
     */
    int add_edge(int u, int v, long long weight = 1)
    {
        check_vertex(u);
        check_vertex(v);
        if (edges.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        {
            throw std::length_error("Too many edges");
        }

        int id = static_cast<int>(edges.size());
        edges.push_back({u, v, weight});
        adj[u].push_back(id);
        if (!directed)
        {
            adj[v].push_back(id);
        }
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
            throw std::out_of_range("Invalid edge id");
        }
        return edges[id];
    }

    /**
     * @brief Return a read-only edge-table view ordered by id, not a snapshot.
     */
    const std::vector<Edge> &get_edges() const
    {
        return edges;
    }

    /**
     * @brief Return outgoing (directed) or incident (undirected) edge ids.
     * The read-only view follows insertion order, not a snapshot. Undirected
     * self-loops appear twice; list size equals degree, or directed out-degree.
     * @throws std::out_of_range If u is invalid.
     */
    const std::vector<int> &get_adj(int u) const
    {
        check_vertex(u);
        return adj[u];
    }

    /**
     * @brief Return the endpoint reached along edge id from u; self-loops return u.
     * @throws std::out_of_range If u or id is invalid.
     * @throws std::invalid_argument If the edge cannot be traversed from u.
     * Directed edges are traversable only from source to target.
     */
    int next_vertex(int u, int id) const
    {
        check_vertex(u);
        const Edge &edge = get_edge(id);
        if (edge.from == u)
        {
            return edge.to;
        }
        if (!directed && edge.to == u)
        {
            return edge.from;
        }
        throw std::invalid_argument("Edge cannot be traversed from this vertex");
    }

private:
    int n;
    bool directed;
    std::vector<Edge> edges;
    std::vector<std::vector<int>> adj;

    void check_vertex(int u) const
    {
        if (u < 1 || u > n)
        {
            throw std::out_of_range("Invalid vertex id");
        }
    }
};

#endif
