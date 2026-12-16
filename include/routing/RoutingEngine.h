
#pragma once

#include "network/Network.h"

#include <vector>

class RoutingEngine {
public:
    void calculateStaticShortestPaths(
        Router* source,
        Network& network
    );
    void calculateDynamicShortestPaths(
        Router* source,
        Network& network
    );

    void updateRoutes(
        Router* source,
        Network& network
    );

    void calculateAllRoutes(Network& network);
    void calculateAllDynamicRoutes(Network& network);
    std::vector<Router*> getShortestPath(
        Router* source,
        Router* destination,
        Network& network
    );
    
};
