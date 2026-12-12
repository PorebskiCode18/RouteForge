
#include "simulation/TopologyDatabase.h"

using namespace std;

void TopologyDatabase::updateRouterLinks(
    int routerID,
    const vector<TopologyLink>& links
) {
    topology[routerID] = links;
}

const vector<TopologyLink>* TopologyDatabase::getRouterLinks(
    int routerID
) const {
    auto it = topology.find(routerID);

    if (it == topology.end()) {
        return nullptr;
    }

    return &it->second;
}

bool TopologyDatabase::hasRouter(int routerID) const {
    return topology.find(routerID) != topology.end();
}

void TopologyDatabase::clear() {
    topology.clear();
}

const unordered_map<int, vector<TopologyLink>>&
TopologyDatabase::getTopology() const {
    return topology;
}
