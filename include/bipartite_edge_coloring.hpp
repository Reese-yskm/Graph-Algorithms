#ifndef BIPARTITE_EDGE_COLORING_HPP
#define BIPARTITE_EDGE_COLORING_HPP

#include "graph.hpp"
#include "bipartite_matching.hpp"
#include "edge_coloring_result.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Optimal bipartite edge coloring by regularization and recursive decomposition. */
class BipartiteEdgeColoring
{
public:
    /**
     * @brief Automatically partition the graph and color its edges with exactly Delta colors.
     * Delta is the maximum degree, counting parallel edges separately. Supports
     * disconnected and empty graphs; weights are ignored. Results use original ids.
     * @throws std::invalid_argument If directed or not bipartite, including self-loops.
     * @throws std::length_error If auxiliary vertex or edge ids cannot fit in int.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n + m*sqrt(m/Delta+1)*log(Delta+1)) for Delta > 0, O(n) otherwise.
     * Space: O(n+m), including the result. Recursion depth is O(log(Delta+1)).
     */
    static EdgeColoringResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Bipartite edge coloring requires an undirected graph");
        }
        Solver solver(graph);
        return solver.solve();
    }

private:
    struct WorkEdge
    {
        int left;
        int right;
        int original_id; // -1 denotes a temporary regularization edge.
    };

    class Solver
    {
    public:
        explicit Solver(const Graph &graph) : graph(graph)
        {
            res.color.assign(graph.edge_count(), 0);
        }

        EdgeColoringResult solve()
        {
            int n = graph.vertex_count();
            auto part = partition();
            int delta = 0;
            for (int u = 1; u <= n; u++)
            {
                delta = std::max(delta, static_cast<int>(graph.get_adj(u).size()));
            }
            res.color_count = delta;
            if (delta == 0)
            {
                return res;
            }

            std::vector<int> bin(static_cast<std::size_t>(n) + 1, -1);
            std::vector<int> load[2];
            for (int side = 0; side < 2; side++)
            {
                for (int u = 1; u <= n; u++)
                {
                    int degree = static_cast<int>(graph.get_adj(u).size());
                    if (part[u] != side || degree == 0)
                    {
                        continue;
                    }
                    if (load[side].empty() || degree > delta - load[side].back())
                    {
                        load[side].push_back(0);
                    }
                    bin[u] = static_cast<int>(load[side].size()) - 1;
                    load[side].back() += degree;
                }
            }
            bins = static_cast<int>(std::max(load[0].size(), load[1].size()));
            long long edge_count = static_cast<long long>(bins) * delta;
            if (bins > (std::numeric_limits<int>::max() - 1) / 2 ||
                edge_count > std::numeric_limits<int>::max())
            {
                throw std::length_error("Bipartite coloring auxiliary graph is too large");
            }
            load[0].resize(bins, 0);
            load[1].resize(bins, 0);
            std::vector<WorkEdge> edges;
            edges.reserve(static_cast<std::size_t>(edge_count));
            for (int id = 0; id < graph.edge_count(); id++)
            {
                const Graph::Edge &edge = graph.get_edge(id);
                int u = part[edge.from] == 0 ? edge.from : edge.to;
                int v = part[edge.from] == 0 ? edge.to : edge.from;
                edges.push_back({bin[u], bin[v], id});
            }

            // Packing bounds bins*Delta by O(m), so regularization stays sparse.
            int left = 0;
            int right = 0;
            while (left < bins && right < bins)
            {
                if (load[0][left] == delta)
                {
                    left++;
                    continue;
                }
                if (load[1][right] == delta)
                {
                    right++;
                    continue;
                }
                int count = std::min(delta - load[0][left], delta - load[1][right]);
                for (int i = 0; i < count; i++)
                {
                    edges.push_back({left, right, -1});
                }
                load[0][left] += count;
                load[1][right] += count;
            }
            color_regular(std::move(edges), delta, 1);
            return res;
        }

    private:
        const Graph &graph;
        int bins = 0;
        EdgeColoringResult res;

        std::vector<int> partition() const
        {
            int n = graph.vertex_count();
            std::vector<int> part(static_cast<std::size_t>(n) + 1, -1);
            std::queue<int> q;
            for (int source = 1; source <= n; source++)
            {
                if (part[source] != -1)
                {
                    continue;
                }
                part[source] = 0;
                q.push(source);
                while (!q.empty())
                {
                    int u = q.front();
                    q.pop();
                    for (int id : graph.get_adj(u))
                    {
                        int v = graph.next_vertex(u, id);
                        if (part[v] == -1)
                        {
                            part[v] = 1 - part[u];
                            q.push(v);
                        }
                        else if (part[v] == part[u])
                        {
                            throw std::invalid_argument("Graph is not bipartite");
                        }
                    }
                }
            }
            return part;
        }

        void assign(const WorkEdge &edge, int color)
        {
            if (edge.original_id != -1)
            {
                res.color[edge.original_id] = color;
            }
        }

        std::pair<std::vector<WorkEdge>, std::vector<WorkEdge>> split_even(
            const std::vector<WorkEdge> &edges) const
        {
            std::vector<std::vector<int>> adj(static_cast<std::size_t>(2 * bins) + 1);
            for (int id = 0; id < static_cast<int>(edges.size()); id++)
            {
                adj[edges[id].left + 1].push_back(id);
                adj[bins + edges[id].right + 1].push_back(id);
            }
            std::vector<std::size_t> pos(adj.size(), 0);
            std::vector<bool> used(edges.size(), false);
            std::vector<WorkEdge> first, second;
            first.reserve(edges.size() / 2);
            second.reserve(edges.size() / 2);
            std::vector<std::pair<int, int>> st;
            std::vector<int> trail;
            for (int root = 1; root <= 2 * bins; root++)
            {
                while (pos[root] < adj[root].size() && used[adj[root][pos[root]]])
                {
                    pos[root]++;
                }
                if (pos[root] == adj[root].size())
                {
                    continue;
                }
                st.push_back({root, -1});
                trail.clear();
                while (!st.empty())
                {
                    int u = st.back().first;
                    while (pos[u] < adj[u].size() && used[adj[u][pos[u]]])
                    {
                        pos[u]++;
                    }
                    if (pos[u] == adj[u].size())
                    {
                        int incoming = st.back().second;
                        st.pop_back();
                        if (incoming != -1)
                        {
                            trail.push_back(incoming);
                        }
                    }
                    else
                    {
                        int id = adj[u][pos[u]++];
                        used[id] = true;
                        int v = u <= bins ? bins + edges[id].right + 1 : edges[id].left + 1;
                        st.push_back({v, id});
                    }
                }
                if (trail.size() % 2 != 0)
                {
                    throw std::logic_error("Bipartite Euler circuit has odd length");
                }
                std::reverse(trail.begin(), trail.end());
                // Alternating an even bipartite circuit halves every vertex degree.
                for (std::size_t i = 0; i < trail.size(); i++)
                {
                    (i % 2 == 0 ? first : second).push_back(edges[trail[i]]);
                }
            }
            return {std::move(first), std::move(second)};
        }

        void color_regular(std::vector<WorkEdge> edges, int degree, int first_color)
        {
            if (degree == 1)
            {
                for (const WorkEdge &edge : edges)
                {
                    assign(edge, first_color);
                }
                return;
            }
            if (bins == 1)
            {
                for (int i = 0; i < degree; i++)
                {
                    assign(edges[i], first_color + i);
                }
                return;
            }
            if (degree % 2 == 1)
            {
                Graph local(2 * bins);
                for (const WorkEdge &edge : edges)
                {
                    local.add_edge(edge.left + 1, bins + edge.right + 1);
                }
                auto matching = BipartiteMatching::run(local);
                if (matching.size != bins)
                {
                    throw std::logic_error("Regular bipartite graph lacks a perfect matching");
                }
                std::vector<bool> selected(edges.size(), false);
                for (int id : matching.edge_ids)
                {
                    selected[id] = true;
                    assign(edges[id], first_color);
                }
                std::vector<WorkEdge> remaining;
                remaining.reserve(edges.size() - matching.edge_ids.size());
                for (std::size_t id = 0; id < edges.size(); id++)
                {
                    if (!selected[id])
                    {
                        remaining.push_back(edges[id]);
                    }
                }
                color_regular(std::move(remaining), degree - 1, first_color + 1);
                return;
            }
            auto halves = split_even(edges);
            color_regular(std::move(halves.first), degree / 2, first_color);
            color_regular(std::move(halves.second), degree / 2, first_color + degree / 2);
        }
    };
};

#endif
