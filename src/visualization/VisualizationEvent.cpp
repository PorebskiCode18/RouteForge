
#include "visualization/VisualizationEvent.h"

std::string visualizationEventTypeToString(
    VisualizationEventType type
) {
    switch (type) {
        case VisualizationEventType::PACKET_INJECTED:
            return "PACKET_INJECTED";

        case VisualizationEventType::PACKET_TRANSMITTED:
            return "PACKET_TRANSMITTED";

        case VisualizationEventType::PACKET_ARRIVED:
            return "PACKET_ARRIVED";

        case VisualizationEventType::PACKET_DELIVERED:
            return "PACKET_DELIVERED";

        case VisualizationEventType::PACKET_DROPPED:
            return "PACKET_DROPPED";

        case VisualizationEventType::LINK_FAILED:
            return "LINK_FAILED";

        case VisualizationEventType::LINK_RESTORED:
            return "LINK_RESTORED";

        case VisualizationEventType::HEARTBEAT_SENT:
            return "HEARTBEAT_SENT";

        case VisualizationEventType::HEARTBEAT_TIMEOUT:
            return "HEARTBEAT_TIMEOUT";

        case VisualizationEventType::LSA_RECEIVED:
            return "LSA_RECEIVED";

        case VisualizationEventType::ROUTING_TABLE_UPDATED:
            return "ROUTING_TABLE_UPDATED";
    }

    return "UNKNOWN";
}
