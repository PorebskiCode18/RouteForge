
#pragma once

#include "network/PacketType.h"
#include "routing/LinkStateAdvertisement.h"
#include <string>
#include <cstddef>

struct Packet {
    int packetID;
    int sourceID;
    int destinationID;

    PacketType type;

    int hopCount = 0;
    int maxHops = 64;
    std::string message;

    size_t sizeBytes = 1500;
    double creationTime = 0.0;
    int loadID = -1;

    int responseToPacketID;

    LinkStateAdvertisement lsa;

    Packet(
        int source,
        int destination,
        PacketType packetType,
        int responseTo = -1
    );
};
