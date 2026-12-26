#include "edmonds_karp.hpp"

#include <iostream>

int main()
{
    FlowNetwork network(4);
    network.add_edge(1, 2, 3);
    network.add_edge(1, 3, 2);
    network.add_edge(2, 3, 1);
    network.add_edge(2, 4, 2);
    network.add_edge(3, 4, 3);

    auto result = EdmondsKarp::run(network, 1, 4);
    std::cout << "Maximum flow: " << result.value << '\n';
    for (int id = 0; id < network.edge_count(); id++)
    {
        const auto &edge = network.get_edge(id);
        std::cout << edge.from << " -> " << edge.to << ": "
                  << result.flow[id] << '/' << edge.capacity << '\n';
    }
}
