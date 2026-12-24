#pragma once

#include "tablut/custom_mtd.h"
#include <algorithm>
#include <vector>
#include <iostream>

using namespace std;

template <typename S, typename A, typename P, typename U>
class depth_target_search : public custom_mtd<S, A, P, U> {
public: 
    depth_target_search(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds)
        : custom_mtd<S, A, P, U>(game, startDepth, maxTimeSeconds) {}

    depth_target_search(const VGame<S, A, P, U>& game, int startDepth, int maxTimeSeconds, int tableSize)
        : custom_mtd<S, A, P, U>(game, startDepth, maxTimeSeconds, tableSize) {}

    void search (S state, int depth) {
        this->metrics.reset();
        this->table.clear();
        this->timer.start();

        this->currentDepthLimit = depth;

        auto player = this->game.getPlayer(state);
        
        // get actions and put them in results array 
        auto actions = this->orderActions(state, this->game.getActions(state), player, this->currentDepthLimit, 0);
        vector<actionUtility<A, U>> results;

        for (auto action : actions)
            results.push_back({action, this->game.util_min});

        U first_guess = this->eval(state, player); // Initial guess for MTD(f)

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
            if (!this->timer.isTimeOut()) {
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

            // Remove actions with utility significantly lower than the best utility
            auto best_util = results[0].utility;
            int i = 0;
            for (i = 0; i < results.size(); i++) {
                if (results[i].utility < best_util - 50)
                    break;
            }
            results.resize(i);
        }

        // Print the results for debugging purposes
        //cout << "Depth: " << this->currentDepthLimit << endl;
        //for (const auto& result : results) {
        //    cout << "Action: " << result.action.toString() << ", Utility: " << result.utility << endl;
        //}

    }
};
