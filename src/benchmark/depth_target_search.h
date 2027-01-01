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

    void search(S state, int depth) {
        this->metrics.reset();
        this->table.clear();
        this->currentDepthLimit = this->startDepthLimit;

        auto player = this->game.getPlayer(state);
        auto actions = this->game.getActions(state);
        U first_guess = this->eval(state, player);

        vector<actionUtility<A, U>> results;
        vector<S> states;
        for (int i : this->orderActions(state, actions, player, this->currentDepthLimit, 0, states))
            results.push_back({actions[i], first_guess});

        while (this->currentDepthLimit < depth) {
            this->incrementDepthLimit();

            auto searchRootMove = [&](int i) {
                auto new_state = this->game.getResult(state, results[i].action);
                // the utility of the previous depth is the guess for this one
                results[i].utility = this->mtdfSearch(new_state, player, results[i].utility, this->currentDepthLimit - 1);
            };

            #pragma omp parallel
            {
                #pragma omp single
                searchRootMove(0); // the best move first, to have a good rootBest for the others

                #pragma omp for schedule(dynamic, 1)
                for (int i = 1; i < results.size(); i++)
                    searchRootMove(i);
            }

            std::sort(results.begin(), results.end());

            // Remove actions with utility significantly lower than the best utility
            //const U limit = results[0].utility - 50;
            //while (results.back().utility < limit)
            //    results.pop_back();
        }
    }
};
