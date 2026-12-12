#include "network/Packet.h"
#include "network/PacketManager.h"

Packet::Packet(
    int source,
    int destination,
    PacketType packetType
)
    : packetID(PacketManager::generatePacketID()),
      sourceID(source),
      destinationID(destination),
      type(packetType) {}
