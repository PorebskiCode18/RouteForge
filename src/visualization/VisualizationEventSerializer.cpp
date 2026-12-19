
#include "visualization/VisualizationEventSerializer.h"
#include "simulation/SimulationEngine.h"
#include "network/Network.h"
#include "network/Router.h"
#include "network/Link.h"
nlohmann::json VisualizationEventSerializer::serializeEvent(
    const VisualizationEvent& event
) {
    return {
        {"type", visualizationEventTypeToString(event.type)},
        {"timestampMs", event.timestampMs},
        {"routerID", event.routerID},
        {"sourceRouterID", event.sourceRouterID},
        {"destinationRouterID", event.destinationRouterID},
        {"finalDestinationRouterID", event.finalDestinationRouterID},
        {"linkID", event.linkID},
        {"packetID", event.packetID},
        {"loadID", event.loadID},
        {"details", event.details}
    };
}

nlohmann::json VisualizationEventSerializer::serializeEvents(
    const std::vector<VisualizationEvent>& events
) {
    nlohmann::json result = nlohmann::json::array();

    for (const VisualizationEvent& event : events) {
        result.push_back(serializeEvent(event));
    }

    return result;
}

nlohmann::json VisualizationEventSerializer::serializeTrafficStatistics(
    const SimulationEngine& simulationEngine
) {
    const auto& statistics =
        simulationEngine.getTrafficStatistics();

    nlohmann::json loads = nlohmann::json::array();

    for (const auto& [loadID, stats] : statistics) {
        double deliveryRate = 0.0;
        double averageLatency = 0.0;

        if (stats.packetsScheduled > 0) {
            deliveryRate =
                (static_cast<double>(stats.packetsDelivered) /
                 stats.packetsScheduled) * 100.0;
        }

        if (stats.packetsDelivered > 0) {
            averageLatency =
                stats.totalLatencyMs / stats.packetsDelivered;
        }

        loads.push_back({
            {"loadID", loadID},
            {"packetsScheduled", stats.packetsScheduled},
            {"packetsInjected", stats.packetsInjected},
            {"packetsDelivered", stats.packetsDelivered},
            {"packetsDropped", stats.packetsDropped},
            {"deliveryRate", deliveryRate},
            {"averageLatencyMs", averageLatency},
            {"maximumLatencyMs", stats.maximumLatencyMs},
            {"totalBytesDelivered", stats.totalBytesDelivered}
        });
    }

    return {
        {"type", "TRAFFIC_STATISTICS"},
        {"simulationTimeMs", simulationEngine.getCurrentTime()},
        {"loads", loads}
    };
}
nlohmann::json VisualizationEventSerializer::serializeQueueStatistics(
    const Network& network
) {
    nlohmann::json interfaces = nlohmann::json::array();

    for (const auto& routerPtr : network.getRouters()) {
        Router* router = routerPtr.get();

        if (router == nullptr) {
            continue;
        }

        for (Link* link : router->getConnections()) {
            if (link == nullptr) {
                continue;
            }

            Router* neighbor = link->getOtherRouter(router);

            if (neighbor == nullptr) {
                continue;
            }

            size_t queuedPackets = router->getQueueSize(link);
            size_t queuedBytes = router->getQueuedBytes(link);
            size_t capacityBytes = router->getQueueCapacity(link);

            double utilization = capacityBytes > 0
                ? (static_cast<double>(queuedBytes) /
                   capacityBytes) * 100.0
                : 0.0;

            interfaces.push_back({
                {"routerID", router->getID()},
                {"neighborRouterID", neighbor->getID()},
                {"linkID", link->getID()},
                {"queuedPackets", queuedPackets},
                {"queuedBytes", queuedBytes},
                {"capacityBytes", capacityBytes},
                {"utilizationPercent", utilization},
                {"droppedPackets", router->getDroppedPacketCount(link)},
                {"transmitting", link->isTransmitting(router)},
                {"linkActive", link->isAvailable()}
            });
        }
    }

    return {
        {"type", "QUEUE_STATISTICS"},
        {"interfaces", interfaces}
    };
}
