
#include "simulation/AutomaticRoutingController.h"

#include "network/Network.h"
#include "network/Router.h"
#include "routing/RoutingEngine.h"
#include "simulation/FailureDetector.h"

#include <iostream>

using namespace std;

AutomaticRoutingController::AutomaticRoutingController(
    Network& network,
    RoutingEngine& engine,
    FailureDetector& failureDetector,
    mutex& networkMutex
)
    : network(network),
      engine(engine),
      failureDetector(failureDetector),
      networkMutex(networkMutex) {
}

AutomaticRoutingController::~AutomaticRoutingController() {
    stop();
}

void AutomaticRoutingController::start() {
    if (worker.joinable()) {
        return;
    }

    stopRequested = false;

    worker = thread(
        &AutomaticRoutingController::run,
        this
    );
}

void AutomaticRoutingController::stop() {
    if (worker.joinable()) {
        stopRequested = true;
        worker.join();
    }
}

bool AutomaticRoutingController::isRunning() const {
    return worker.joinable() && !stopRequested;
}

void AutomaticRoutingController::run() {
    // Calculate initial dynamic routing tables.
    {
        lock_guard<mutex> lock(networkMutex);
        engine.calculateAllDynamicRoutes(network);
    }

    while (!stopRequested) {
        {
            lock_guard<mutex> lock(networkMutex);

            bool topologyChanged = false;

            for (const auto& router : network.getRouters()) {
                if (stopRequested) {
                    break;
                }

                bool changed =
                    failureDetector.sendHeartbeats(
                        router.get(),
                        false
                    );

                if (changed) {
                    topologyChanged = true;
                }
            }

            if (topologyChanged) {
                engine.calculateAllDynamicRoutes(network);
            }
        }

        this_thread::sleep_for(checkInterval);
    }
}
