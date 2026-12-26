#ifndef PLANARITY_HPP
#define PLANARITY_HPP

#include "graph.hpp"
#include "biconnected_components.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Exact planarity testing by block decomposition and DMP path insertion. */
class Planarity
{
public:
    /**
     * @brief Return whether the undirected graph has a crossing-free embedding.
     * Supports disconnected graphs, isolated vertices, parallel edges and loops.
     * Parallel edges are merged and loops ignored; weights are ignored.
     * Returns true for an empty graph. Does not return an embedding or drawing.
     * @throws std::invalid_argument If the graph is directed.
     * @note Does not modify the graph; callers must not modify it during the run.
     * This implementation rebuilds fragments and admissible faces after each ear.
     * Conservative time: O(n + m*log(m+1) + sum_i(m_i^3*log(n_i+1))),
     * where n_i,m_i describe the simple biconnected blocks. Space: O(n+m).
     */
    static bool run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Planarity requires an undirected graph");
        }
        std::vector<std::pair<int, int>> edges;
        for (const Graph::Edge &edge : graph.get_edges())
        {
            if (edge.from != edge.to)
            {
                edges.push_back(std::minmax(edge.from, edge.to));
            }
        }
        std::sort(edges.begin(), edges.end());
        edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
        Graph simple(graph.vertex_count());
        for (const auto &edge : edges)
        {
            simple.add_edge(edge.first, edge.second);
        }
        auto blocks = BiconnectedComponents::run(simple);
        int n = simple.vertex_count();
        std::vector<std::vector<int>> membership(static_cast<std::size_t>(n) + 1);
        for (int b = 0; b < static_cast<int>(blocks.size()); b++)
        {
            for (int u : blocks[b])
            {
                membership[u].push_back(b);
            }
        }
        std::vector<int> depth(static_cast<std::size_t>(n) + 1, -1);
        std::vector<int> parent_block(static_cast<std::size_t>(n) + 1, -1);
        std::vector<bool> visited(blocks.size(), false);
        for (int root = 1; root <= n; root++)
        {
            if (depth[root] != -1)
            {
                continue;
            }
            std::vector<int> queue{root};
            depth[root] = 0;
            for (std::size_t head = 0; head < queue.size(); head++)
            {
                int u = queue[head];
                for (int b : membership[u])
                {
                    if (visited[b])
                    {
                        continue;
                    }
                    visited[b] = true;
                    for (int v : blocks[b])
                    {
                        if (depth[v] == -1)
                        {
                            depth[v] = depth[u] + 1;
                            parent_block[v] = b;
                            queue.push_back(v);
                        }
                    }
                }
            }
        }
        std::vector<std::vector<int>> block_edges(blocks.size());
        for (int id = 0; id < simple.edge_count(); id++)
        {
            const auto &edge = simple.get_edge(id);
            // The deeper endpoint's parent in the block-cut forest is the shared block.
            int u = depth[edge.from] >= depth[edge.to] ? edge.from : edge.to;
            block_edges[parent_block[u]].push_back(id);
        }
        std::vector<int> local_of(static_cast<std::size_t>(n) + 1, 0);
        for (std::size_t b = 0; b < blocks.size(); b++)
        {
            if (blocks[b].size() <= 4)
            {
                continue;
            }
            if (static_cast<long long>(block_edges[b].size()) >
                3LL * static_cast<long long>(blocks[b].size()) - 6)
            {
                return false;
            }
            Graph local(static_cast<int>(blocks[b].size()));
            for (int i = 0; i < static_cast<int>(blocks[b].size()); i++)
            {
                local_of[blocks[b][i]] = i + 1;
            }
            for (int id : block_edges[b])
            {
                const auto &edge = simple.get_edge(id);
                local.add_edge(local_of[edge.from], local_of[edge.to]);
            }
            Solver solver(local);
            if (!solver.run())
            {
                return false;
            }
        }
        return true;
    }

private:
    struct Fragment
    {
        std::vector<int> edges;
        std::vector<int> contacts;
    };

    class Solver
    {
    public:
        explicit Solver(const Graph &graph)
            : graph(graph), embedded_vertex(static_cast<std::size_t>(graph.vertex_count()) + 1, false),
              embedded_edge(graph.edge_count(), false)
        {
        }

        bool run()
        {
            initialize_cycle();
            while (embedded_count < graph.edge_count())
            {
                auto fragments = find_fragments();
                std::vector<std::vector<int>> incident(embedded_vertex.size());
                auto sorted_faces = faces;
                for (int f = 0; f < static_cast<int>(faces.size()); f++)
                {
                    std::sort(sorted_faces[f].begin(), sorted_faces[f].end());
                    for (int u : faces[f])
                    {
                        incident[u].push_back(f);
                    }
                }
                int chosen = -1;
                int chosen_face = -1;
                std::size_t best = std::numeric_limits<std::size_t>::max();
                for (int i = 0; i < static_cast<int>(fragments.size()); i++)
                {
                    const auto &contacts = fragments[i].contacts;
                    int anchor = contacts.front();
                    for (int u : contacts)
                    {
                        if (incident[u].size() < incident[anchor].size())
                        {
                            anchor = u;
                        }
                    }
                    std::size_t count = 0;
                    int first_face = -1;
                    for (int f : incident[anchor])
                    {
                        bool valid = true;
                        for (int u : contacts)
                        {
                            if (!std::binary_search(sorted_faces[f].begin(), sorted_faces[f].end(), u))
                            {
                                valid = false;
                                break;
                            }
                        }
                        if (valid)
                        {
                            if (count == 0)
                            {
                                first_face = f;
                            }
                            count++;
                        }
                    }
                    if (count == 0)
                    {
                        return false;
                    }
                    // Forced fragments must precede fragments that can use several faces.
                    if (count < best)
                    {
                        best = count;
                        chosen = i;
                        chosen_face = first_face;
                    }
                }
                if (chosen == -1)
                {
                    throw std::logic_error("Unembedded edges have no fragment");
                }
                insert_path(fragments[chosen], chosen_face);
            }
            return true;
        }

    private:
        const Graph &graph;
        std::vector<bool> embedded_vertex;
        std::vector<bool> embedded_edge;
        std::vector<std::vector<int>> faces;
        int embedded_count = 0;

        void initialize_cycle()
        {
            std::vector<int> depth(embedded_vertex.size(), -1);
            std::vector<int> parent_edge(embedded_vertex.size(), -1);
            std::vector<std::size_t> pos(embedded_vertex.size(), 0);
            std::vector<int> calls{1};
            depth[1] = 0;
            while (!calls.empty())
            {
                int u = calls.back();
                if (pos[u] == graph.get_adj(u).size())
                {
                    calls.pop_back();
                    continue;
                }
                int id = graph.get_adj(u)[pos[u]++];
                if (id == parent_edge[u])
                {
                    continue;
                }
                int v = graph.next_vertex(u, id);
                if (depth[v] == -1)
                {
                    depth[v] = depth[u] + 1;
                    parent_edge[v] = id;
                    calls.push_back(v);
                }
                else if (depth[v] < depth[u])
                {
                    std::vector<int> cycle;
                    int x = u;
                    embedded_edge[id] = true;
                    embedded_count++;
                    while (x != v)
                    {
                        cycle.push_back(x);
                        int tree_edge = parent_edge[x];
                        embedded_edge[tree_edge] = true;
                        embedded_count++;
                        x = graph.next_vertex(x, tree_edge);
                    }
                    cycle.push_back(v);
                    for (int w : cycle)
                    {
                        embedded_vertex[w] = true;
                    }
                    faces.push_back(cycle);
                    std::reverse(cycle.begin(), cycle.end());
                    faces.push_back(std::move(cycle));
                    return;
                }
            }
            throw std::logic_error("A nontrivial biconnected block has no cycle");
        }

        std::vector<Fragment> find_fragments() const
        {
            std::vector<Fragment> fragments;
            std::vector<bool> visited(embedded_vertex.size(), false);
            std::vector<bool> used_edge(embedded_edge.size(), false);
            std::vector<int> contact_stamp(embedded_vertex.size(), -1);
            for (int root = 1; root <= graph.vertex_count(); root++)
            {
                if (embedded_vertex[root] || visited[root])
                {
                    continue;
                }
                int stamp = static_cast<int>(fragments.size());
                Fragment fragment;
                std::vector<int> queue{root};
                visited[root] = true;
                for (std::size_t head = 0; head < queue.size(); head++)
                {
                    int u = queue[head];
                    for (int id : graph.get_adj(u))
                    {
                        if (!used_edge[id])
                        {
                            used_edge[id] = true;
                            fragment.edges.push_back(id);
                        }
                        int v = graph.next_vertex(u, id);
                        if (embedded_vertex[v])
                        {
                            if (contact_stamp[v] != stamp)
                            {
                                contact_stamp[v] = stamp;
                                fragment.contacts.push_back(v);
                            }
                        }
                        else if (!visited[v])
                        {
                            visited[v] = true;
                            queue.push_back(v);
                        }
                    }
                }
                if (fragment.contacts.size() < 2)
                {
                    throw std::logic_error("A block fragment has fewer than two contacts");
                }
                fragments.push_back(std::move(fragment));
            }
            for (int id = 0; id < graph.edge_count(); id++)
            {
                const auto &edge = graph.get_edge(id);
                if (!embedded_edge[id] && embedded_vertex[edge.from] && embedded_vertex[edge.to])
                {
                    fragments.push_back({{id}, {edge.from, edge.to}});
                }
            }
            return fragments;
        }

        void insert_path(const Fragment &fragment, int face_id)
        {
            std::vector<bool> allowed(embedded_edge.size(), false);
            for (int id : fragment.edges)
            {
                allowed[id] = true;
            }
            int start = fragment.contacts.front();
            std::vector<int> pre(embedded_vertex.size(), -1);
            std::vector<int> queue{start};
            pre[start] = -2;
            int finish = -1;
            for (std::size_t head = 0; head < queue.size() && finish == -1; head++)
            {
                int u = queue[head];
                for (int id : graph.get_adj(u))
                {
                    int v = graph.next_vertex(u, id);
                    if (!allowed[id] || pre[v] != -1)
                    {
                        continue;
                    }
                    pre[v] = id;
                    if (embedded_vertex[v])
                    {
                        finish = v;
                        break;
                    }
                    queue.push_back(v);
                }
            }
            if (finish == -1)
            {
                throw std::logic_error("A fragment has no contact-to-contact path");
            }
            std::vector<int> path{finish};
            for (int u = finish; u != start; )
            {
                int id = pre[u];
                embedded_edge[id] = true;
                embedded_count++;
                u = graph.next_vertex(u, id);
                path.push_back(u);
            }
            std::reverse(path.begin(), path.end());
            for (int u : path)
            {
                embedded_vertex[u] = true;
            }
            const auto &boundary = faces[face_id];
            std::size_t a = std::find(boundary.begin(), boundary.end(), start) - boundary.begin();
            std::size_t b = std::find(boundary.begin(), boundary.end(), finish) - boundary.begin();
            std::vector<int> first, second;
            for (std::size_t i = a; ; i = (i + 1) % boundary.size())
            {
                first.push_back(boundary[i]);
                if (i == b)
                {
                    break;
                }
            }
            for (int i = static_cast<int>(path.size()) - 2; i >= 1; i--)
            {
                first.push_back(path[i]);
            }
            for (std::size_t i = b; ; i = (i + 1) % boundary.size())
            {
                second.push_back(boundary[i]);
                if (i == a)
                {
                    break;
                }
            }
            for (std::size_t i = 1; i + 1 < path.size(); i++)
            {
                second.push_back(path[i]);
            }
            faces[face_id] = std::move(first);
            faces.push_back(std::move(second));
        }
    };
};

#endif
