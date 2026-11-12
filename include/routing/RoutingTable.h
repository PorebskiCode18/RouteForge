
#pragma once

#include <unordered_map>
#include <vector>

struct RouteEntry {
    int destinationID;
    int nextHopID;
    double totalCost;
    std::vector<int> path;
};

class RoutingTable {
private:
    std::unordered_map<int, RouteEntry> routes;

public:
    void addRoute(const RouteEntry& entry);

    void removeRoute(int destinationID);

    RouteEntry* getRoute(int destinationID);

    void clear();

    void printTable() const;
};
