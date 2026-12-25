#pragma once

#include <adversarialSearch/mtd.h>
#include <algorithm>
#include <vector>
#include <iostream>

using namespace std;

template <typename S, typename A, typename P, typename U>
class custom_mtd : public mtd<S, A, P, U> {
protected:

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
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            if (hint > 0 && (a == hint) != (b == hint))
                return a == hint;
            if (values[a] != values[b])
                return descending ? values[a] > values[b] : values[a] < values[b];
            return a < b;
        });
        return order;
    }

public:
    custom_mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds)
        : mtd<S, A, P, U>(game, startDepth, maxTimeSeconds) {}

    custom_mtd(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds, int tableSize)
        : mtd<S, A, P, U>(game, startDepth, maxTimeSeconds, tableSize) {}




    pair<A, U> makeDecision(S state) override {
        this->timer.start();
        this->metrics.reset();
        this->table.clear();

        this->currentDepthLimit = this->startDepthLimit;

        auto player = this->game.getPlayer(state);

        // get actions and put them in results array 
        auto actions = this->game.getActions(state);
        vector<actionUtility<A, U>> results;

        vector<S> states;
        for (int i : orderActions(state, actions, player, this->currentDepthLimit, 0, states))
            results.push_back({actions[i], this->game.util_min});

        U best_util = this->game.util_min;
        U first_guess = this->eval(state, player); // Initial guess for MTD(f)

        // Iterative Deepening Loop
        do {
            this->incrementDepthLimit();
            this->hEvalUsed = false;

            int maxI = 0;
            #pragma omp parallel for schedule(dynamic, 1)
            for (int i = 0; i < results.size(); i++) {

                auto& actUtil = results[i];
                auto new_state = this->game.getResult(state, actUtil.action);

                // Use the utility from the previous depth for this specific action as a guess,
                // falling back to the overall best guess if it's the first action or unavailable.
                U guess;
                if (this->currentDepthLimit > this->startDepthLimit + 1)
                    guess = actUtil.utility;
                else
                    guess = first_guess;

                auto value = this->mtdfSearch(new_state, player, guess, this->currentDepthLimit - 1);

                // If the search is not timed out, update the maximum index for the results vector
                if (value != this->game.util_unknown) {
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

                // Update the new results vector with the action and its utility
            }
            results.resize(maxI + 1);

            // Sort the results and update only if the timer is not timed out
            // or if the first two results are completed
            // else use the previous results
            if (!this->timer.isTimeOut() ||
                (results.size() > 1 && results[0].completed && results[1].completed))
            {
                std::sort(results.begin(), results.end());
            }

            // Print the results for debugging purposes
            //cout << "Depth: " << this->currentDepthLimit << endl;
            //for (const auto& result : results) {
            //    cout << "Action: " << result.action.toString() << ", Utility: " << result.utility << endl;
            //}

            if (!results.empty()) {
                // save best utility
                best_util = results[0].utility;
                // use the best utility for the next guess
                first_guess = best_util;
                
                if (this->hasSafeWinner(best_util, this->currentDepthLimit))
                    break;
                if (results.size() > 1 && this->isSignificantlyBetter(results[0].utility, results[1].utility))
                    break;
                if (results.size() == 1)
                    break;
            }

        } while (!this->timer.isTimeOut() && this->hEvalUsed);

        return {results[0].action, results[0].utility};
    }

};