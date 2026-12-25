// utilities.h

#include <chrono>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <string>
#include <cstdint>
#include <atomic>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifndef UTILITIES_H
#define UTILITIES_H

class Timer {
private:
    int maxTimeSeconds;
    std::atomic<bool> timeOut;
    bool started;
    std::chrono::steady_clock::time_point startTime;

public:
    Timer(int maxTimeSeconds);
    ~Timer();

    bool start();
    void setTimeOut(bool timeOut);
    bool isTimeOut();
    bool isTimeOutApprox();
};

struct SimpleMetricsResult {
    uint32_t maxDepth      = 0;
    uint64_t nodesExpanded = 0;
    uint32_t tt_miss       = 0;
    uint32_t tt_hit        = 0;

    std::string toString() const;
    friend std::ostream& operator<<(std::ostream& os, const SimpleMetricsResult& s);
};

class SimpleMetrics {
private:
    struct alignas(64) LocalMetrics {
        SimpleMetricsResult data;
    };
    std::vector<LocalMetrics> threads;
    SimpleMetricsResult& mine();
public:
    SimpleMetrics();
    void reset();
    void incrementNodesExpanded();
    void updateMaxDepth(uint32_t depth);
    uint32_t getMaxDepth() const;
    uint64_t getNodesExpanded() const;
    
    // transposition table metrics
    uint32_t getTTMiss() const;
    uint32_t getTTHit() const;
    void incrementTTMiss();
    void incrementTTHit();

    SimpleMetricsResult getMetricsResult() const;
};

template <class A, class U>
struct actionUtility {
    A action;
    U utility;
    bool completed = true; // default value

    bool operator<(const actionUtility<A, U>& other) const {
        if (completed != other.completed)
            return completed; // unfinished moves are considered worse than finished ones
        return utility > other.utility;
    }
};

#endif // UTILITIES_H