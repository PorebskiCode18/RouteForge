#pragma once

#include <vector>

#include "simulation/TopologyDatabase.h"

struct LinkStateAdvertisement {
    int advertisingRouterID;

    int sequenceNumber;

    std::vector<TopologyLink> links;
};
