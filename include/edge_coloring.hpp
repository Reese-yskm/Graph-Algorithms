#ifndef EDGE_COLORING_HPP
#define EDGE_COLORING_HPP

#include "graph.hpp"
#include "bipartite.hpp"
#include "bipartite_edge_coloring.hpp"
#include "edge_coloring_result.hpp"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Automatic edge coloring: optimal for bipartite inputs, Vizing-bounded otherwise. */
class EdgeColoring
{
public:
    /**
     * @brief Return a proper coloring in original edge order with contiguous colors from 1.
     * Bipartite graphs use exactly Delta colors and may have parallel edges.
     * Other inputs must be simple graphs and use at most Delta+1 colors; this
     * branch does not guarantee minimum color count. Weights are ignored.
     * @throws std::invalid_argument If directed, containing loops, or nonbipartite with parallel edges.
     * @note Does not modify the graph; callers must not modify it during the run.
     *       Results own their data. Empty graphs return no colors.
     * Bipartite inputs use BipartiteEdgeColoring and its complexity bounds.
     * Otherwise time is O(n + m*log(m+1) + n*m*log(Delta+2)); space is O(n+m).
     */
    static EdgeColoringResult run(const Graph &graph)
    {
        if (graph.is_directed())
        {
            throw std::invalid_argument("Edge coloring requires an undirected graph");
        }
        if (Bipartite::run(graph))
        {
            return BipartiteEdgeColoring::run(graph);
        }
        std::set<std::pair<int, int>> endpoints;
        int delta = 0;
        for (const Graph::Edge &edge : graph.get_edges())
        {
            if (edge.from == edge.to || !endpoints.insert(std::minmax(edge.from, edge.to)).second)
            {
                throw std::invalid_argument("Nonbipartite edge coloring requires a simple graph");
            }
        }
        for (int u = 1; u <= graph.vertex_count(); u++)
        {
            delta = std::max(delta, static_cast<int>(graph.get_adj(u).size()));
        }
        Solver solver(graph, delta + 1);
        return solver.solve();
    }

private:
    // Sparse color ownership plus free intervals avoids O(n*Delta) storage.
    class Palette
    {
    public:
        Palette(int n, int limit)
            : owners(static_cast<std::size_t>(n) + 1),
              available(static_cast<std::size_t>(n) + 1)
        {
            for (int u = 1; u <= n; u++)
            {
                available[u].emplace(1, limit);
            }
        }

        int owner(int u, int color) const
        {
            auto it = owners[u].find(color);
            return it == owners[u].end() ? -1 : it->second;
        }

        int missing(int u) const
        {
            if (available[u].empty())
            {
                throw std::logic_error("No free color at a fan vertex");
            }
            return available[u].begin()->first;
        }

        void take(int u, int color, int id)
        {
            auto next = available[u].upper_bound(color);
            if (next == available[u].begin())
            {
                throw std::logic_error("Attempt to reuse an incident color");
            }
            auto interval = std::prev(next);
            int left = interval->first;
            int right = interval->second;
            if (color > right)
            {
                throw std::logic_error("Attempt to reuse an incident color");
            }
            available[u].erase(interval);
            if (left < color)
            {
                available[u].emplace(left, color - 1);
            }
            if (color < right)
            {
                available[u].emplace(color + 1, right);
            }
            owners[u].emplace(color, id);
        }

        void release(int u, int color)
        {
            if (owners[u].erase(color) != 1)
            {
                throw std::logic_error("Attempt to release an unused color");
            }
            int left = color;
            int right = color;
            auto next = available[u].lower_bound(color);
            if (next != available[u].begin())
            {
                auto previous = std::prev(next);
                if (previous->second == color - 1)
                {
                    left = previous->first;
                    available[u].erase(previous);
                }
            }
            if (next != available[u].end() && next->first - 1 == color)
            {
                right = next->second;
                available[u].erase(next);
            }
            available[u].emplace(left, right);
        }

    private:
        std::vector<std::map<int, int>> owners;
        std::vector<std::map<int, int>> available;
    };

    class Solver
    {
    public:
        Solver(const Graph &graph, int limit)
            : graph(graph), limit(limit), palette(graph.vertex_count(), limit),
              mark(static_cast<std::size_t>(graph.vertex_count()) + 1, 0)
        {
            res.color.assign(graph.edge_count(), 0);
        }

        EdgeColoringResult solve()
        {
            for (int id = 0; id < graph.edge_count(); id++)
            {
                color_edge(id);
            }
            std::vector<bool> used(static_cast<std::size_t>(limit) + 1, false);
            for (int color : res.color)
            {
                used[color] = true;
            }
            std::vector<int> remap(used.size(), 0);
            for (int color = 1; color <= limit; color++)
            {
                if (used[color])
                {
                    remap[color] = ++res.color_count;
                }
            }
            for (int &color : res.color)
            {
                color = remap[color];
            }
            return res;
        }

    private:
        const Graph &graph;
        int limit;
        Palette palette;
        std::vector<int> mark;
        EdgeColoringResult res;

        void clear(int id)
        {
            int color = res.color[id];
            if (color == 0)
            {
                return;
            }
            const Graph::Edge &edge = graph.get_edge(id);
            palette.release(edge.from, color);
            palette.release(edge.to, color);
            res.color[id] = 0;
        }

        void paint(int id, int color)
        {
            if (color == 0 || res.color[id] != 0)
            {
                throw std::logic_error("Invalid fan recoloring operation");
            }
            const Graph::Edge &edge = graph.get_edge(id);
            palette.take(edge.from, color, id);
            palette.take(edge.to, color, id);
            res.color[id] = color;
        }

        void invert_path(int source, int first, int second)
        {
            std::vector<std::pair<int, int>> path;
            int u = source;
            int wanted = second;
            while (true)
            {
                int id = palette.owner(u, wanted);
                if (id == -1)
                {
                    break;
                }
                path.push_back({id, wanted});
                u = graph.next_vertex(u, id);
                wanted = wanted == first ? second : first;
            }
            // Apply the swap simultaneously, not through conflicting temporary colors.
            for (const auto &entry : path)
            {
                clear(entry.first);
            }
            for (const auto &entry : path)
            {
                paint(entry.first, entry.second == first ? second : first);
            }
        }

        void rotate(const std::vector<int> &fan, int last, int color)
        {
            std::vector<int> previous;
            for (int i = 0; i <= last; i++)
            {
                previous.push_back(res.color[fan[i]]);
                clear(fan[i]);
            }
            for (int i = 0; i < last; i++)
            {
                paint(fan[i], previous[i + 1]);
            }
            paint(fan[last], color);
        }

        void color_edge(int id)
        {
            const Graph::Edge &edge = graph.get_edge(id);
            int center = edge.from;
            int stamp = id + 1;
            std::vector<int> vertices{edge.to};
            std::vector<int> fan{id};
            mark[edge.to] = stamp;
            int last_color;
            while (true)
            {
                last_color = palette.missing(vertices.back());
                int next_edge = palette.owner(center, last_color);
                if (next_edge == -1)
                {
                    rotate(fan, static_cast<int>(fan.size()) - 1, last_color);
                    return;
                }
                int next = graph.next_vertex(center, next_edge);
                if (mark[next] == stamp)
                {
                    break;
                }
                mark[next] = stamp;
                vertices.push_back(next);
                fan.push_back(next_edge);
            }

            int first_color = palette.missing(center);
            invert_path(center, first_color, last_color);
            // A free last_color now exists at the center and at a valid fan prefix end.
            for (int i = 0; i < static_cast<int>(vertices.size()); i++)
            {
                if (palette.owner(vertices[i], last_color) == -1)
                {
                    rotate(fan, i, last_color);
                    return;
                }
            }
            throw std::logic_error("No valid fan prefix after path inversion");
        }
    };
};

#endif
