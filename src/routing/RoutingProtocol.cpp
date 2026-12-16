#include "routing/RoutingProtocol.h"

#include "network/Router.h"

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
