#ifndef SET_OPTIMIZATION_DETAIL_HPP
#define SET_OPTIMIZATION_DETAIL_HPP

#include "graph.hpp"
#include "bipartite.hpp"
#include "bipartite_matching.hpp"
#include "general_matching.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace set_optimization_detail
{
inline void validate(const Graph &graph)
{
    if (graph.is_directed())
    {
        throw std::invalid_argument("Set optimization requires an undirected graph");
    }
    for (const Graph::Edge &edge : graph.get_edges())
    {
        if (edge.from == edge.to)
        {
            throw std::invalid_argument("Set optimization requires a loop-free graph");
        }
    }
}

inline GeneralMatchingResult maximum_matching(const Graph &graph)
{
    if (!Bipartite::run(graph))
    {
        return GeneralMatching::run(graph);
    }
    auto matching = BipartiteMatching::run(graph);
    GeneralMatchingResult res;
    res.size = matching.size;
    res.match = std::move(matching.match);
    res.edge_ids = std::move(matching.edge_ids);
    return res;
}

inline std::vector<int> maximal_matching(const Graph &graph)
{
    std::vector<bool> used(static_cast<std::size_t>(graph.vertex_count()) + 1, false);
    std::vector<int> ids;
    for (int id = 0; id < graph.edge_count(); id++)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        if (!used[edge.from] && !used[edge.to])
        {
            used[edge.from] = used[edge.to] = true;
            ids.push_back(id);
        }
    }
    return ids;
}

struct Component
{
    std::vector<int> vertices;
    std::vector<int> edge_ids;
    std::vector<int> color; // Aligned with vertices, not indexed by original id.
    bool bipartite = true;
};

inline std::vector<Component> split_components(const Graph &graph)
{
    int n = graph.vertex_count();
    std::vector<int> color(static_cast<std::size_t>(n) + 1, -1);
    std::vector<int> component_of(static_cast<std::size_t>(n) + 1, -1);
    std::vector<Component> components;
    std::queue<int> q;
    for (int source = 1; source <= n; source++)
    {
        if (color[source] != -1)
        {
            continue;
        }
        int component = static_cast<int>(components.size());
        components.emplace_back();
        color[source] = 0;
        component_of[source] = component;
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
                    component_of[v] = component;
                    q.push(v);
                }
                else if (color[v] == color[u])
                {
                    components.back().bipartite = false;
                }
            }
        }
    }
    // Preserve original ordering for predictable local tie-breaking.
    for (int u = 1; u <= n; u++)
    {
        auto &component = components[component_of[u]];
        component.vertices.push_back(u);
        component.color.push_back(color[u]);
    }
    // Bucket edges once, rather than rescanning all edges per component.
    for (int id = 0; id < graph.edge_count(); id++)
    {
        int u = graph.get_edge(id).from;
        components[component_of[u]].edge_ids.push_back(id);
    }
    return components;
}

inline Graph component_graph(const Graph &graph, const Component &component,
                             std::vector<int> &local_of)
{
    int n = static_cast<int>(component.vertices.size());
    for (int i = 0; i < n; i++)
    {
        local_of[component.vertices[i]] = i + 1;
    }
    Graph local(n);
    for (int id : component.edge_ids)
    {
        const Graph::Edge &edge = graph.get_edge(id);
        local.add_edge(local_of[edge.from], local_of[edge.to], edge.weight);
    }
    return local;
}

inline std::vector<int> component_coloring(const Component &component)
{
    std::vector<int> color(1, -1);
    color.insert(color.end(), component.color.begin(), component.color.end());
    return color;
}

inline std::vector<int> bipartite_vertex_cover(const Graph &graph,
                                              const std::vector<int> &color)
{
    int n = graph.vertex_count();
    auto matching = BipartiteMatching::run(graph);
    std::vector<bool> reached(static_cast<std::size_t>(n) + 1, false);
    std::queue<int> q;
    for (int u = 1; u <= n; u++)
    {
        if (color[u] == 0 && matching.match[u] == -1)
        {
            reached[u] = true;
            q.push(u);
        }
    }
    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        for (int id : graph.get_adj(u))
        {
            int v = graph.next_vertex(u, id);
            if (matching.match[u] == v || reached[v])
            {
                continue;
            }
            reached[v] = true;
            int next = matching.match[v];
            if (next != -1 && !reached[next])
            {
                reached[next] = true;
                q.push(next);
            }
        }
    }
    // Konig's construction: (left outside Z) union (right inside Z).
    std::vector<int> cover;
    for (int u = 1; u <= n; u++)
    {
        if ((color[u] == 0 && !reached[u]) || (color[u] == 1 && reached[u]))
        {
            cover.push_back(u);
        }
    }
    return cover;
}

inline std::vector<std::vector<int>> unique_neighbors(const Graph &graph)
{
    std::vector<std::vector<int>> adj(static_cast<std::size_t>(graph.vertex_count()) + 1);
    for (const Graph::Edge &edge : graph.get_edges())
    {
        adj[edge.from].push_back(edge.to);
        adj[edge.to].push_back(edge.from);
    }
    for (auto &neighbors : adj)
    {
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
    }
    return adj;
}
}

#endif
