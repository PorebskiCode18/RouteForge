
#include "routing/RoutingEngine.h"

#include <queue>
#include <limits>
#include <unordered_map>
#include <algorithm>

using namespace std;

void RoutingEngine::calculateShortestPaths(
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

        // Skip unreachable destinations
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

void RoutingEngine::updateRoutes(
    Router* source,
    Network& network
) {
    calculateShortestPaths(source, network);
}
void RoutingEngine::calculateAllRoutes(Network& network) {
    for (const auto& router : network.getRouters()) {
        calculateShortestPaths(router.get(), network);
    }
}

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
