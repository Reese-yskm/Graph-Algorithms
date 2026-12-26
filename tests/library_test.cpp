#include "graph_algorithms.hpp"
#include "graph_algorithms.hpp"

#include <cassert>
#include <iostream>

int library_peer_vertex_count();

int main()
{
    assert(library_peer_vertex_count() == 5);
    Graph triangle(3);
    triangle.add_edge(1, 2, 2);
    triangle.add_edge(2, 3, 3);
    triangle.add_edge(3, 1, 4);
    assert(BFS::run(triangle, 1).dist[3] == 1);
    assert(DFS::run(triangle, 1).visited[3]);
    assert(ArticulationPoints::run(triangle).empty());
    assert(BiconnectedComponents::run(triangle).size() == 1);
    assert(!Bipartite::run(triangle));
    assert(EulerTrail::run(triangle).size() == 4);
    assert(GeneralMatching::run(triangle).size == 1);
    assert(Dijkstra::run(triangle, 1).dist[3] == 4);
    assert(BellmanFord::run(triangle, 1).dist[3] == 4);
    assert(Floyd::run(triangle).dist[1][3] == 4);
    assert(Johnson::run(triangle).dist[1][3] == 4);
    assert(Prim::run(triangle).total_weight == 5);
    assert(Kruskal::run(triangle).total_weight == 5);
    assert(ChinesePostman::run(triangle).total_weight == 9);
    auto directed = StrongOrientation::run(triangle);
    assert(StronglyConnectedComponents::run(directed).components.size() == 1);
    assert(EdgeIndependentSet::run(triangle).edge_ids.size() == 1);
    assert(EdgeCover::run(triangle).edge_ids.size() == 2);
    assert(EdgeDominatingSet::run(triangle).edge_ids.size() == 1);
    assert(VertexIndependentSet::run(triangle).vertices.size() == 1);
    assert(VertexCover::run(triangle).vertices.size() == 2);
    assert(VertexDominatingSet::run(triangle).vertices.size() == 1);
    assert(EdgeColoring::run(triangle).color_count == 3);
    assert(VertexColoring::run(triangle).color_count == 3);
    assert(Planarity::run(triangle));

    Graph path(4);
    path.add_edge(1, 2);
    path.add_edge(2, 3);
    path.add_edge(3, 4);
    assert(BipartiteMatching::run(path).size == 2);
    assert(BipartiteEdgeColoring::run(path).color_count == 2);
    assert(MinimumWeightPerfectMatching::run(path).total_weight == 2);
    FlowNetwork network(2);
    network.add_edge(1, 2, 7);
    assert(EdmondsKarp::run(network, 1, 2).value == 7);
    DisjointSet sets(4);
    assert(sets.unite(1, 2));
    assert(sets.connected(1, 2));
    std::cout << "All library integration and multi-translation-unit tests passed.\n";
}
