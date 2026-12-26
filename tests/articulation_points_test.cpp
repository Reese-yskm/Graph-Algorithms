#include "articulation_points.hpp"
#include "bfs.hpp"
#include "dfs.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

int component_count(const Graph &graph, int removed)
{
    std::vector<bool> visited(graph.vertex_count() + 1, false);
    int count = 0;
    for (int source = 1; source <= graph.vertex_count(); source++)
    {
        if (source == removed || visited[source])
        {
            continue;
        }
        count++;
        std::vector<int> st{source};
        visited[source] = true;
        while (!st.empty())
        {
            int u = st.back();
            st.pop_back();
            for (int id : graph.get_adj(u))
            {
                int v = graph.next_vertex(u, id);
                if (v != removed && !visited[v])
                {
                    visited[v] = true;
                    st.push_back(v);
                }
            }
        }
    }
    return count;
}

std::vector<int> brute_force(const Graph &graph)
{
    int before = component_count(graph, -1);
    std::vector<int> res;
    for (int u = 1; u <= graph.vertex_count(); u++)
    {
        if (component_count(graph, u) > before)
        {
            res.push_back(u);
        }
    }
    return res;
}

int main()
{
    assert(ArticulationPoints::run(Graph(0)).empty());
    assert(ArticulationPoints::run(Graph(1)).empty());
    assert(ArticulationPoints::run(Graph(5)).empty());

    Graph singleton(1);
    singleton.add_edge(1, 1);
    assert(ArticulationPoints::run(singleton).empty());
    Graph pair(2);
    pair.add_edge(1, 2);
    pair.add_edge(1, 2);
    pair.add_edge(1, 1);
    pair.add_edge(2, 2);
    assert(ArticulationPoints::run(pair).empty());

    Graph chain(4);
    chain.add_edge(1, 2);
    chain.add_edge(2, 3);
    chain.add_edge(3, 4);
    assert((ArticulationPoints::run(chain) == std::vector<int>{2, 3}));

    Graph star(5);
    for (int v = 2; v <= 5; v++)
    {
        star.add_edge(1, v);
    }
    assert((ArticulationPoints::run(star) == std::vector<int>{1}));

    Graph graph(9);
    graph.add_edge(1, 2, -5);
    graph.add_edge(2, 3, 0);
    graph.add_edge(3, 1, 100);
    graph.add_edge(3, 4);
    graph.add_edge(4, 5);
    graph.add_edge(5, 3);
    graph.add_edge(3, 4);
    graph.add_edge(3, 3);
    graph.add_edge(6, 7);
    graph.add_edge(7, 8);
    assert((ArticulationPoints::run(graph) == std::vector<int>{3, 7}));
    BFSResult bfs = BFS::run(graph, 1);
    DFSResult dfs = DFS::run(graph, 6);
    assert(ArticulationPoints::run(graph) == brute_force(graph));
    assert(graph.edge_count() == 10 && graph.get_adj(9).empty());
    assert(BFS::run(graph, 1).dist == bfs.dist);
    assert(DFS::run(graph, 6).order == dfs.order);
    assert((ArticulationPoints::run(star) == std::vector<int>{1}));
    chain.add_edge(1, 4);
    assert(ArticulationPoints::run(chain).empty());

    for (int n : {0, 2})
    {
        Graph directed(n, true);
        if (n != 0)
        {
            directed.add_edge(1, 2);
        }
        bool thrown = false;
        try
        {
            ArticulationPoints::run(directed);
        }
        catch (const std::invalid_argument &)
        {
            thrown = true;
        }
        assert(thrown);
    }

    std::mt19937 rng(20261212);
    for (int test = 0; test < 2000; test++)
    {
        int n = 1 + rng() % 12;
        Graph random_graph(n);
        int m = rng() % 50;
        for (int i = 0; i < m; i++)
        {
            int u = 1 + rng() % n;
            int v = 1 + rng() % n;
            random_graph.add_edge(u, v, static_cast<int>(rng() % 21) - 10);
        }
        assert(ArticulationPoints::run(random_graph) == brute_force(random_graph));
    }

    Graph large(100000);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1);
    }
    std::vector<int> cuts = ArticulationPoints::run(large);
    assert(cuts.size() == 99998);
    for (std::size_t i = 0; i < cuts.size(); i++)
    {
        assert(cuts[i] == static_cast<int>(i) + 2);
    }

    std::cout << "All articulation-point tests passed.\n";
    return 0;
}
