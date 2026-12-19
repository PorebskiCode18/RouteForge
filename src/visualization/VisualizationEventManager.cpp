
#include "visualization/VisualizationEventManager.h"

void VisualizationEventManager::publishEvent(
    const VisualizationEvent& event
) {
    std::lock_guard<std::mutex> lock(eventMutex);

    events.push_back(event);
}

std::vector<VisualizationEvent>
VisualizationEventManager::consumeEvents() {
    std::lock_guard<std::mutex> lock(eventMutex);

    std::vector<VisualizationEvent> pendingEvents;
    pendingEvents.swap(events);

    return pendingEvents;
}

std::vector<VisualizationEvent>
VisualizationEventManager::getPendingEvents() const {
    std::lock_guard<std::mutex> lock(eventMutex);

    return events;
}

size_t VisualizationEventManager::getPendingEventCount() const {
    std::lock_guard<std::mutex> lock(eventMutex);

    return events.size();
}

void VisualizationEventManager::clear() {
    std::lock_guard<std::mutex> lock(eventMutex);

    events.clear();
}
