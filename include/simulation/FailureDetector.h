#pragma once

class Router;

class FailureDetector {
public:
    bool sendHeartbeats(Router* router, bool verbose = true);
};
