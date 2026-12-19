
#include "network/Link.h"
#include "network/Router.h"
#include "network/Packet.h"

using namespace std;

Link::Link(
    int id,
    Router* a,
    Router* b,
    double distance, //link cost
    double bandwidthMbps //how much data can be pushed a second
)
    : linkID(id),
      routerA(a),
      routerB(b),
      distance(distance),
      bandwidthMbps(bandwidthMbps),
      isActive(true) {}

int Link::getID() const {
    return linkID;
}

Router* Link::getOtherRouter(Router* router) const {
    if (router == routerA) {
        return routerB;
    }

    if (router == routerB) {
        return routerA;
    }

    return nullptr;
}

double Link::calculateCost() const {
    return distance;
}

double Link::getBandwidthMbps() const {
    return bandwidthMbps;
}

//how long it takes for data to travel over a link
double Link::getPropagationDelayMs() const {
    return (distance / 200000.0) * 1000.0;
}

double Link::calculateTransmissionTimeMs(size_t packetSizeBytes) const {
    return (packetSizeBytes * 8.0) / (bandwidthMbps * 1000.0);
}

bool Link::isAvailable() const {
    return isActive;
}

bool Link::transmitPacket(
    Router* sender,
    const Packet& packet,
    bool verbose
) {
    if (!isActive || sender == nullptr) {
        return false;
    }

    Router* receiver = getOtherRouter(sender);

    if (receiver == nullptr) {
        return false;
    }

    return receiver->receivePacket(packet, this, verbose);
}

void Link::breakLink() {
    isActive = false;
}

void Link::restoreLink() {
    isActive = true;
}

bool Link::isTransmitting(Router* sender) const {
    if (sender == routerA) {
        return transmittingFromA;
    }

    if (sender == routerB) {
        return transmittingFromB;
    }

    return false;
}

bool Link::startTransmission(Router* sender) {
    if (!isActive || sender == nullptr) {
        return false;
    }

    if (sender == routerA) {
        if (transmittingFromA) {
            return false;
        }

        transmittingFromA = true;
        return true;
    }

    if (sender == routerB) {
        if (transmittingFromB) {
            return false;
        }

        transmittingFromB = true;
        return true;
    }

    return false;
}

void Link::finishTransmission(Router* sender) {
    if (sender == routerA) {
        transmittingFromA = false;
    }
    else if (sender == routerB) {
        transmittingFromB = false;
    }
}
Router* Link::getRouterA() const {
    return routerA;
}

Router* Link::getRouterB() const {
    return routerB;
}

double Link::getDistance() const {
    return distance;
}
