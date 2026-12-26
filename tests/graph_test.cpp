#include "graph.hpp"

#include <cassert>
#include <iostream>
#include <type_traits>
#include <utility>

template <typename Exception, typename Function>
void expect_throw(Function function)
{
    bool thrown = false;
    try
    {
        function();
    }
    catch (const Exception &)
    {
        thrown = true;
    }
    assert(thrown);
}

int main()
{
    static_assert(std::is_same_v<decltype(std::declval<Graph &>().get_edge(0)),
                                 const Graph::Edge &>);
    static_assert(std::is_same_v<decltype(std::declval<Graph &>().get_adj(1)),
                                 const std::vector<int> &>);

    Graph graph(4);
    int first = graph.add_edge(1, 2);
    int parallel = graph.add_edge(1, 2, 7);
    int loop = graph.add_edge(2, 2, -3);
    assert(first == 0 && parallel == 1 && loop == 2);
    assert(graph.vertex_count() == 4 && graph.edge_count() == 3);
    assert(!graph.is_directed());
    assert(graph.get_edge(first).weight == 1);
    assert(graph.get_edge(parallel).weight == 7);
    assert(graph.get_edge(loop).weight == -3);
    assert((graph.get_adj(1) == std::vector<int>{first, parallel}));
    assert((graph.get_adj(2) == std::vector<int>{first, parallel, loop, loop}));
    assert(graph.get_adj(3).empty() && graph.get_adj(4).empty());
    assert(graph.next_vertex(1, first) == 2);
    assert(graph.next_vertex(2, first) == 1);
    assert(graph.next_vertex(2, loop) == 2);

    Graph directed(3, true);
    int arc = directed.add_edge(1, 2, 0);
    int self = directed.add_edge(2, 2);
    assert(directed.is_directed());
    assert((directed.get_adj(1) == std::vector<int>{arc}));
    assert((directed.get_adj(2) == std::vector<int>{self}));
    assert(directed.next_vertex(1, arc) == 2);
    assert(directed.next_vertex(2, self) == 2);

    Graph copy = graph;
    copy.add_edge(3, 4);
    assert(copy.edge_count() == 4 && graph.edge_count() == 3);
    assert(graph.get_adj(3).empty());
    const Graph &view = graph;
    assert(view.get_edges().size() == 3);

    expect_throw<std::invalid_argument>([] { Graph invalid(-1); });
    expect_throw<std::out_of_range>([&] { graph.add_edge(0, 1); });
    expect_throw<std::out_of_range>([&] { graph.add_edge(1, 5); });
    expect_throw<std::out_of_range>([&] { graph.get_adj(0); });
    expect_throw<std::out_of_range>([&] { graph.get_edge(-1); });
    expect_throw<std::out_of_range>([&] { graph.get_edge(3); });
    expect_throw<std::invalid_argument>([&] { graph.next_vertex(3, first); });
    expect_throw<std::invalid_argument>([&] { directed.next_vertex(2, arc); });
    assert(graph.edge_count() == 3);

    Graph empty(0);
    assert(empty.vertex_count() == 0 && empty.edge_count() == 0);
    expect_throw<std::out_of_range>([&] { empty.add_edge(1, 1); });

    Graph large(100000);
    for (int u = 1; u < large.vertex_count(); u++)
    {
        large.add_edge(u, u + 1, 10000000000LL);
    }
    assert(large.edge_count() == 99999);
    assert(large.next_vertex(100000, 99998) == 99999);
    assert(large.get_edge(99998).weight == 10000000000LL);

    std::cout << "All Graph tests passed.\n";
    return 0;
}
