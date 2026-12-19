
#pragma once

#include "network/Packet.h"
#include "visualization/VisualizationEventManager.h"

#include <cstdint>
#include <queue>
#include <vector>
#include <unordered_map>
#include <functional>

class Router;
class Link;

enum class SimulationEventType {
    PACKET_INJECTION,
    TRANSMISSION_COMPLETE,
    PACKET_ARRIVAL
};

struct SimulationEvent {
    double timestamp = 0.0;
    std::uint64_t eventID = 0;

    SimulationEventType type =
    SimulationEventType::TRANSMISSION_COMPLETE;

    Router* sender = nullptr;
    Router* receiver = nullptr;
    Link* link = nullptr;

    Packet packet{0, 0, PacketType::DATA};
};

struct EventComparator {
    bool operator()(
        const SimulationEvent& a,
        const SimulationEvent& b
    ) const {
        if (a.timestamp != b.timestamp) {
            return a.timestamp > b.timestamp;
        }

        return a.eventID > b.eventID;
    }
};

struct TrafficStatistics {
    int packetsScheduled = 0;
    int packetsInjected = 0;
    int packetsDelivered = 0;
    int packetsDropped = 0;

    size_t totalBytesDelivered = 0;

    double totalLatencyMs = 0.0;
    double maximumLatencyMs = 0.0;
};

class SimulationEngine {
private:
    VisualizationEventManager visualizationEvents;
    double currentTime = 0.0;
    std::uint64_t nextEventID = 1;

    std::priority_queue<
        SimulationEvent,
        std::vector<SimulationEvent>,
        EventComparator
    > events;

    std::unordered_map<int, TrafficStatistics> trafficStatistics;

public:
    double getCurrentTime() const;

    void scheduleEvent(SimulationEvent event);

    bool processNextEvent(SimulationEvent& event);
    void processEvents(bool verbose = true,const std::function<void()>& onEventProcessed = {});
    bool hasPendingEvents() const;

    void clear();
    bool startNextTransmission(Router* sender, Link* link);
    void handleEvent(const SimulationEvent& event);

    bool schedulePacket(
        Router* source,
        const Packet& packet,
        double timestamp
    );

    void recordPacketInjected(int loadID);

    void recordPacketDelivered(
        const Packet& packet,
        double deliveryTime
    );

    void recordPacketDropped(int loadID);
    const std::unordered_map<int, TrafficStatistics>& getTrafficStatistics() const;
    VisualizationEventManager& getVisualizationEvents();
    
};
