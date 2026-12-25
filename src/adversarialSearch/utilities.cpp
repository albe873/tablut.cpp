// utilities.cpp

#include <algorithm>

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
    }
    return timeOut;
}

bool Timer::isTimeOutApprox() {
    if (timeOut.load(std::memory_order_relaxed))
        return true;
    static thread_local unsigned tick = 0;
    return (++tick & 1023) == 0 && Timer::isTimeOut();
}

// ------ SimpleMetrics ------
#ifdef _OPENMP
SimpleMetrics::SimpleMetrics() : threads(omp_get_max_threads()) {}
SimpleMetricsResult& SimpleMetrics::mine() {
    return threads[omp_get_thread_num()].data;
}
#else
SimpleMetrics::SimpleMetrics() : threads(1) {}
SimpleMetricsResult& SimpleMetrics::mine() {
    return threads[0].data;
}
#endif

void SimpleMetrics::reset() {
    for (auto& t : threads) {
        t.data = SimpleMetricsResult();
    }
}

void SimpleMetrics::incrementNodesExpanded() {
    mine().nodesExpanded++;
}

void SimpleMetrics::incrementTTMiss() {
    mine().tt_miss++;
}

void SimpleMetrics::incrementTTHit() {
    mine().tt_hit++;
}

void SimpleMetrics::updateMaxDepth(uint32_t depth) {
    auto& m = mine();
    m.maxDepth = std::max(m.maxDepth, depth);
}

SimpleMetricsResult SimpleMetrics::getMetricsResult() const {
    SimpleMetricsResult total;
    for (const auto& t : threads) {
        total.maxDepth = std::max(total.maxDepth, t.data.maxDepth);
        total.nodesExpanded += t.data.nodesExpanded;
        total.tt_miss += t.data.tt_miss;
        total.tt_hit += t.data.tt_hit;
    }
    return total;
}


uint32_t SimpleMetrics::getMaxDepth() const {
    return getMetricsResult().maxDepth;
}
uint64_t SimpleMetrics::getNodesExpanded() const {
    return getMetricsResult().nodesExpanded;
}
uint32_t SimpleMetrics::getTTMiss() const {
    return getMetricsResult().tt_miss;
}
uint32_t SimpleMetrics::getTTHit() const {
    return getMetricsResult().tt_hit;
}



std::string SimpleMetricsResult::toString() const {
    return "Max Depth: " + std::to_string(maxDepth) + ", Nodes Expanded: " + std::to_string(nodesExpanded) +
           ", TT Miss: " + std::to_string(tt_miss) + ", TT Hit: " + std::to_string(tt_hit);
}
std::ostream& operator<<(std::ostream& os, const SimpleMetricsResult& s) {
    return os << s.toString();
}