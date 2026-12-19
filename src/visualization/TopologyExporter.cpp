
#include "visualization/TopologyExporter.h"
#include <fstream>
#include <iomanip>

nlohmann::json TopologyExporter::exportTopology(const Network& network) {
    nlohmann::json topology;

    topology["routers"] = nlohmann::json::array();
    topology["links"] = nlohmann::json::array();

    // Export routers.
    for (const auto& router : network.getRouters()) {
        topology["routers"].push_back({
            {"id", router->getID()},
            {"name", router->getName()}
        });
    }

    // Export links.
    for (const auto& link : network.getLinks()) {
        Router* routerA = link->getRouterA();
        Router* routerB = link->getRouterB();

        if (routerA == nullptr || routerB == nullptr) {
            continue;
        }

        topology["links"].push_back({
            {"id", link->getID()},
            {"source", routerA->getID()},
            {"target", routerB->getID()},
            {"distance", link->getDistance()},
            {"bandwidthMbps", link->getBandwidthMbps()},
            {"active", link->isAvailable()}
        });
    }

    return topology;
}

bool TopologyExporter::saveTopology(
    const Network& network,
    const std::string& filePath
) {
    std::ofstream file(filePath);

    if (!file.is_open()) {
        return false;
    }

    file << exportTopology(network).dump(4);

    return file.good();
}
