
#pragma once

#include "network/Network.h"

#include <vector>

class RoutingEngine {
public:
    void calculateShortestPaths(
        Router* source,
        Network& network
    );

    void updateRoutes(
        Router* source,
        Network& network
    );

    void calculateAllRoutes(Network& network);

    std::vector<Router*> getShortestPath(
        Router* source,
        Router* destination,
        Network& network
    );
    
};
