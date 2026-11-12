
#include "network/Router.h"
using namespace std;

Router::Router(int id, const string& name)
    : routerID(id),
      routerName(name) {}

int Router::getID() const {
    return routerID;
}

string Router::getName() const {
    return routerName;
}

void Router::addConnection(Link* link) {
    connections.push_back(link);
}

const vector<Link*>& Router::getConnections() const {
    return connections;
}

RoutingTable& Router::getRoutingTable() {
    return routingTable;
}
