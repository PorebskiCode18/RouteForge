#include "routing/RoutingProtocol.h"

#include "network/Router.h"
//generates LSAs which send out updated information a router learned about
//links from a heartbeat check
LinkStateAdvertisement RoutingProtocol::generateLSA(Router* router) {
    if (router == nullptr) {
        return {};
    }

    const auto* links =
        router->getTopologyDatabase().getRouterLinks(
            router->getID()
        );

    if (links == nullptr) {
        return {};
    }

    LinkStateAdvertisement lsa;

    lsa.advertisingRouterID = router->getID();
    lsa.sequenceNumber = nextSequenceNumber++;
    lsa.links = *links;
    receivedSequenceNumbers[router->getID()] = lsa.sequenceNumber;

    return lsa;
}

//verifies that the LSA is not a duplicate update
bool RoutingProtocol::isNewAdvertisement(
    const LinkStateAdvertisement& lsa
) {
    int routerID = lsa.advertisingRouterID;

    auto it = receivedSequenceNumbers.find(routerID);

    if (it == receivedSequenceNumbers.end()) {
        receivedSequenceNumbers[routerID] = lsa.sequenceNumber;
        return true;
    }

    if (lsa.sequenceNumber > it->second) {
        it->second = lsa.sequenceNumber;
        return true;
    }

    return false;
}
