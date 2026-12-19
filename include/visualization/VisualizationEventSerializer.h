
#pragma once

#include "visualization/VisualizationEvent.h"
#include <vector>
#include <nlohmann/json.hpp>

class SimulationEngine;

class Network;

class VisualizationEventSerializer {
public:
    static nlohmann::json serializeEvent(
        const VisualizationEvent& event
    );

    static nlohmann::json serializeEvents(
        const std::vector<VisualizationEvent>& events
    );
    static nlohmann::json serializeTrafficStatistics(
        const SimulationEngine& simulationEngine
    );
    static nlohmann::json serializeQueueStatistics(
        const Network& network
    );
};
