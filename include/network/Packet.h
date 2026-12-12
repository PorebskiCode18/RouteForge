
#pragma once

#include "network/PacketType.h"

struct Packet {
    int packetID;
    int sourceID;
    int destinationID;

    PacketType type;

    int hopCount = 0;
    Packet(
        int source,
        int destination,
        PacketType packetType
    );
};
