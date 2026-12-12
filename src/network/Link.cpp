
#include "network/Link.h"
#include "network/Router.h"
#include "network/Packet.h"
using namespace std;

Link::Link(int id, Router* a, Router* b, double distance)
    : linkID(id),
      routerA(a),
      routerB(b),
      distance(distance),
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
bool Link::transmitPacket(
    Router* sender,
    const Packet& packet
) {
    if (!isActive || sender == nullptr) {
        return false;
    }

    Router* receiver = getOtherRouter(sender);

    if (receiver == nullptr) {
        return false;
    }

    return receiver->receivePacket(packet);
}

double Link::calculateCost() const {
    return distance;
}

bool Link::isAvailable() const {
    return isActive;
}

void Link::breakLink() {
    isActive = false;
}

void Link::restoreLink() {
    isActive = true;
}
