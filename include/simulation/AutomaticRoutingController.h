
#pragma once

#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>

class Network;
class RoutingEngine;
class FailureDetector;

class AutomaticRoutingController {
private:
    Network& network;
    RoutingEngine& engine;
    FailureDetector& failureDetector;
    std::mutex& networkMutex;

    std::thread worker;
    std::atomic<bool> stopRequested{false};

    std::chrono::seconds checkInterval{2};

    void run();

public:
    AutomaticRoutingController(
        Network& network,
        RoutingEngine& engine,
        FailureDetector& failureDetector,
        std::mutex& networkMutex
    );

    ~AutomaticRoutingController();

    void start();
    void stop();

    bool isRunning() const;
};
