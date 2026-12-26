#ifndef BIPARTITE_MATCHING_HPP
#define BIPARTITE_MATCHING_HPP

#include "graph.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

/** @brief An independent maximum-cardinality matching snapshot. */
struct BipartiteMatchingResult
{
    int size = 0;               ///< Number of matching edges.
    std::vector<int> match;      ///< Partner vertex, or -1 if unmatched; index 0 unused.
    std::vector<int> edge_ids;   ///< Selected original edge ids; order is unspecified.
};

/** @brief Stateless Hopcroft-Karp matching with iterative augmenting searches. */
class BipartiteMatching
{
public:
    /**
     * @brief Automatically partition a bipartite graph and find a maximum matching.
     * @return Matching size, partners and edge ids in the original numbering.
     *         Edgeless graphs, including n == 0, have matching size 0.
     * @throws std::invalid_argument If directed or not bipartite, including self-loops.
     * @note Parallel edges are supported; weights are ignored. Does not modify
     *       the graph; callers must not modify it during the run. Maximizes edge
     *       count, not weight. Later graph changes do not update the result.
     * Time: O((n + m) * sqrt(n + 1)). Space: O(n), including the result.
     */
    static BipartiteMatchingResult run(const Graph &graph)
    {
        int n = graph.vertex_count();
        if (graph.is_directed())
        {
            throw std::invalid_argument("Matching requires an undirected graph");
        }
        std::vector<int> left = find_left(graph);

        BipartiteMatchingResult res;
        res.match.assign(static_cast<std::size_t>(n) + 1, -1);
        std::size_t size = static_cast<std::size_t>(n) + 1;
        std::vector<int> dist(size), chosen(size, -1);
        std::vector<std::size_t> pos(size, 0);
        int inf = std::numeric_limits<int>::max();

        while (build_layers(graph, left, res.match, dist, inf))
        {
            std::fill(pos.begin(), pos.end(), 0);
            for (int u : left)
            {
                if (res.match[u] == -1 &&
                    augment(graph, u, res.match, chosen, dist, pos, inf))
                {
                    res.size++;
                }
            }
        }
        for (int u : left)
        {
            if (res.match[u] != -1)
            {
                res.edge_ids.push_back(chosen[u]);
            }
        }
        return res;
    }

private:
    static std::vector<int> find_left(const Graph &graph)
    {
        int n = graph.vertex_count();
        std::vector<int> color(static_cast<std::size_t>(n) + 1, -1);
        std::queue<int> q;
        for (int source = 1; source <= n; source++)
        {
            if (color[source] != -1)
            {
                continue;
            }
            color[source] = 0;
            q.push(source);
            while (!q.empty())
            {
                int u = q.front();
                q.pop();
                for (int id : graph.get_adj(u))
                {
                    int v = graph.next_vertex(u, id);
                    if (color[v] == -1)
                    {
                        color[v] = 1 - color[u];
                        q.push(v);
                    }
                    else if (color[v] == color[u])
                    {
                        throw std::invalid_argument("Graph is not bipartite");
                    }
                }
            }
        }

        std::vector<int> left;
        for (int u = 1; u <= n; u++)
        {
            if (color[u] == 0)
            {
                left.push_back(u);
            }
        }
        return left;
    }

    static bool build_layers(const Graph &graph, const std::vector<int> &left,
                             const std::vector<int> &match,
                             std::vector<int> &dist, int inf)
    {
        std::fill(dist.begin(), dist.end(), inf);
        std::queue<int> q;
        for (int u : left)
        {
            if (match[u] == -1)
            {
                dist[u] = 0;
                q.push(u);
            }
        }
        // Vertex 0 is NIL: reaching it means a free right endpoint was found.
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            if (dist[u] >= dist[0])
            {
                continue;
            }
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                int next = match[v] == -1 ? 0 : match[v];
                if (dist[next] == inf)
                {
                    dist[next] = dist[u] + 1;
                    if (next != 0)
                    {
                        q.push(next);
                    }
                }
            }
        }
        return dist[0] != inf;
    }

    static bool augment(const Graph &graph, int root,
                        std::vector<int> &match, std::vector<int> &chosen,
                        std::vector<int> &dist, std::vector<std::size_t> &pos,
                        int inf)
    {
        std::vector<int> path{root};
        std::vector<int> via;
        while (!path.empty())
        {
            int u = path.back();
            const std::vector<int> &adj = graph.get_adj(u);
            bool advanced = false;
            while (pos[u] < adj.size())
            {
                int id = adj[pos[u]++];
                int v = graph.next_vertex(u, id);
                int next = match[v] == -1 ? 0 : match[v];
                if (dist[next] != dist[u] + 1)
                {
                    continue;
                }
                via.push_back(id);
                if (next == 0)
                {
                    // Each saved edge becomes a matching edge along the path.
                    for (std::size_t i = 0; i < path.size(); i++)
                    {
                        int left = path[i];
                        int right = graph.next_vertex(left, via[i]);
                        match[left] = right;
                        match[right] = left;
                        chosen[left] = via[i];
                    }
                    return true;
                }
                path.push_back(next);
                advanced = true;
                break;
            }
            if (!advanced)
            {
                // A failed left vertex cannot finish a shortest path this phase.
                dist[u] = inf;
                path.pop_back();
                if (!via.empty())
                {
                    via.pop_back();
                }
            }
        }
        return false;
    }
};

#endif
