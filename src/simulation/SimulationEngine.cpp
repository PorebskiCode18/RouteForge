#include "network/Router.h"
#include "network/Link.h"
#include "simulation/SimulationEngine.h"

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

        // Only return packet arrivals to the caller.
        // Return packet injections and arrivals to the caller.
        if (event.type == SimulationEventType::PACKET_INJECTION ||
            event.type == SimulationEventType::PACKET_ARRIVAL) {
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

void SimulationEngine::processEvents(bool verbose) {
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

            continue;
        }

        // A packet has arrived at its next router.
        if (event.type == SimulationEventType::PACKET_ARRIVAL) {
            if (event.receiver == nullptr) {
                continue;
            }

            event.receiver->receivePacket(
                event.packet,
                event.link,
                verbose
            );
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
