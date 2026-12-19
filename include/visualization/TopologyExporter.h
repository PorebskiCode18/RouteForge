
#pragma once

#include "network/Network.h"

#include <nlohmann/json.hpp>
#include <string>

class TopologyExporter {
public:
    static nlohmann::json exportTopology(const Network& network);
    static bool saveTopology(
        const Network& network,
        const std::string& filePath
    );
};
