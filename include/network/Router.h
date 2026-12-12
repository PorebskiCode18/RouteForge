
#pragma once

#include <string>
#include <vector>
#include "network/Link.h"
#include "routing/RoutingTable.h"
#include "simulation/TopologyDatabase.h"
#include "network/Packet.h"

class Router {
private:
    int routerID;
    std::string routerName;

    std::vector<Link*> connections;

    RoutingTable routingTable;
    TopologyDatabase topologyDatabase;
public:
    Router(int id, const std::string& name);

    int getID() const;

    std::string getName() const;

    void addConnection(Link* link);

    const std::vector<Link*>& getConnections() const;

    RoutingTable& getRoutingTable();

    TopologyDatabase& getTopologyDatabase();
    const TopologyDatabase& getTopologyDatabase() const;
    void initializeLocalTopology();

    bool receivePacket(const Packet& packet);
};
