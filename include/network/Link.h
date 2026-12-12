
#pragma once

class Router;
struct Packet;

class Link {
private:
    int linkID;
    Router* routerA;
    Router* routerB;

    double distance;
    bool isActive;

public:
    Link(int id, Router* a, Router* b, double distance);

    int getID() const;

    Router* getOtherRouter(Router* router) const;

    double calculateCost() const;

    bool isAvailable() const;

    bool transmitPacket(
        Router* sender,
        const Packet& packet
    );

    void breakLink();
    void restoreLink();
};
