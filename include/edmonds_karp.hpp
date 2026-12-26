#ifndef EDMONDS_KARP_HPP
#define EDMONDS_KARP_HPP

#include "flow_network.hpp"
#include "max_flow_result.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

/** @brief Stateless Edmonds-Karp maximum flow using BFS augmenting paths. */
class EdmondsKarp
{
public:
    /**
     * @brief Compute a maximum flow from zero and a minimum cut.
     * Supports zero capacities, parallel edges, opposite edges and self-loops.
     * @param source Source in 1..n.
     * @param sink Sink in 1..n, distinct from source.
     * @throws std::out_of_range If either endpoint is invalid.
     * @throws std::invalid_argument If source equals sink.
     * @throws std::length_error If residual edge ids cannot fit in int.
     * @throws std::overflow_error If the maximum flow exceeds long long range.
     * @note Does not modify the network; callers must not modify it during the run.
     *       All residual capacities are local to this invocation.
     * Time: O(n*m^2 + n + m). Space: O(n + m), including the result.
     */
    static MaxFlowResult run(const FlowNetwork &network, int source, int sink)
    {
        int n = network.vertex_count();
        int m = network.edge_count();
        if (source < 1 || source > n || sink < 1 || sink > n)
        {
            throw std::out_of_range("Invalid flow source or sink");
        }
        if (source == sink)
        {
            throw std::invalid_argument("Flow source and sink must differ");
        }
        if (m > std::numeric_limits<int>::max() / 2)
        {
            throw std::length_error("Too many residual edges");
        }

        struct ResidualEdge
        {
            int to;
            long long capacity;
        };
        std::size_t size = static_cast<std::size_t>(n) + 1;
        std::vector<std::vector<int>> adj(size);
        std::vector<ResidualEdge> edges;
        for (const FlowNetwork::Edge &edge : network.get_edges())
        {
            int id = static_cast<int>(edges.size());
            edges.push_back({edge.to, edge.capacity});
            edges.push_back({edge.from, 0});
            adj[edge.from].push_back(id);
            adj[edge.to].push_back(id + 1);
        }

        MaxFlowResult res;
        res.source = source;
        res.sink = sink;
        std::vector<int> pre(size, -1), touched;
        while (true)
        {
            // Reset only discovered vertices, so isolates add no cost per BFS.
            for (int u : touched)
            {
                pre[u] = -1;
            }
            touched.clear();
            std::queue<int> q;
            pre[source] = -2;
            touched.push_back(source);
            q.push(source);
            while (!q.empty() && pre[sink] == -1)
            {
                int u = q.front();
                q.pop();
                for (int id : adj[u])
                {
                    int v = edges[id].to;
                    if (pre[v] == -1 && edges[id].capacity > 0)
                    {
                        pre[v] = id;
                        touched.push_back(v);
                        q.push(v);
                        if (v == sink)
                        {
                            break;
                        }
                    }
                }
            }
            if (pre[sink] == -1)
            {
                break;
            }

            long long amount = std::numeric_limits<long long>::max();
            for (int v = sink; v != source; v = edges[pre[v] ^ 1].to)
            {
                amount = std::min(amount, edges[pre[v]].capacity);
            }
            if (res.value > std::numeric_limits<long long>::max() - amount)
            {
                throw std::overflow_error("Maximum flow exceeds long long range");
            }
            for (int v = sink; v != source; v = edges[pre[v] ^ 1].to)
            {
                int id = pre[v];
                edges[id].capacity -= amount;
                // Each residual pair sums to its original capacity, so this fits.
                edges[id ^ 1].capacity += amount;
            }
            res.value += amount;
        }

        res.flow.resize(m);
        for (int id = 0; id < m; id++)
        {
            res.flow[id] = network.get_edge(id).capacity - edges[2 * id].capacity;
        }
        res.source_side.assign(size, false);
        for (int u : touched)
        {
            res.source_side[u] = true;
        }
        return res;
    }
};

#endif
