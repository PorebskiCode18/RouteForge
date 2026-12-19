
#include "routing/RoutingEngine.h"
#include <iostream>
#include <queue>
#include <limits>
#include <unordered_map>
#include <algorithm>

using namespace std;

//does not make use of the topology table to determine the shortest path,
// instead it uses Dijkstra's algorithm to calculate the shortest path
// from the source router to all other routers in the network. 
// It then updates the routing table of the source router with the
// calculated routes.

//Regular implementation of Dijkstra's algorithm from example.
void RoutingEngine::calculateStaticShortestPaths(
    Router* source,
    Network& network
) {
    if (source == nullptr) {
        return;
    }

    const double INF = numeric_limits<double>::infinity();

    unordered_map<int, double> distances;
    unordered_map<int, int> previous;
    unordered_map<int, Router*> routerLookup;

    // Initialize all routers
    for (const auto& router : network.getRouters()) {
        int id = router->getID();

        distances[id] = INF;
        previous[id] = -1;
        routerLookup[id] = router.get();
    }

    // Priority queue stores {distance, routerID}
    using State = pair<double, int>;

    priority_queue<
        State,
        vector<State>,
        greater<State>
    > pq;

    distances[source->getID()] = 0;

    pq.push({0, source->getID()});

    // Dijkstra's algorithm
    while (!pq.empty()) {
        double currentDistance = pq.top().first;
        int currentID = pq.top().second;

        pq.pop();

        // Ignore outdated queue entries
        if (currentDistance > distances[currentID]) {
            continue;
        }

        Router* currentRouter = routerLookup[currentID];

        // Examine connected links
        for (Link* link : currentRouter->getConnections()) {

            // Ignore broken links
            if (!link->isAvailable()) {
                continue;
            }

            Router* neighbor =
                link->getOtherRouter(currentRouter);

            if (neighbor == nullptr) {
                continue;
            }

            int neighborID = neighbor->getID();

            double newDistance =
                currentDistance + link->calculateCost();

            // Relaxation
            if (newDistance < distances[neighborID]) {
                distances[neighborID] = newDistance;

                previous[neighborID] = currentID;

                pq.push({newDistance, neighborID});
            }
        }
    }

    // Clear previous routing information
    source->getRoutingTable().clear();

    // Generate routing table
    for (const auto& router : network.getRouters()) {
        int destinationID = router->getID();

        if (destinationID == source->getID()) {
            continue;
        }

        if (distances[destinationID] == INF) {
            continue;
        }

        // Reconstruct shortest path
        vector<int> path;

        int current = destinationID;

        while (current != -1) {
            path.push_back(current);
            current = previous[current];
        }

        reverse(path.begin(), path.end());

        // First router after source is the next hop
        int nextHopID = path[1];

        RouteEntry entry {
            destinationID,
            nextHopID,
            distances[destinationID],
            path
        };

        source->getRoutingTable().addRoute(entry);
    }
}

// This function calculates the shortest paths from the source router to
// all other routers in the network using the local topology database of
// the source router.
void RoutingEngine::calculateDynamicShortestPaths(
    Router* source,
    Network& network
) {
    if (source == nullptr) {
        return;
    }

    const double INF = numeric_limits<double>::infinity();

    // Each router calculates routes using its own topology database.
    const auto& topology =
        source->getTopologyDatabase().getTopology();

    if (topology.empty()) {
        return;
    }

    unordered_map<int, double> distances;
    unordered_map<int, int> previous;

    // Build the list of routers known to the network.
    for (const auto& router : network.getRouters()) {
        int id = router->getID();

        distances[id] = INF;
        previous[id] = -1;
    }

    // Build an adjacency list from the local topology database.
    unordered_map<int, vector<pair<int, double>>> adjacency;

    for (const auto& [advertisingRouterID, links] : topology) {

        for (const TopologyLink& link : links) {

            // Ignore links advertised as inactive.
            if (!link.active) {
                continue;
            }

            // Find the neighbor's advertisement.
            auto neighborIt = topology.find(link.neighborID);

            if (neighborIt == topology.end()) {
                continue;
            }

            // Require the neighbor to also advertise this link as active.
            bool reciprocalActive = false;

            for (const TopologyLink& reciprocalLink : neighborIt->second) {

                if (reciprocalLink.linkID == link.linkID &&
                    reciprocalLink.neighborID == advertisingRouterID) {

                    reciprocalActive = reciprocalLink.active;
                    break;
                }
            }

            if (!reciprocalActive) {
                continue;
            }

            adjacency[advertisingRouterID].push_back({
                link.neighborID,
                link.cost
            });
        }
    }

    // Priority queue stores {distance, routerID}.
    using State = pair<double, int>;

    priority_queue<
        State,
        vector<State>,
        greater<State>
    > pq;

    distances[source->getID()] = 0;
    pq.push({0, source->getID()});

    // Dijkstra's algorithm.
    while (!pq.empty()) {

        double currentDistance = pq.top().first;
        int currentID = pq.top().second;

        pq.pop();

        // Ignore outdated queue entries.
        if (currentDistance > distances[currentID]) {
            continue;
        }

        // Examine the links in this router's local topology database.
        for (const auto& [neighborID, cost] : adjacency[currentID]) {

            if (distances.find(neighborID) == distances.end()) {
                continue;
            }

            double newDistance = currentDistance + cost;

            if (newDistance < distances[neighborID]) {

                distances[neighborID] = newDistance;
                previous[neighborID] = currentID;

                pq.push({newDistance, neighborID});
            }
        }
    }

    // Clear previous routing information.
    source->getRoutingTable().clear();

    // Generate the source router's routing table.
    for (const auto& router : network.getRouters()) {

        int destinationID = router->getID();

        if (destinationID == source->getID()) {
            continue;
        }

        if (distances[destinationID] == INF) {
            continue;
        }

        // Reconstruct the shortest path.
        vector<int> path;

        int current = destinationID;

        while (current != -1) {
            path.push_back(current);
            current = previous[current];
        }

        reverse(path.begin(), path.end());

        // Make sure the path is valid.
        if (path.size() < 2 ||
            path.front() != source->getID()) {
            continue;
        }

        // First router after source is the next hop.
        int nextHopID = path[1];

        RouteEntry entry {
            destinationID,
            nextHopID,
            distances[destinationID],
            path
        };

        source->getRoutingTable().addRoute(entry);
    }
}


void RoutingEngine::updateRoutes(
    Router* source,
    Network& network
) {
    calculateStaticShortestPaths(source, network);
}
void RoutingEngine::calculateAllRoutes(Network& network) {
    for (const auto& router : network.getRouters()) {
        calculateStaticShortestPaths(router.get(), network);
    }
}

void RoutingEngine::calculateAllDynamicRoutes(Network& network) {
    for (const auto& router : network.getRouters()) {
        calculateDynamicShortestPaths(router.get(), network);
    }
}
//uses routing table to get the shortest path between two routers
vector<Router*> RoutingEngine::getShortestPath(
    Router* source,
    Router* destination,
    Network& network
) {
    if (source == nullptr || destination == nullptr) {
        return {};
    }

    updateRoutes(source, network);

    RouteEntry* route =
        source->getRoutingTable().getRoute(
            destination->getID()
        );

    if (route == nullptr) {
        return {};
    }

    vector<Router*> path;

    for (int routerID : route->path) {
        Router* router = network.getRouter(routerID);

        if (router != nullptr) {
            path.push_back(router);
        }
    }

    return path;
}
