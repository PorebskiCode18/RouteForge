#pragma once

class PacketManager {
private:
    static int nextPacketID;

public:
    static int generatePacketID();
};
