
#pragma once

#include <string>

enum class VisualizationEventType {
    PACKET_INJECTED,
    PACKET_TRANSMITTED,
    PACKET_ARRIVED,
    PACKET_DELIVERED,
    PACKET_DROPPED,

    LINK_FAILED,
    LINK_RESTORED,

    HEARTBEAT_SENT,
    HEARTBEAT_TIMEOUT,

    LSA_RECEIVED,
    ROUTING_TABLE_UPDATED
};

struct VisualizationEvent {
    VisualizationEventType type;

    double timestampMs = 0.0;

    int routerID = -1;
    int sourceRouterID = -1;
    int destinationRouterID = -1;
    int finalDestinationRouterID = -1;

    int linkID = -1;
    int packetID = -1;
    int loadID = -1;

    std::string details;
};

std::string visualizationEventTypeToString(
    VisualizationEventType type
);
