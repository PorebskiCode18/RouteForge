#include "network/Router.h"
#include "network/Link.h"
#include "simulation/SimulationEngine.h"
#include <functional>

//this whole file stores the timeline of events that happened in route
//forge so that when the data is sent out to the front end visualization in
//react, the events can happen in order at a speed that visible.

double SimulationEngine::getCurrentTime() const {
    return currentTime;
}

void SimulationEngine::scheduleEvent(SimulationEvent event) {
    if (event.timestamp < currentTime) {
        return;
    }

    event.eventID = nextEventID++;

    events.push(event);
}

bool SimulationEngine::processNextEvent(SimulationEvent& event) {
    while (!events.empty()) {
        event = events.top();
        events.pop();

        currentTime = event.timestamp;

        // Handle packet injection.
        if (event.type == SimulationEventType::PACKET_INJECTION) {

            if (event.sender == nullptr) {
                continue;
            }

            VisualizationEvent visualizationEvent;

            visualizationEvent.type =
                VisualizationEventType::PACKET_INJECTED;

            visualizationEvent.timestampMs = currentTime;
            visualizationEvent.routerID = event.sender->getID();
            visualizationEvent.sourceRouterID = event.sender->getID();

            // The packet's intended final destination.
            visualizationEvent.destinationRouterID =
                event.packet.destinationID;

            visualizationEvent.finalDestinationRouterID =
                event.packet.destinationID;

            visualizationEvent.packetID = event.packet.packetID;
            visualizationEvent.loadID = event.packet.loadID;

            visualizationEvent.details = "Packet injected into network";

            visualizationEvents.publishEvent(visualizationEvent);

            return true;
        }

        // Return packet arrivals to the caller.
        if (event.type == SimulationEventType::PACKET_ARRIVAL) {
            return true;
        }

        // Handle transmission completion.
        if (event.type == SimulationEventType::TRANSMISSION_COMPLETE) {

            if (event.link == nullptr ||
                event.sender == nullptr ||
                event.receiver == nullptr) {
                continue;
            }

            // Release the link in this direction.
            event.link->finishTransmission(event.sender);

            // Schedule packet arrival after propagation delay.
            SimulationEvent arrivalEvent;

            arrivalEvent.timestamp =
                currentTime + event.link->getPropagationDelayMs();

            arrivalEvent.type = SimulationEventType::PACKET_ARRIVAL;
            arrivalEvent.sender = event.sender;
            arrivalEvent.receiver = event.receiver;
            arrivalEvent.link = event.link;
            arrivalEvent.packet = event.packet;

            scheduleEvent(arrivalEvent);

            // Start the next packet waiting in this direction.
            startNextTransmission(event.sender, event.link);
        }
    }

    return false;
}

bool SimulationEngine::hasPendingEvents() const {
    return !events.empty();
}

void SimulationEngine::clear() {
    events = {};

    currentTime = 0.0;
    nextEventID = 1;
}


bool SimulationEngine::startNextTransmission(
    Router* sender,
    Link* link
) {
    if (sender == nullptr || link == nullptr) {
        return false;
    }

    if (!link->isAvailable() ||
        link->isTransmitting(sender)) {
        return false;
    }

    Router* receiver = link->getOtherRouter(sender);

    if (receiver == nullptr) {
        return false;
    }

    Packet packet(0, 0, PacketType::DATA);

    if (!sender->dequeuePacket(link, packet)) {
        return false;
    }

    if (!link->startTransmission(sender)) {
        return false;
    }

    // Publish visualization event when transmission begins.
    VisualizationEvent visualizationEvent;

    visualizationEvent.type =
        VisualizationEventType::PACKET_TRANSMITTED;

    visualizationEvent.timestampMs = currentTime;
    visualizationEvent.routerID = sender->getID();
    visualizationEvent.sourceRouterID = sender->getID();
    visualizationEvent.destinationRouterID = receiver->getID();
    visualizationEvent.finalDestinationRouterID = packet.destinationID;
    visualizationEvent.linkID = link->getID();
    visualizationEvent.packetID = packet.packetID;
    visualizationEvent.loadID = packet.loadID;

    visualizationEvent.details = "Packet transmission started";

    visualizationEvents.publishEvent(visualizationEvent);

    double transmissionTime =
        link->calculateTransmissionTimeMs(packet.sizeBytes);

    SimulationEvent event;

    event.timestamp = currentTime + transmissionTime;
    event.type = SimulationEventType::TRANSMISSION_COMPLETE;
    event.sender = sender;
    event.receiver = receiver;
    event.link = link;
    event.packet = packet;

    scheduleEvent(event);

    return true;
}


void SimulationEngine::handleEvent(const SimulationEvent& event) {
    if (event.type == SimulationEventType::TRANSMISSION_COMPLETE) {

        // The sender has finished transmitting.
        event.link->finishTransmission(event.sender);

        // Schedule the packet's arrival after propagation delay.
        SimulationEvent arrival;

        arrival.timestamp =
            currentTime + event.link->getPropagationDelayMs();

        arrival.type = SimulationEventType::PACKET_ARRIVAL;
        arrival.sender = event.sender;
        arrival.receiver = event.receiver;
        arrival.link = event.link;
        arrival.packet = event.packet;

        scheduleEvent(arrival);

        // The link can now transmit another packet in this direction.
        startNextTransmission(event.sender, event.link);
    }
}


void SimulationEngine::processEvents(bool verbose,const std::function<void()>& onEventProcessed) {
    SimulationEvent event;

    while (processNextEvent(event)) {

        // A newly generated packet enters its source router.
        if (event.type == SimulationEventType::PACKET_INJECTION) {
            if (event.sender == nullptr) {
                continue;
            }

            recordPacketInjected(event.packet.loadID);

            event.sender->receivePacket(
                event.packet,
                nullptr,
                verbose
            );
            // Capture the queue state after packet injection.
            if (onEventProcessed) {
                onEventProcessed();
            }

            continue;
        }

        // A packet has arrived at its next router.
        if (event.type == SimulationEventType::PACKET_ARRIVAL) {
            if (
                event.receiver == nullptr ||
                event.sender == nullptr ||
                event.link == nullptr
            ) {
                continue;
            }

            // Publish visualization event.
            VisualizationEvent visualizationEvent;

            visualizationEvent.type =
                VisualizationEventType::PACKET_ARRIVED;

            visualizationEvent.timestampMs = currentTime;
            visualizationEvent.routerID = event.receiver->getID();
            visualizationEvent.sourceRouterID = event.sender->getID();
            visualizationEvent.destinationRouterID = event.receiver->getID();
            visualizationEvent.finalDestinationRouterID =
                event.packet.destinationID;
            visualizationEvent.linkID = event.link->getID();
            visualizationEvent.packetID = event.packet.packetID;
            visualizationEvent.loadID = event.packet.loadID;

            visualizationEvent.details = "Packet arrived at router";

            visualizationEvents.publishEvent(visualizationEvent);

            event.receiver->receivePacket(
                event.packet,
                event.link,
                verbose
            );
            // Capture the queue state after packet arrival.
            if (onEventProcessed) {
                onEventProcessed();
            }
        }
    }
}



bool SimulationEngine::schedulePacket(
    Router* source,
    const Packet& packet,
    double timestamp
) {
    if (source == nullptr || timestamp < currentTime) {
        return false;
    }

    SimulationEvent event;

    event.timestamp = timestamp;
    event.type = SimulationEventType::PACKET_INJECTION;
    event.sender = source;
    event.packet = packet;

    event.packet.creationTime = timestamp;

    scheduleEvent(event);

    if (packet.loadID >= 0) {
        trafficStatistics[packet.loadID].packetsScheduled++;
    }

    return true;
}


void SimulationEngine::recordPacketInjected(int loadID) {
    if (loadID < 0) return;

    trafficStatistics[loadID].packetsInjected++;
}
void SimulationEngine::recordPacketDelivered(
    const Packet& packet,
    double deliveryTime
) {
    if (packet.loadID < 0) return;

    TrafficStatistics& stats = trafficStatistics[packet.loadID];

    stats.packetsDelivered++;
    stats.totalBytesDelivered += packet.sizeBytes;

    double latency = deliveryTime - packet.creationTime;

    stats.totalLatencyMs += latency;

    if (latency > stats.maximumLatencyMs) {
        stats.maximumLatencyMs = latency;
    }
}
void SimulationEngine::recordPacketDropped(int loadID) {
    if (loadID < 0) return;

    trafficStatistics[loadID].packetsDropped++;
}
const std::unordered_map<int, TrafficStatistics>&
SimulationEngine::getTrafficStatistics() const {
    return trafficStatistics;
}
VisualizationEventManager& SimulationEngine::getVisualizationEvents() {
    return visualizationEvents;
}
