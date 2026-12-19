
#pragma once

#include "visualization/VisualizationEvent.h"

#include <cstddef>
#include <mutex>
#include <vector>

class VisualizationEventManager {
private:
    std::vector<VisualizationEvent> events;
    mutable std::mutex eventMutex;

public:
    void publishEvent(const VisualizationEvent& event);

    // Returns pending events without removing them.
    std::vector<VisualizationEvent> getPendingEvents() const;

    // Returns the number of pending events.
    size_t getPendingEventCount() const;

    // Returns pending events and clears the queue.
    std::vector<VisualizationEvent> consumeEvents();

    void clear();
};
