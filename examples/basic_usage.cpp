#include "graph_algorithms.hpp"

#include <iostream>

int main()
{
    Graph graph(4);
    graph.add_edge(1, 2, 4);
    graph.add_edge(2, 3, 1);
    graph.add_edge(1, 3, 10);
    graph.add_edge(3, 4, 2);

    auto shortest = Dijkstra::run(graph, 1);
    std::cout << "Distance 1 -> 4: " << shortest.dist[4] << '\n';
    std::cout << "Path:";
    for (int u : shortest.path_to(4))
    {
        std::cout << ' ' << u;
    }
    std::cout << '\n';

    auto tree = Kruskal::run(graph);
    std::cout << "Minimum spanning tree weight: " << tree.total_weight << '\n';
    std::cout << "Planar: " << std::boolalpha << Planarity::run(graph) << '\n';
}
