#pragma once

#include <unordered_map>

#include "routing/LinkStateAdvertisement.h"

class Router;

class RoutingProtocol {
private:
    int nextSequenceNumber = 1;

    std::unordered_map<int, int> receivedSequenceNumbers;

public:
    LinkStateAdvertisement generateLSA(Router* router);

    bool isNewAdvertisement(
        const LinkStateAdvertisement& lsa
    );
};
