#pragma once

enum class PacketType {
    HEARTBEAT_REQUEST,
    HEARTBEAT_RESPONSE,
    LINK_STATE_ADVERTISEMENT,
    DATA
};
