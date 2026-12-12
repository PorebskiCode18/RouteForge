#include <iostream>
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

TopologyDatabase& Router::getTopologyDatabase() {
    return topologyDatabase;
}

const TopologyDatabase& Router::getTopologyDatabase() const {
    return topologyDatabase;
}
void Router::initializeLocalTopology() {
    vector<TopologyLink> localLinks;

    for (Link* link : connections) {
        if (link == nullptr) {
            continue;
        }

        Router* neighbor = link->getOtherRouter(this);

        if (neighbor == nullptr) {
            continue;
        }

        TopologyLink topologyLink {
            link->getID(),
            neighbor->getID(),
            link->calculateCost(),
            link->isAvailable()
        };

        localLinks.push_back(topologyLink);
    }

    topologyDatabase.clear();

    topologyDatabase.updateRouterLinks(
        routerID,
        localLinks
    );
}
bool Router::receivePacket(const Packet& packet) {
    if (packet.destinationID != routerID) {
        return false;
    }

    if (packet.type == PacketType::HEARTBEAT_REQUEST) {
        cout << routerName
             << " received heartbeat request #"
             << packet.packetID << ".\n";

        Packet response(
            routerID,
            packet.sourceID,
            PacketType::HEARTBEAT_RESPONSE
        );

        for (Link* link : connections) {
            if (link == nullptr) {
                continue;
            }

            if (link->getOtherRouter(this)->getID() == packet.sourceID) {
                return link->transmitPacket(this, response);
            }
        }

        return false;
    }

    return true;
}
