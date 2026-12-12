#include "network/PacketManager.h"

int PacketManager::nextPacketID = 1;

int PacketManager::generatePacketID() {
    return nextPacketID++;
}
