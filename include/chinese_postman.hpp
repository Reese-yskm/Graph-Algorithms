#ifndef CHINESE_POSTMAN_HPP
#define CHINESE_POSTMAN_HPP

#include "graph.hpp"
#include "dijkstra.hpp"
#include "euler_trail.hpp"
#include "minimum_weight_perfect_matching.hpp"

#include <algorithm>
#include <map>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief An independent minimum-cost closed edge-covering walk. */
struct ChinesePostmanResult
{
    long long total_weight = 0; ///< Cost of the entire closed walk.
    long long added_weight = 0; ///< Cost beyond traversing each original edge once.
    std::vector<int> vertices;  ///< Visit sequence; first equals last for a nonempty walk.
    std::vector<int> edge_ids;  ///< Original edge ids in walk order, with repetitions.
};

/** @brief Exact undirected Chinese postman using shortest paths and weighted blossoms. */
class ChinesePostman
{
public:
    /**
     * @brief Return a minimum-cost closed walk covering every edge at least once.
     * Requires nonnegative weights and a connected subgraph of nonisolated
     * vertices. Isolated vertices are ignored; parallel edges and loops are kept.
     * If m == 0, returns zero cost and {1}, or no vertices when n == 0.
     * @throws std::invalid_argument If directed or any weight is negative.
     * @throws std::domain_error If edges lie in different connected components.
     * @throws std::overflow_error If a cost or intermediate matching/path value overflows.
     * @throws std::length_error If the augmented graph or blossom indices exceed int range.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Let k be the odd-vertex count and L the output edge count.
     * Time: O((k+1)*(n + m*log(m+1)) + k^3 + L*log(L+1)).
     * Space: O(n + m + k^2 + L), including the result.
     */
    static ChinesePostmanResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Chinese postman requires an undirected graph");
        }
        int n = graph.vertex_count();
        int m = graph.edge_count();
        ChinesePostmanResult res;
        for (const Graph::Edge &edge : graph.get_edges())
        {
            if (edge.weight < 0)
            {
                throw std::invalid_argument("Chinese postman requires nonnegative weights");
            }
            res.total_weight = weighted_matching_detail::add(res.total_weight, edge.weight);
        }
        if (m == 0)
        {
            if (n > 0)
            {
                res.vertices.push_back(1);
            }
            return res;
        }

        int start = graph.get_edge(0).from;
        std::vector<bool> visited(static_cast<std::size_t>(n) + 1, false);
        std::queue<int> q;
        visited[start] = true;
        q.push(start);
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                if (!visited[v])
                {
                    visited[v] = true;
                    q.push(v);
                }
            }
        }
        std::vector<int> odd;
        for (int u = 1; u <= n; u++)
        {
            if (!graph.get_adj(u).empty() && !visited[u])
            {
                throw std::domain_error("No closed walk can cover disconnected edge components");
            }
            if (graph.get_adj(u).size() % 2 == 1)
            {
                odd.push_back(u);
            }
        }

        Graph work = graph;
        std::vector<int> original(m);
        std::iota(original.begin(), original.end(), 0);
        if (!odd.empty())
        {
            int k = static_cast<int>(odd.size());
            Graph metric(k);
            for (int i = 0; i < k; i++)
            {
                auto paths = Dijkstra::run(graph, odd[i]);
                for (int j = i + 1; j < k; j++)
                {
                    metric.add_edge(i + 1, j + 1, paths.dist[odd[j]]);
                }
            }
            auto pairs = MinimumWeightPerfectMatching::run(metric);
            res.added_weight = pairs.total_weight;
            res.total_weight = weighted_matching_detail::add(res.total_weight, res.added_weight);
            for (int i = 0; i < k; i++)
            {
                int j = pairs.match[i + 1] - 1;
                if (i >= j)
                {
                    continue;
                }
                auto paths = Dijkstra::run(graph, odd[i]);
                for (int v = odd[j]; v != odd[i]; v = paths.pre[v])
                {
                    int id = paths.pre_edge[v];
                    const Graph::Edge &edge = graph.get_edge(id);
                    work.add_edge(edge.from, edge.to, edge.weight);
                    original.push_back(id);
                }
            }
        }

        res.vertices = EulerTrail::run(work);
        if (res.vertices.empty() || res.vertices.front() != res.vertices.back())
        {
            throw std::logic_error("Augmentation did not produce an Euler circuit");
        }

        // EulerTrail returns vertices; recover edge instances, including parallel
        // edges of different weights, from the augmented multiset of endpoints.
        std::map<std::pair<int, int>, std::vector<int>> pool;
        for (int id = 0; id < work.edge_count(); id++)
        {
            const Graph::Edge &edge = work.get_edge(id);
            pool[std::minmax(edge.from, edge.to)].push_back(original[id]);
        }
        res.edge_ids.reserve(work.edge_count());
        for (std::size_t i = 1; i < res.vertices.size(); i++)
        {
            std::pair<int, int> key = std::minmax(res.vertices[i - 1], res.vertices[i]);
            auto it = pool.find(key);
            if (it == pool.end() || it->second.empty())
            {
                throw std::logic_error("Euler circuit contains a nonexistent edge instance");
            }
            res.edge_ids.push_back(it->second.back());
            it->second.pop_back();
        }
        return res;
    }
};

#endif
