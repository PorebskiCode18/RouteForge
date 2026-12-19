
#include "simulation/AutomaticRoutingController.h"

#include "network/Network.h"
#include "network/Router.h"
#include "routing/RoutingEngine.h"
#include "simulation/FailureDetector.h"

#include <iostream>

using namespace std;

//this file holds the clock that runs the time based automatic routing
//system which sends out heartbeat checks. Uses seperate threads to run tasks
//concurrently.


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
            //keeps track if anything from the topology has changed
            bool topologyChanged = false;

            for (const auto& router : network.getRouters()) {
                if (stopRequested) {
                    break;
                }
                //send out heartbeat checks that verify physical
                //connections and populate a router system with updated information
                bool changed =
                    failureDetector.sendHeartbeats(
                        router.get(),
                        false
                    );

                if (changed) {
                    topologyChanged = true;
                }
            }
            //if something has changed, run program that recalculates all
            //routes
            if (topologyChanged) {
                engine.calculateAllDynamicRoutes(network);
            }
        }
        //waits a certain amount of time for next check
        this_thread::sleep_for(checkInterval);
    }
}
