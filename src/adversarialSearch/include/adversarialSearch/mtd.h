// mtd.h

#include <set>
#ifdef _OPENMP
#include <omp.h>
#endif
#include <algorithm>
#include <numeric>
#include <vector>
#include <atomic>
#include <mutex>

#include "vgame.h"
#include "utilities.h"
#include "t_table.h"
#include "quiescence.h" // Include if quiescence search is used

#ifndef MTD_H
#define MTD_H

using namespace std;

// Metrics are disabled by default
// they can be enabled by defining ENABLE_METRICS in this file: #define ENABLE_METRICS
// or (preferred way) by passing -DENABLE_METRICS to the compiler

template <typename S, typename A, typename P, typename U>
class mtd {

protected:
    const VGame<S, A, P, U>& game;
    std::atomic<bool> hEvalUsed;
    int currentDepthLimit;
    int startDepthLimit;
    std::atomic<U> rootBest; // Best score at current depth, shared by all root moves
    Timer timer;
    SimpleMetrics metrics;
    t_table<U> table;
    Quiescence<S, A, P, U> quiescence;

    void inline updateMiss() {
        #ifdef ENABLE_METRICS
            metrics.incrementTTMiss();
        #endif
    }
    void inline updateHit() {
        #ifdef ENABLE_METRICS
            metrics.incrementTTHit();
        #endif
    }
    void inline updateMetrics(int depth) {
        #ifdef ENABLE_METRICS
            metrics.updateMaxDepth(depth);
            metrics.incrementNodesExpanded();
        #endif
    }

    S getChildState(const S& state, const vector<A>& actions, vector<S>& states,int idx) {
        if (states.empty())
            return game.getResult(state, actions[idx]);     // compute child state if not already present
        else
            return std::move(states[idx]);                  // already computed, only move it (to avoid copy)
    }


    // --- Parallel search of the children ---

    static const int splitDepth = 4; // below this depth the children are not worth splitting between threads

    // A node whose children are being searched by more threads
    struct SplitPoint {
        const SplitPoint* parent;
        std::atomic<bool> stop{false}; // true when a child causes a cutoff
    };
    static inline thread_local const SplitPoint* currentSplit = nullptr; // the split this thread is working for

    // True if the current work is useless: a cutoff was found in this split or in one above it
    static bool isStopped() {
        for (auto split = currentSplit; split != nullptr; split = split->parent) {
            if (split->stop.load(std::memory_order_relaxed))
                return true;
        }
        return false;
    }

    static bool canSplit(int depth) {
        #ifdef _OPENMP
            return depth >= splitDepth && omp_get_num_threads() > 1;
        #else
            return false;
        #endif
    }

    // Search all the children after the first one in parallel, updates value and bestIndex
    void searchBrothers(const S& state, P& player, const vector<A>& actions, const vector<int>& order, vector<S>& states,
                        U alpha, U beta, int depth, bool maximizingPlayer, U& value, int& bestIndex) {
        #ifdef _OPENMP
        SplitPoint split{currentSplit};
        std::atomic<int> next{1}; // next child to search, the first is already done
        std::mutex resultMutex;
        const int size = order.size();
        const int tasks = min(omp_get_num_threads(), size - 1);

        #pragma omp taskgroup
        for (int t = 0; t < tasks; t++) {
            #pragma omp task default(shared)
            {
                const SplitPoint* previous = currentSplit;
                currentSplit = &split;

                for (int k = next++; k < size && !isStopped(); k = next++) {
                    const int i = order[k];
                    S newState = getChildState(state, actions, states, i);
                    U childValue = alphaBeta(newState, player, alpha, beta, depth - 1, !maximizingPlayer);

                    std::lock_guard<std::mutex> lock(resultMutex);
                    if (isStopped())
                        break; // childValue is not complete

                    const bool better = maximizingPlayer ? childValue > value : childValue < value;
                    if (better) {
                        value = childValue;
                        bestIndex = i;
                    }
                    const bool cutoff = maximizingPlayer ? value >= beta : value <= alpha;
                    if (cutoff) {
                        onCutoff(actions[i], depth, maximizingPlayer);
                        split.stop = true;
                    }
                }
                currentSplit = previous;
            }
        }
        #endif
    }


    // --- Virtual functions (can be overridden by derived classes) ---

    // Alpha-beta with memory search function
    virtual U alphaBeta(S& state, P& player, U alpha, U beta, int depth, bool maximizingPlayer) {
        updateMetrics(currentDepthLimit - depth);

        if (game.isTerminal(state))
            return evalTerminal(state, player, currentDepthLimit - depth);

        if (timer.isTimeOutApprox() || isStopped())
            return maximizingPlayer ? game.util_min : game.util_max; // Return worst score on timeout

        if (depth == 0) {
            // Quiescence search
            // if (maximizingPlayer)
            //     return quiescence.qMax(game, state, player, alpha, beta, 2);
            // else
            //     return quiescence.qMin(game, state, player, alpha, beta, 2);
            
            // normal evaluation function
            return eval(state, player);
        }

        // Check transposition table
        int best_action_index = 0; // Hint for move ordering
        auto hash = state.hash();
        auto flag = entry_type::exact;
        auto value = table.probe(hash, alpha, beta, depth, best_action_index);
        if (value != game.util_unknown) {
            updateHit();
            return value;
        }
        updateMiss();

        const auto actions = game.getActions(state);
        vector<S> states; // child states, created by orderActions
        const auto order = orderActions(state, actions, player, depth, best_action_index, states);
        int current_best_action_index = 0;

        // Enhanced Transposition Cutoff
        if (depth >= 3) {
            for (const auto& child : states) {
                int unused = 0;
                value = table.probe(child.hash(), alpha, beta, depth - 1, unused);

                if (value == game.util_unknown)
                    continue; // No entry in ttable
                bool cutoff = maximizingPlayer ? value >= beta : value <= alpha;
                if (cutoff) {
                    updateHit();
                    return value; // Cutoff based on child in transposition table
                }
            }
        }

        // Main alpha-beta search loop
        if (maximizingPlayer) {
            value = game.util_min;
            U current_alpha = alpha;
            for (int i : order) {
                S newState = getChildState(state, actions, states, i);
                U childValue = alphaBeta(newState, player, current_alpha, beta, depth - 1, !maximizingPlayer);

                if (childValue > value) {
                    value = childValue;
                    current_best_action_index = i;
                }

                if (value >= beta) { // Beta cutoff
                    onCutoff(actions[i], depth, maximizingPlayer);
                    flag = entry_type::l_bound;
                    break;
                }

                current_alpha = max(current_alpha, value);

                if (canSplit(depth)) { // no cutoff from the first child: search the others in parallel
                    searchBrothers(state, player, actions, order, states, current_alpha, beta, depth, true, value, current_best_action_index);
                    break;
                }
            }
            if (value > alpha && value < beta) // Check if it's an exact value within the original window
                flag = entry_type::exact;
            else if (value <= alpha) // Value is <= original alpha (Fail Low equivalent for Max node)
                flag = entry_type::u_bound; // Store as upper bound (unlikely)
            else
                flag = entry_type::l_bound; // Beta cutoff
        
        
        } else { // Minimizing player
            value = game.util_max;
            U current_beta = beta;

            for (int i : order) {
                S newState = getChildState(state, actions, states, i);
                U childValue = alphaBeta(newState, player, alpha, current_beta, depth - 1, !maximizingPlayer);

                if (childValue < value) {
                    value = childValue;
                    current_best_action_index = i;
                }

                if (value <= alpha) { // Alpha cutoff
                    onCutoff(actions[i], depth, maximizingPlayer);
                    flag = entry_type::u_bound;
                    break;
                }

                current_beta = min(current_beta, value);

                if (canSplit(depth)) { // no cutoff from the first child: search the others in parallel
                    searchBrothers(state, player, actions, order, states, alpha, current_beta, depth, false, value, current_best_action_index);
                    break;
                }
            }
            if (value > alpha && value < beta) // Check if it's an exact value within the original window
                flag = entry_type::exact;
            else if (value >= beta) // Value is >= original beta (Fail High equivalent for Min node)
                flag = entry_type::l_bound; // Store as lower bound
            else
                flag = entry_type::u_bound; // Alpha cutoff
        }

        if (isStopped())
            return value; // incomplete search, do not save it

        table.insert(hash, flag, value, depth, current_best_action_index);
        return value;
    }

    virtual void incrementDepthLimit() {
        this->currentDepthLimit++;
        rootBest = game.util_min; // Reset root best for new depth
    }

    virtual bool isSignificantlyBetter(const U& newUtility, const U& bestUtility) {
        return false;
    }

    virtual bool hasSafeWinner(const U& resultUtility, int depth) {
        return resultUtility <= game.util_min || resultUtility >= game.util_max;
    }

    virtual U eval(const S& state, const P& player) {
        markEvalUsed();
        return game.getUtility(state, player);
    }

    virtual U evalTerminal(const S& state, const P& player, const int& distance) {
        return game.getUtility(state, player);
    }

    // Returns the order to search the actions, as indexes of "actions".
    // If the child states are created to choose the order, they are left in "states": states[i] is the child of actions[i]
    virtual vector<int> orderActions(const S& state, const vector<A>& actions, const P& player,
                                     int depth, int hint, vector<S>& states) {
        vector<int> order(actions.size());
        std::iota(order.begin(), order.end(), 0);
        if (hint > 0 && hint < order.size())
            std::swap(order[0], order[hint]);
        return order;
    }

    virtual void onCutoff(const A& action, int depth, bool maximizingPlayer) {
    }

    void markEvalUsed() {
        if (!hEvalUsed.load(std::memory_order_relaxed))
            hEvalUsed.store(true, std::memory_order_relaxed);
    }


    U mtdfSearch(S& state, P& player, U guess, int depth) {
        U g = guess;
        U beta;
        U upperBound = game.util_max;
        U lowerBound = game.util_min;

        while (lowerBound < upperBound) {
            const U best = rootBest;
            if (upperBound <= best && lowerBound < best)
                return min<U>(upperBound, best - 1); 

            // Adjust beta for zero-window search. Add 1 if g is the lower bound to avoid infinite loops with discrete utilities.
            beta = g;
            if (best > game.util_min)
                beta = best + 1;
            else if (g == lowerBound)
                beta = g + 1;
            
            // Perform zero-window search (alpha = beta - 1)
            g = alphaBeta(state, player, beta - 1, beta, depth, false);

            if (timer.isTimeOut()) {
                if (lowerBound > game.util_min && lowerBound == rootBest)
                    return lowerBound; // best known value if timeout occurs
                return game.util_unknown; // search incomplete due to timeout
            }

            // Update bounds based on the result
            if (g < beta)
                upperBound = g;
            else {
                lowerBound = g;
                #pragma omp critical(rootBest)
                rootBest = max<U>(rootBest, g);
            }
        }
        return g; // The converged value is the minimax value
    }


public:

    // Constructor
    mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds)
    : game(game), startDepthLimit(startDepth), timer(maxTimeSeconds), table(game.util_unknown),
      quiescence(game, startDepth,
                 [this](const S& s, const P& p){ return this->eval(s, p); },
                 [this](const S& s, const P& p, const int& d){ return this->evalTerminal(s, p, d); }) // Setup quiescence if used
    {}

    // Constructor with transposition table size
    mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds, int tableSize)
    : game(game), startDepthLimit(startDepth), timer(maxTimeSeconds), table(tableSize, game.util_unknown),
        quiescence(game, startDepth,
                                [this](const S& s, const P& p){ return this->eval(s, p); },
                                [this](const S& s, const P& p, const int& d){ return this->evalTerminal(s, p, d); })
    {}

    virtual pair<A, U> makeDecision(S state) {
        timer.start();
        metrics.reset();
        table.clear();

        currentDepthLimit = startDepthLimit;

        auto player = game.getPlayer(state);

        // get actions and put them in results array 
        auto actions = game.getActions(state);
        vector<actionUtility<A, U>> results;
        vector<S> states;
        for (int i : orderActions(state, actions, player, currentDepthLimit, 0, states))
            results.push_back({actions[i], game.util_min});
        if (results.empty())
            return {A(), game.getUtility(state, player)}; // No actions available

        U best_util = game.util_min;
        U first_guess = eval(state, player); // Initial guess for MTD(f)

        // Iterative Deepening Loop
        do {
            incrementDepthLimit();
            //quiescence.setSearchDepth(currentDepthLimit);
            hEvalUsed = false;

            int maxI = 0;
            auto searchRootMove = [&](int i) {

                auto& actUtil = results[i];
                auto new_state = game.getResult(state, actUtil.action);

                // Use the utility from the previous depth for this specific action as a guess,
                // falling back to the overall best guess if it's the first action or unavailable.
                U guess;
                if (currentDepthLimit > startDepthLimit + 1)
                    guess = actUtil.utility;
                else
                    guess = first_guess;

                auto value = mtdfSearch(new_state, player, guess, currentDepthLimit - 1);

                // If the search is not timed out, update the maximum index for the results vector
                if (value != game.util_unknown) {
                    #pragma omp critical
                    {
                        maxI = max(i, maxI);
                    }
                    // it's a reference, update only if in time
                    actUtil.utility = value;
                    actUtil.completed = true;
                }
                else
                    actUtil.completed = false; // incomplete 
            };

            #pragma omp parallel
            {
                #pragma omp single
                searchRootMove(0); // the best move first, to have a good rootBest for the others

                #pragma omp for schedule(dynamic, 1)
                for (int i = 1; i < results.size(); i++)
                    searchRootMove(i);
            }
            results.resize(maxI + 1);

            // Sort the results and update only if the timer is not timed out
            // or if the first two results are completed
            // else use the previous results
            if (!timer.isTimeOut() || (results.size() > 1 && results[0].completed && results[1].completed))
                std::sort(results.begin(), results.end());

            // use the best utility for the next guess
            first_guess = results[0].utility;
            
            if (hasSafeWinner(first_guess, currentDepthLimit))
                break;
            if (results.size() == 1)
                break; // only one action left, no need to continue searching
            if (isSignificantlyBetter(results[0].utility, results[1].utility))
                break;

        } while (!timer.isTimeOut() && hEvalUsed);

        return {results[0].action, results[0].utility};
    }


    SimpleMetricsResult getMetrics() const {
        return metrics.getMetricsResult();
    }
};

#endif // MTD_H