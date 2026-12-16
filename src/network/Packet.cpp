#include "network/Packet.h"
#include "network/PacketManager.h"

Packet::Packet(
    int source,
    int destination,
    PacketType packetType,
    int responseTo
)
    : packetID(PacketManager::generatePacketID()),
      sourceID(source),
      destinationID(destination),
      type(packetType),
      responseToPacketID(responseTo) {}
