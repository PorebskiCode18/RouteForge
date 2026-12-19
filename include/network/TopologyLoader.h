
#pragma once

#include "network/Network.h"
#include <string>

class TopologyLoader {
public:
    static Network loadFromFile(const std::string& filename, bool verbose);
};
