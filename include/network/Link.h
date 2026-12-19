
#pragma once
#include <cstddef>

class Router;
struct Packet;

class Link {
private:
    int linkID;
    Router* routerA;
    Router* routerB;

    double distance;
    double bandwidthMbps;

    bool isActive;
    bool transmittingFromA = false;
    bool transmittingFromB = false;

public:
    Link(
        int id,
        Router* a,
        Router* b,
        double distance,
        double bandwidthMbps = 100.0
    );

    int getID() const;

    Router* getOtherRouter(Router* router) const;
    Router* getRouterA() const;
    Router* getRouterB() const;
    double getDistance() const;

    double calculateCost() const;

     double getBandwidthMbps() const;
    double getPropagationDelayMs() const;
    double calculateTransmissionTimeMs(size_t packetSizeBytes) const;

    bool isAvailable() const;

    bool transmitPacket(
        Router* sender,
        const Packet& packet,
        bool verbose = true
    );

    bool isTransmitting(Router* sender) const;

    bool startTransmission(Router* sender);

    void finishTransmission(Router* sender);

    void breakLink();
    void restoreLink();
    

};
