// utilities.cpp

#include "adversarialSearch/utilities.h"


// ------ Timer ------

Timer::Timer(int maxTimeSeconds) : maxTimeSeconds(maxTimeSeconds) {
    timeOut = false;
    started = false;
}

Timer::~Timer() {}

bool Timer::start() {
    if (maxTimeSeconds <= 0)
        return false; // Invalid timer duration

    timeOut = false;
    started = true;
    startTime = std::chrono::steady_clock::now();
    return true;
}

void Timer::setTimeOut(bool timeOut) {
    this->timeOut = timeOut;
}

bool Timer::isTimeOut() {
    if (timeOut || !started)
        return timeOut;
    auto elapsed = std::chrono::steady_clock::now() - startTime;
    if (elapsed >= std::chrono::seconds(maxTimeSeconds)) {
        timeOut = true;
        started = false;
    }
    return timeOut;
}

// ------ SimpleMetrics ------
SimpleMetrics::SimpleMetrics() : maxDepth(0), nodesExpanded(0), tt_hit(0), tt_miss(0) {}

void SimpleMetrics::incrementNodesExpanded() {
    std::lock_guard<std::mutex> lock(mtx);
    nodesExpanded++;
}
void SimpleMetrics::reset() {
    std::lock_guard<std::mutex> lock(mtx);
    maxDepth = 0;
    nodesExpanded = 0;
    tt_hit = 0;
    tt_miss = 0;
}
void SimpleMetrics::updateMaxDepth(uint32_t depth) {
    std::lock_guard<std::mutex> lock(mtx);
    if (depth > maxDepth)
        maxDepth = depth;
}
uint32_t SimpleMetrics::getMaxDepth() const {
    return maxDepth;
}
uint64_t SimpleMetrics::getNodesExpanded() const {
    return nodesExpanded;
}
void SimpleMetrics::incrementTTMiss() {
    std::lock_guard<std::mutex> lock(mtx);
    tt_miss++;
}
void SimpleMetrics::incrementTTHit() {
    std::lock_guard<std::mutex> lock(mtx);
    tt_hit++;
}
uint32_t SimpleMetrics::getTTMiss() const {
    return tt_miss;
}
uint32_t SimpleMetrics::getTTHit() const {
    return tt_hit;
}
std::string SimpleMetrics::toString() const {
    return "Max Depth: " + std::to_string(maxDepth) + ", Nodes Expanded: " + std::to_string(nodesExpanded) +
           ", TT Miss: " + std::to_string(tt_miss) + ", TT Hit: " + std::to_string(tt_hit);
}