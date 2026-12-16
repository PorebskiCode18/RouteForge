#include <iostream>
#include "network/Router.h"
#include "simulation/SimulationEngine.h"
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
            // Destination reached.
            if (packet.destinationID == routerID) {
                if (simulationEngine != nullptr) {
                    simulationEngine->recordPacketDelivered(
                        packet,
                        simulationEngine->getCurrentTime()
                    );
                }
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
                if (simulationEngine != nullptr) {
                    simulationEngine->recordPacketDropped(packet.loadID);
                }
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

            // Find the route.
            RouteEntry* route =
                routingTable.getRoute(packet.destinationID);

            if (route == nullptr) {
                if (simulationEngine != nullptr) {
                    simulationEngine->recordPacketDropped(packet.loadID);
                }
                if (verbose) {
                    cout << routerName
                        << " dropped message: no route to R"
                        << packet.destinationID << ".\n";
                }
                return false;
            }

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
                // Enqueue the packet instead of transmitting immediately.
                if (!enqueuePacket(link, forwardedPacket)) {
                    if (simulationEngine != nullptr) {
                        simulationEngine->recordPacketDropped(packet.loadID);
                    }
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
            if (simulationEngine != nullptr) {
                simulationEngine->recordPacketDropped(packet.loadID);
            }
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

        Packet response(
            routerID,
            packet.sourceID,
            PacketType::HEARTBEAT_RESPONSE,
            packet.packetID
        );

        return incomingLink->transmitPacket(this, response, verbose);
    }

    if (packet.type == PacketType::HEARTBEAT_RESPONSE) {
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
        
        topologyDatabase.updateRouterLinks(
            packet.lsa.advertisingRouterID,
            packet.lsa.links
        );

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

bool Router::enqueuePacket(Link* link, const Packet& packet) {
    for (InterfaceQueue& interfaceQueue : interfaceQueues) {
        if (interfaceQueue.link != link) {
            continue;
        }

        if (packet.sizeBytes >
            interfaceQueue.maxCapacityBytes -
            interfaceQueue.currentSizeBytes) {

            interfaceQueue.droppedPackets++;
            return false;
        }

        interfaceQueue.packets.push(packet);

        interfaceQueue.currentSizeBytes += packet.sizeBytes;

        return true;
    }

    return false;
}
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
