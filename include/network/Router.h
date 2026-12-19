
#pragma once
#include <unordered_set>
#include <string>
#include <vector>
#include <queue>
#include <cstddef>
#include "network/Link.h"
#include "routing/RoutingTable.h"
#include "simulation/TopologyDatabase.h"
#include "network/Packet.h"
#include "routing/RoutingProtocol.h"
class SimulationEngine;

class Router {
private:
    int routerID;
    std::string routerName;

    std::vector<Link*> connections;

    SimulationEngine* simulationEngine = nullptr;

    struct InterfaceQueue {
        Link* link;

        std::queue<Packet> packets;

        size_t currentSizeBytes = 0;
        size_t maxCapacityBytes = 64 * 1024;

        size_t droppedPackets = 0;
    };
    std::vector<InterfaceQueue> interfaceQueues;
    RoutingTable routingTable;
    TopologyDatabase topologyDatabase;
    std::unordered_set<int> pendingHeartbeatRequests;
    RoutingProtocol routingProtocol;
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

    bool receivePacket(const Packet& packet, Link* incomingLink, bool verbose = true);
    void registerHeartbeatRequest(int packetID);
    void cancelHeartbeatRequest(int packetID);
    size_t getPendingHeartbeatCount() const;
    bool hasPendingHeartbeatRequest(int packetID) const;

    RoutingProtocol& getRoutingProtocol();
    const RoutingProtocol& getRoutingProtocol() const;

    void broadcastLSA(const LinkStateAdvertisement& lsa, bool verbose = true);

    bool sendMessage(
        int destinationID,
        const std::string& message,
        int maxHops = 64
    );
    bool enqueuePacket(Link* link, const Packet& packet);

    bool dequeuePacket(Link* link, Packet& packet);

    size_t getQueueSize(Link* link) const;

    size_t getQueuedBytes(Link* link) const;

    size_t getDroppedPacketCount(Link* link) const;

    size_t getQueueCapacity(Link* link) const;

    bool setQueueCapacity(Link* link, size_t capacityBytes);
    void setSimulationEngine(SimulationEngine* engine);
};
