#ifndef VERTEX_SETS_HPP
#define VERTEX_SETS_HPP

#include "graph.hpp"
#include "set_optimization_detail.hpp"
#include "set_optimization_result.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

/** @brief Independent set with exact bipartite and greedy general-component branches. */
class VertexIndependentSet
{
public:
    /**
     * @brief Solve each component independently and return original vertex ids.
     * Bipartite components are exact; others use current minimum-degree greedy,
     * with factor max(1, (Delta_i+2)/3). Delta_i counts
     * distinct neighbors within that component. The overall factor is the maximum;
     * exact is true only when all components take an exact branch.
     * Supports parallel edges and empty graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n+m + sum_B((n_i+m_i)*sqrt(n_i+1))
     *             + sum_G((n_i+m_i)*log(n_i+m_i+1))).
     * B/G denote bipartite/nonbipartite components.
     * Space: O(n+m), including the result.
     */
    static VertexSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        int n = graph.vertex_count();
        VertexSetResult res;
        res.exact = true;
        std::vector<bool> selected(static_cast<std::size_t>(n) + 1, false);
        std::vector<int> local_of(static_cast<std::size_t>(n) + 1, 0);
        auto components = set_optimization_detail::split_components(graph);
        for (const auto &component : components)
        {
            if (component.edge_ids.empty())
            {
                selected[component.vertices.front()] = true;
                continue;
            }
            auto local = set_optimization_detail::component_graph(graph, component, local_of);
            if (component.bipartite)
            {
                auto color = set_optimization_detail::component_coloring(component);
                auto cover = set_optimization_detail::bipartite_vertex_cover(local, color);
                for (int u : component.vertices)
                {
                    selected[u] = true;
                }
                for (int u : cover)
                {
                    selected[component.vertices[u - 1]] = false;
                }
            }
            else
            {
                auto part = approximate(local);
                res.exact = false;
                res.approximation_factor = std::max(res.approximation_factor, part.approximation_factor);
                for (int u : part.vertices)
                {
                    selected[component.vertices[u - 1]] = true;
                }
            }
        }
        for (int u = 1; u <= n; u++)
        {
            if (selected[u])
            {
                res.vertices.push_back(u);
            }
        }
        return res;
    }

private:
    static VertexSetResult approximate(const Graph &graph)
    {
        int n = graph.vertex_count();
        VertexSetResult res;
        auto adj = set_optimization_detail::unique_neighbors(graph);
        std::vector<int> degree(static_cast<std::size_t>(n) + 1, 0);
        std::vector<bool> active(static_cast<std::size_t>(n) + 1, true);
        using Entry = std::pair<int, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
        int maximum_degree = 0;
        for (int u = 1; u <= n; u++)
        {
            degree[u] = static_cast<int>(adj[u].size());
            maximum_degree = std::max(maximum_degree, degree[u]);
            heap.push({degree[u], u});
        }
        while (!heap.empty())
        {
            auto [current_degree, u] = heap.top();
            heap.pop();
            if (!active[u] || current_degree != degree[u])
            {
                continue;
            }
            res.vertices.push_back(u);
            std::vector<int> removed{u};
            for (int v : adj[u])
            {
                if (active[v])
                {
                    removed.push_back(v);
                }
            }
            // Remove the whole closed neighborhood before updating remaining degrees.
            for (int x : removed)
            {
                active[x] = false;
            }
            for (int x : removed)
            {
                for (int v : adj[x])
                {
                    if (active[v])
                    {
                        degree[v]--;
                        heap.push({degree[v], v});
                    }
                }
            }
        }
        std::sort(res.vertices.begin(), res.vertices.end());
        res.approximation_factor = std::max(1.0, (maximum_degree + 2.0) / 3.0);
        return res;
    }
};

/** @brief Vertex cover with exact bipartite and 2-approximate general-component branches. */
class VertexCover
{
public:
    /**
     * @brief Cover all edges, solving each component independently.
     * Bipartite components are exact; others use a 2-approximation. The overall
     * factor is the maximum, and exact is true only when all components are exact.
     * Isolated vertices need not be selected. Results retain original vertex ids.
     * Supports parallel edges and empty graphs; weights are ignored.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O(n+m + sum_B((n_i+m_i)*sqrt(n_i+1))), over bipartite components B.
     * Space: O(n+m), including the result.
     */
    static VertexSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        int n = graph.vertex_count();
        VertexSetResult res;
        res.exact = true;
        std::vector<bool> selected(static_cast<std::size_t>(n) + 1, false);
        std::vector<int> local_of(static_cast<std::size_t>(n) + 1, 0);
        auto components = set_optimization_detail::split_components(graph);
        for (const auto &component : components)
        {
            if (component.edge_ids.empty())
            {
                continue;
            }
            auto local = set_optimization_detail::component_graph(graph, component, local_of);
            if (component.bipartite)
            {
                auto color = set_optimization_detail::component_coloring(component);
                auto cover = set_optimization_detail::bipartite_vertex_cover(local, color);
                for (int u : cover)
                {
                    selected[component.vertices[u - 1]] = true;
                }
            }
            else
            {
                res.exact = false;
                res.approximation_factor = 2.0;
                for (int id : set_optimization_detail::maximal_matching(local))
                {
                    const Graph::Edge &edge = local.get_edge(id);
                    selected[component.vertices[edge.from - 1]] = true;
                    selected[component.vertices[edge.to - 1]] = true;
                }
            }
        }
        for (int u = 1; u <= graph.vertex_count(); u++)
        {
            if (selected[u])
            {
                res.vertices.push_back(u);
            }
        }
        return res;
    }
};

/** @brief Greedy set-cover approximation of minimum vertex domination. */
class VertexDominatingSet
{
public:
    /**
     * @brief Select vertices whose closed neighborhoods cover all vertices.
     * Choose maximum newly covered count, including already dominated candidates.
     * Supports parallel edges and isolated vertices; weights are ignored.
     * Factor: H(Delta+1), where Delta counts distinct neighbors. Edgeless graphs
     * are solved exactly, including n == 0.
     * @throws std::invalid_argument If directed or containing a self-loop.
     * @note Does not modify the graph; callers must not modify it during the run.
     * Time: O((n+m)*log(n+m+1)). Space: O(n+m), including the result.
     */
    static VertexSetResult run(const Graph &graph)
    {
        set_optimization_detail::validate(graph);
        int n = graph.vertex_count();
        auto adj = set_optimization_detail::unique_neighbors(graph);
        std::vector<int> gain(static_cast<std::size_t>(n) + 1, 0);
        std::vector<bool> covered(static_cast<std::size_t>(n) + 1, false);
        std::priority_queue<std::pair<int, int>> heap;
        int maximum_degree = 0;
        for (int u = 1; u <= n; u++)
        {
            int degree = static_cast<int>(adj[u].size());
            maximum_degree = std::max(maximum_degree, degree);
            gain[u] = degree + 1;
            heap.push({gain[u], u});
        }
        VertexSetResult res;
        int remaining = n;
        while (remaining > 0)
        {
            auto [current_gain, u] = heap.top();
            heap.pop();
            if (current_gain != gain[u] || current_gain == 0)
            {
                continue;
            }
            res.vertices.push_back(u);
            std::vector<int> newly_covered;
            if (!covered[u])
            {
                newly_covered.push_back(u);
            }
            for (int v : adj[u])
            {
                if (!covered[v])
                {
                    newly_covered.push_back(v);
                }
            }
            for (int x : newly_covered)
            {
                covered[x] = true;
                remaining--;
                gain[x]--;
                heap.push({gain[x], x});
                for (int v : adj[x])
                {
                    gain[v]--;
                    heap.push({gain[v], v});
                }
            }
        }
        std::sort(res.vertices.begin(), res.vertices.end());
        res.exact = maximum_degree == 0;
        res.approximation_factor = 0.0;
        for (int i = 1; i <= maximum_degree + 1; i++)
        {
            res.approximation_factor += 1.0 / i;
        }
        return res;
    }
};

#endif
