#include "simulation/FailureDetector.h"

#include "network/Router.h"
#include "network/Link.h"
#include "network/Packet.h"
#include "network/PacketType.h"

#include <iostream>
#include <vector>

using namespace std;

void FailureDetector::sendHeartbeats(Router* router) {
    if (router == nullptr) {
        return;
    }

    cout << "\nStarting heartbeat checks for "
         << router->getName() << "...\n";

    vector<TopologyLink> updatedLinks;

    for (Link* link : router->getConnections()) {
        if (link == nullptr) {
            continue;
        }

        Router* neighbor = link->getOtherRouter(router);

        if (neighbor == nullptr) {
            continue;
        }

        cout << "\nChecking neighbor "
             << neighbor->getName() << "...\n";

        // Create a heartbeat request packet.
        Packet request(
            router->getID(),
            neighbor->getID(),
            PacketType::HEARTBEAT_REQUEST
        );

        bool requestDelivered = link->transmitPacket(
            router,
            request
        );

        bool responseReceived = false;

        if (requestDelivered) {
            Packet response(
                neighbor->getID(),
                router->getID(),
                PacketType::HEARTBEAT_RESPONSE
            );

            responseReceived = link->transmitPacket(
                neighbor,
                response
            );
        }

        if (responseReceived) {
            cout << neighbor->getName()
                 << " responded successfully.\n";
        } else {
            cout << "No response from "
                 << neighbor->getName() << ".\n";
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

    cout << "\nHeartbeat checks completed.\n";
}
