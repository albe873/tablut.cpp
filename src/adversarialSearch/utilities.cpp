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
SimpleMetrics::SimpleMetrics() : metrics() {}

void SimpleMetrics::incrementNodesExpanded() {
    std::lock_guard<std::mutex> lock(mtx);
    metrics.nodesExpanded++;
}
void SimpleMetrics::reset() {
    std::lock_guard<std::mutex> lock(mtx);
    metrics.maxDepth      = 0;
    metrics.nodesExpanded = 0;
    metrics.tt_hit        = 0;
    metrics.tt_miss       = 0;
}
void SimpleMetrics::updateMaxDepth(uint32_t depth) {
    std::lock_guard<std::mutex> lock(mtx);
    if (depth > metrics.maxDepth)
        metrics.maxDepth = depth;
}
void SimpleMetrics::incrementTTMiss() {
    std::lock_guard<std::mutex> lock(mtx);
    metrics.tt_miss++;
}
void SimpleMetrics::incrementTTHit() {
    std::lock_guard<std::mutex> lock(mtx);
    metrics.tt_hit++;
}
uint32_t SimpleMetrics::getMaxDepth() const {
    return metrics.maxDepth;
}
uint64_t SimpleMetrics::getNodesExpanded() const {
    return metrics.nodesExpanded;
}
uint32_t SimpleMetrics::getTTMiss() const {
    return metrics.tt_miss;
}
uint32_t SimpleMetrics::getTTHit() const {
    return metrics.tt_hit;
}
SimpleMetricsResult SimpleMetrics::getMetricsResult() const {
    return metrics;
}



std::string SimpleMetricsResult::toString() const {
    return "Max Depth: " + std::to_string(maxDepth) + ", Nodes Expanded: " + std::to_string(nodesExpanded) +
           ", TT Miss: " + std::to_string(tt_miss) + ", TT Hit: " + std::to_string(tt_hit);
}
std::ostream& operator<<(std::ostream& os, const SimpleMetricsResult& s) {
    return os << s.toString();
}