#pragma once

#include <adversarialSearch/mtd.h>
#include <algorithm>
#include <vector>

using namespace std;

template <typename S, typename A, typename P, typename U>
class custom_mtd : public mtd<S, A, P, U> {
protected:

    // How often each move (from, to) caused a cutoff for a specific player.
    // One table for each thread, so there is no need to synchronize
    struct alignas(64) CutoffCounts {
        int64_t count[2][81][81] = {};

        int64_t& get(const A& action, bool maximizingPlayer) {
            const auto from = action.getFrom();
            const auto to = action.getTo();
            return count[maximizingPlayer][from.y * 9 + from.x][to.y * 9 + to.x];
        }
    };

    #ifdef _OPENMP
        vector<CutoffCounts> cutoffCounts = vector<CutoffCounts>(omp_get_max_threads());
        CutoffCounts& myCutoffCounts() { return cutoffCounts[omp_get_thread_num()]; }
    #else
        vector<CutoffCounts> cutoffCounts = vector<CutoffCounts>(1);
        CutoffCounts& myCutoffCounts() { return cutoffCounts[0]; }
    #endif

    void onCutoff(const A& action, int depth, bool maximizingPlayer) override {
        if (depth >= 2) // lower depths are not sorted
            myCutoffCounts().get(action, maximizingPlayer) += depth * depth;
    }

    // Penalize/reward terminal states based on depth
    U evalTerminal(const S& state, const P& player, const int& distance) override {
        auto value = this->game.getUtility(state, player);
        if (value == this->game.util_max)
            return value - distance;
        else if (value == this->game.util_min)
            return value + distance;
        else {
            this->markEvalUsed();
            return value;
        }
    }

    // Safe whinner to match evalTerminal
    bool hasSafeWinner(const U& resultUtility, int depth) override {
        return resultUtility <= this->game.util_min || resultUtility >= (this->game.util_max - depth);
    }

    // Ordering actions based on heuristic values
    vector<int> orderActions(const S& state, const vector<A>& actions, const P& player,
                             int depth, int hint, vector<S>& states) override {
        if (depth < 2) // no brother ordering if depth is low
            return mtd<S, A, P, U>::orderActions(state, actions, player, depth, hint, states);

        // create the child states and their heuristic values
        vector<U> values;
        vector<int> order;
        states.reserve(actions.size());
        values.reserve(actions.size());
        order.reserve(actions.size());
        for (int i = 0; i < actions.size(); i++) {
            states.push_back(this->game.getResult(state, actions[i]));
            values.push_back(this->game.getUtility(states[i], player));
            order.push_back(i);
        }

        // hint first, then the best: highest value if it is the player's turn, lowest for the opponent
        const bool descending = player == this->game.getPlayer(state);
        CutoffCounts& cutoffs = myCutoffCounts();
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            if (hint > 0 && (a == hint) != (b == hint))
                return a == hint;
            if (values[a] != values[b])
                return descending ? values[a] > values[b] : values[a] < values[b];
            const int64_t cutoffsA = cutoffs.get(actions[a], descending);
            const int64_t cutoffsB = cutoffs.get(actions[b], descending);
            if (cutoffsA != cutoffsB)
                return cutoffsA > cutoffsB;
            return a < b;
        });
        return order;
    }

public:
    custom_mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds)
        : mtd<S, A, P, U>(game, startDepth, maxTimeSeconds) {}

    custom_mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds, int tableSize)
        : mtd<S, A, P, U>(game, startDepth, maxTimeSeconds, tableSize) {}
};