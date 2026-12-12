#pragma once

class Router;

class FailureDetector {
public:
    void sendHeartbeats(Router* router);
};
