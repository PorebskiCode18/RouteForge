
#include "routing/RoutingTable.h"

#include <iostream>
#include <iomanip>
using namespace std;

void RoutingTable::addRoute(const RouteEntry& entry) {
    routes[entry.destinationID] = entry;
}

void RoutingTable::removeRoute(int destinationID) {
    routes.erase(destinationID);
}

RouteEntry* RoutingTable::getRoute(int destinationID) {
    auto it = routes.find(destinationID);

    if (it == routes.end()) {
        return nullptr;
    }

    return &it->second;
}

void RoutingTable::clear() {
    routes.clear();
}

void RoutingTable::printTable() const {
    cout << left
              << setw(15) << "Destination"
              << setw(15) << "Next Hop"
              << setw(15) << "Cost"
              << "Path\n";

    for (const auto& [destination, route] : routes) {
        cout << setw(15) << destination
                  << setw(15) << route.nextHopID
                  << setw(15) << route.totalCost;

        for (size_t i = 0; i < route.path.size(); i++) {
            cout << "R" << route.path[i];

            if (i != route.path.size() - 1) {
                cout << " -> ";
            }
        }

        cout << '\n';
    }
}
