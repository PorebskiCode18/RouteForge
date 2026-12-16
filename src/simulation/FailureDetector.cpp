#include "simulation/FailureDetector.h"

#include "network/Router.h"
#include "network/Link.h"
#include "network/Packet.h"
#include "network/PacketType.h"

#include <iostream>
#include <vector>

using namespace std;

bool FailureDetector::sendHeartbeats(Router* router, bool verbose) {
    if (router == nullptr) {
        return false;
    }

    auto* previousLinks =
        router->getTopologyDatabase().getRouterLinks(router->getID());

    vector<TopologyLink> previousTopology;

    if (previousLinks != nullptr) {
        previousTopology = *previousLinks;
    }

    if (verbose) {
        cout << "\nStarting heartbeat checks for "
             << router->getName() << "...\n";
    }

    vector<TopologyLink> updatedLinks;

    for (Link* link : router->getConnections()) {
        if (link == nullptr) {
            continue;
        }

        Router* neighbor = link->getOtherRouter(router);

        if (neighbor == nullptr) {
            continue;
        }

        if (verbose) {
            cout << "\nChecking neighbor "
                 << neighbor->getName() << "...\n";
        }

        Packet request(
            router->getID(),
            neighbor->getID(),
            PacketType::HEARTBEAT_REQUEST
        );

        router->registerHeartbeatRequest(request.packetID);

        link->transmitPacket(router, request,verbose);

        bool responseReceived =
            !router->hasPendingHeartbeatRequest(request.packetID);

        if (!responseReceived) {
            router->cancelHeartbeatRequest(request.packetID);
        }

        if (verbose) {
            if (responseReceived) {
                cout << neighbor->getName()
                     << " responded successfully.\n";
            } else {
                cout << "No response from "
                     << neighbor->getName() << ".\n";
            }
        }

        updatedLinks.push_back({
            link->getID(),
            neighbor->getID(),
            link->calculateCost(),
            responseReceived
        });
    }

    router->getTopologyDatabase().updateRouterLinks(
        router->getID(),
        updatedLinks
    );

    bool topologyChanged = false;

    if (previousTopology.size() != updatedLinks.size()) {
        topologyChanged = true;
    } else {
        for (size_t i = 0; i < updatedLinks.size(); i++) {
            if (previousTopology[i].active != updatedLinks[i].active) {
                topologyChanged = true;
                break;
            }
        }
    }

    if (topologyChanged) {
        if (verbose) {
            cout << "\nTopology change detected. Generating LSA...\n";
        }

        LinkStateAdvertisement lsa =
            router->getRoutingProtocol().generateLSA(router);

        router->broadcastLSA(lsa, verbose);
    }

    if (verbose) {
        cout << "Pending heartbeat requests: "
             << router->getPendingHeartbeatCount() << "\n";

        cout << "\nHeartbeat checks completed.\n";
    }

    return topologyChanged;
}
