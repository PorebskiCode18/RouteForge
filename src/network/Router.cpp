#include <iostream>
#include "network/Router.h"
#include "simulation/SimulationEngine.h"
#include "visualization/VisualizationEvent.h"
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
    if (link == nullptr) {
        return;
    }

    connections.push_back(link);

    InterfaceQueue interfaceQueue;
    interfaceQueue.link = link;

    interfaceQueues.push_back(interfaceQueue);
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
//builds intial local topology database using it's directly connected links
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

bool Router::receivePacket(
    const Packet& packet,
    Link* incomingLink,
    bool verbose
) {
        // Handle data messages.
        if (packet.type == PacketType::DATA) {
                auto publishPacketOutcome = [&](VisualizationEventType type,
                                                const std::string& details) {
                    if (simulationEngine == nullptr) {
                        return;
                    }

                    // Processing visualization information to send
                    if (type == VisualizationEventType::PACKET_DELIVERED) {
                        simulationEngine->recordPacketDelivered(
                            packet,
                            simulationEngine->getCurrentTime()
                        );
                    }
                    else if (type == VisualizationEventType::PACKET_DROPPED) {
                        simulationEngine->recordPacketDropped(packet.loadID);
                    }

                    VisualizationEvent event;

                    event.type = type;
                    event.timestampMs = simulationEngine->getCurrentTime();
                    event.routerID = routerID;
                    event.sourceRouterID = packet.sourceID;
                    event.destinationRouterID = packet.destinationID;
                    event.linkID = incomingLink != nullptr
                        ? incomingLink->getID()
                        : -1;
                    event.packetID = packet.packetID;
                    event.loadID = packet.loadID;
                    event.details = details;

                    simulationEngine->getVisualizationEvents().publishEvent(event);
                };

            // Destination reached.
            if (packet.destinationID == routerID) {
                publishPacketOutcome(
                    VisualizationEventType::PACKET_DELIVERED,
                    "Packet successfully delivered"
                );
                if (verbose){
                    cout << "\n" << routerName
                        << " received message from R"
                        << packet.sourceID << ":\n";

                    cout << "\"" << packet.message << "\"\n";
                    cout << "Total hops: " << packet.hopCount << "\n";
                }
                return true;
            }

            // Check hop limit.
            if (packet.hopCount >= packet.maxHops) {
                publishPacketOutcome(
                    VisualizationEventType::PACKET_DROPPED,
                    "Maximum hop limit reached"
                );
                if (verbose) {
                    cout << routerName
                        << " dropped message: maximum hop limit reached.\n";
                }
                return false;
            }

            if (simulationEngine == nullptr) {
                if (verbose) {
                    cout << routerName
                        << " dropped message: simulation engine unavailable.\n";
                }
                return false;
            }

            // Find the route for data to take based on destination and known routing table.
            RouteEntry* route =
                routingTable.getRoute(packet.destinationID);
            //route doesn't exist in routing table
            if (route == nullptr) {
                publishPacketOutcome(
                    VisualizationEventType::PACKET_DROPPED,
                    "No route to destination"
                );
                if (verbose) {
                    cout << routerName
                        << " dropped message: no route to R"
                        << packet.destinationID << ".\n";
                }
                return false;
            }
            //next router ID based on route
            int nextHopID = route->nextHopID;

            // Find the outgoing interface.
            for (Link* link : connections) {
                if (link == nullptr || !link->isAvailable()) {
                    continue;
                }

                Router* neighbor = link->getOtherRouter(this);

                if (neighbor == nullptr ||
                    neighbor->getID() != nextHopID) {
                    continue;
                }

                Packet forwardedPacket = packet;
                forwardedPacket.hopCount++;
                if (verbose) {
                    cout << routerName
                        << " attempting to forward message to "
                        << neighbor->getName() << "...\n";
                }
                // Put packet on specific connection queue for sending from router
                if (!enqueuePacket(link, forwardedPacket)) {
                    publishPacketOutcome(
                        VisualizationEventType::PACKET_DROPPED,
                        "Outgoing queue is full"
                    );
                    if (verbose) {
                        cout << routerName
                            << " dropped message: outgoing queue is full.\n";
                    }
                    return false;
                }

                // Attempt to start transmission.
                simulationEngine->startNextTransmission(this, link);

                return true;
            }
            publishPacketOutcome(
                VisualizationEventType::PACKET_DROPPED,
                "Next hop is unavailable"
            );
            if (verbose) {
                cout << routerName
                    << " dropped message: next hop R"
                    << nextHopID << " is unavailable.\n";
            }
            return false;
        }


        if (packet.destinationID != routerID) {
            return false;
        }

    if (packet.type == PacketType::HEARTBEAT_REQUEST) {
        if (verbose) {
            cout << routerName
                << " received heartbeat request #"
                << packet.packetID << ".\n";
        }
        
        Router* sender = incomingLink != nullptr
            ? incomingLink->getOtherRouter(this)
            : nullptr;

        if (sender == nullptr ||
            sender->getID() != packet.sourceID) {
            return false;
        }
        if (simulationEngine != nullptr) {
            VisualizationEvent event;

            event.type = VisualizationEventType::HEARTBEAT_SENT;
            event.timestampMs = simulationEngine->getCurrentTime();
            event.sourceRouterID = packet.sourceID;
            event.destinationRouterID = routerID;
            event.packetID = packet.packetID;
            event.details = "Heartbeat request";

            simulationEngine->getVisualizationEvents().publishEvent(event);
        }

        Packet response(
            routerID,
            packet.sourceID,
            PacketType::HEARTBEAT_RESPONSE,
            packet.packetID
        );
        if (simulationEngine != nullptr) {
            VisualizationEvent event;

            event.type = VisualizationEventType::HEARTBEAT_SENT;
            event.timestampMs = simulationEngine->getCurrentTime();
            event.sourceRouterID = routerID;
            event.destinationRouterID = packet.sourceID;
            event.packetID = response.packetID;
            event.details = "Heartbeat response";

            simulationEngine->getVisualizationEvents().publishEvent(event);
        }
        //sends response back to router
        return incomingLink->transmitPacket(this, response, verbose);
    }
    //process receiving response by updating table
    if (packet.type == PacketType::HEARTBEAT_RESPONSE) {
        //search and remove router from pending response list
        auto it = pendingHeartbeatRequests.find(
            packet.responseToPacketID
        );

        if (it == pendingHeartbeatRequests.end()) {
            if (verbose) {
                cout << routerName
                    << " received an unexpected heartbeat response.\n";
            }
            return false;
        }

        pendingHeartbeatRequests.erase(it);
        if (verbose) {
            cout << routerName
                << " verified heartbeat response #"
                << packet.packetID
                << " for request #"
                << packet.responseToPacketID << ".\n";
        }
        return true;
    }

    if (packet.type == PacketType::LINK_STATE_ADVERTISEMENT) {
        // Ignore duplicate LSAs.
        if (!routingProtocol.isNewAdvertisement(packet.lsa)) {
            if (verbose) {
                cout << routerName
                    << " discarded duplicate LSA from R"
                    << packet.lsa.advertisingRouterID << ".\n";
            }

            return true;
        }

        if (verbose) {
            cout << routerName
                << " received new LSA from R"
                << packet.lsa.advertisingRouterID
                << " (sequence "
                << packet.lsa.sequenceNumber << ").\n";
        }

        // Publish LSA reception event for visualization.
        if (simulationEngine != nullptr) {

            Router* sender = incomingLink != nullptr
                ? incomingLink->getOtherRouter(this)
                : nullptr;

            if (sender != nullptr) {

                VisualizationEvent event;

                event.type = VisualizationEventType::LSA_RECEIVED;
                event.timestampMs = simulationEngine->getCurrentTime();

                // Router that received the LSA.
                event.routerID = routerID;
                event.destinationRouterID = routerID;

                // Immediate router that forwarded the LSA.
                event.sourceRouterID = sender->getID();

                event.packetID = packet.packetID;

                event.details =
                    "LSA from R" +
                    std::to_string(packet.lsa.advertisingRouterID) +
                    " received via R" +
                    std::to_string(sender->getID()) +
                    " (sequence " +
                    std::to_string(packet.lsa.sequenceNumber) +
                    ")";

                simulationEngine->getVisualizationEvents().publishEvent(event);
            }
        }

        // Update this router's local topology database.
        topologyDatabase.updateRouterLinks(
            packet.lsa.advertisingRouterID,
            packet.lsa.links
        );

        // Flood the LSA to all neighbors except the incoming link.
        for (Link* link : connections) {

            if (link == nullptr || link == incomingLink) {
                continue;
            }

            Router* neighbor = link->getOtherRouter(this);

            if (neighbor == nullptr) {
                continue;
            }

            Packet forwardedPacket = packet;

            forwardedPacket.destinationID = neighbor->getID();
            forwardedPacket.hopCount++;

            link->transmitPacket(this, forwardedPacket, verbose);
        }

        return true;
    }


    return true;
}
void Router::cancelHeartbeatRequest(int packetID) {
    pendingHeartbeatRequests.erase(packetID);
}
size_t Router::getPendingHeartbeatCount() const {
    return pendingHeartbeatRequests.size();
}
bool Router::hasPendingHeartbeatRequest(int packetID) const {
    return pendingHeartbeatRequests.find(packetID)
        != pendingHeartbeatRequests.end();
}
void Router::registerHeartbeatRequest(int packetID) {
    pendingHeartbeatRequests.insert(packetID);
}

RoutingProtocol& Router::getRoutingProtocol() {
    return routingProtocol;
}
//send out initial LSA to every router connected
void Router::broadcastLSA(
    const LinkStateAdvertisement& lsa,
    bool verbose
) {
    if (verbose) {
        cout << "\n" << routerName
             << " is broadcasting LSA sequence "
             << lsa.sequenceNumber << "...\n";
    }

    for (Link* link : connections) {
        if (link == nullptr) {
            continue;
        }

        Router* neighbor = link->getOtherRouter(this);

        if (neighbor == nullptr) {
            continue;
        }

        Packet packet(
            routerID,
            neighbor->getID(),
            PacketType::LINK_STATE_ADVERTISEMENT
        );

        packet.lsa = lsa;

        link->transmitPacket(this, packet,verbose);
    }
}
const RoutingProtocol& Router::getRoutingProtocol() const {
    return routingProtocol;
}

bool Router::sendMessage(
    int destinationID,
    const string& message,
    int maxHops
) {
    if (maxHops <= 0) {
        cout << "Invalid hop limit.\n";
        return false;
    }

    if (simulationEngine == nullptr) {
        cout << "Simulation engine is unavailable.\n";
        return false;
    }

    Packet packet(
        routerID,
        destinationID,
        PacketType::DATA
    );

    packet.message = message;
    packet.maxHops = maxHops;

    // Record when this packet entered the simulation.
    packet.creationTime = simulationEngine->getCurrentTime();

    cout << "\n" << routerName
         << " is sending a message to R"
         << destinationID << "...\n";

    // The source router will enqueue the packet.
    return receivePacket(packet, nullptr, true);
}
//Queue for packets exiting router from a connection, each connection has
//its own queue
bool Router::enqueuePacket(Link* link, const Packet& packet) {
    for (InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link != link) {
            continue;
        }
        //check if theres data space on queue
        if (packet.sizeBytes >
            interfaceQueue.maxCapacityBytes -
            interfaceQueue.currentSizeBytes) {

            interfaceQueue.droppedPackets++;
            return false;
        }
        // if there is space push onto queue and update queue size
        interfaceQueue.packets.push(packet);

        interfaceQueue.currentSizeBytes += packet.sizeBytes;

        return true;
    }

    return false;
}
//process top packet on queue and remove packet from queue
bool Router::dequeuePacket(Link* link, Packet& packet) {
    for (InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link != link ||
            interfaceQueue.packets.empty()) {
            continue;
        }

        packet = interfaceQueue.packets.front();

        interfaceQueue.packets.pop();

        interfaceQueue.currentSizeBytes -= packet.sizeBytes;

        return true;
    }

    return false;
}
size_t Router::getQueueSize(Link* link) const {
    for (const InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link == link) {
            return interfaceQueue.packets.size();
        }
    }

    return 0;
}

size_t Router::getQueuedBytes(Link* link) const {
    for (const InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link == link) {
            return interfaceQueue.currentSizeBytes;
        }
    }

    return 0;
}

size_t Router::getDroppedPacketCount(Link* link) const {
    for (const InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link == link) {
            return interfaceQueue.droppedPackets;
        }
    }

    return 0;
}
size_t Router::getQueueCapacity(Link* link) const {
    for (const InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link == link) {
            return interfaceQueue.maxCapacityBytes;
        }
    }

    return 0;
}
bool Router::setQueueCapacity(Link* link, size_t capacityBytes) {
    for (InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link != link) {
            continue;
        }

        if (capacityBytes < interfaceQueue.currentSizeBytes) {
            return false;
        }

        interfaceQueue.maxCapacityBytes = capacityBytes;
        return true;
    }

    return false;
}
void Router::setSimulationEngine(SimulationEngine* engine) {
    simulationEngine = engine;
}
