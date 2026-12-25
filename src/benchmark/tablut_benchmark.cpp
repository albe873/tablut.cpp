// Player1.cpp

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <getopt.h>
#include <iostream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <tablut/game.h>
#include "tablut/custom_mtd.h"
#include "depth_target_search.h"

using namespace std;

struct BenchmarkOptions {
    int timeSeconds = 10;
    int depth = 5;
    int transpositionTableSize = 2000000;
    bool timeSpecified = false;
    bool depthSpecified = false;
    bool transpositionTableSizeSpecified = false;
};

void print_usage(const char* program) {
    cerr << "Usage: " << program << " [options]\n"
         << "  (no options)       Run the search benchmark: 6 positions at depth 7\n"
         << "  -t, --time SECONDS Run a time benchmark (default: 10 seconds)\n"
         << "  -d, --depth DEPTH  Run a fixed-depth benchmark (default: 5)\n"
         << "                     If both are specified, time mode is selected\n"
         << "  -s, --tt-size SIZE Set transposition table size (default: 2000000)\n"
         << "  -h, --help         Show this help message\n"
         << "\nExamples:\n"
         << "  " << program << " --time 15\n"
         << "  " << program << " --depth 6 --tt-size 4096\n";
}

bool parse_positive_integer(const char* value, const char* option, int& result,
                            bool& specified) {
    char* end = nullptr;
    errno = 0;
    const long parsed = strtol(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' ||
        parsed < 1 || parsed > numeric_limits<int>::max()) {
        cerr << "Invalid value for " << option << ": " << value << '\n';
        return false;
    }
    result = parsed;
    specified = true;
    return true;
}

bool parse_options(int argc, char* argv[], BenchmarkOptions& options, bool& helpRequested) {
    const option longOptions[] = {
        {"time", required_argument, nullptr, 't'},
        {"depth", required_argument, nullptr, 'd'},
        {"tt-size", required_argument, nullptr, 's'},
        {"help", no_argument, nullptr, 'h'},
        {nullptr, 0, nullptr, 0}
    };

    while (true) {
        const int option = getopt_long(argc, argv, "t:d:s:h", longOptions, nullptr);
        if (option == -1)
            break;

        switch (option) {
        case 't':
            if (!parse_positive_integer(optarg, "--time", options.timeSeconds, options.timeSpecified))
                return false;
            break;
        case 'd':
            if (!parse_positive_integer(optarg, "--depth", options.depth, options.depthSpecified))
                return false;
            break;
        case 's':
            if (!parse_positive_integer(optarg, "--tt-size", options.transpositionTableSize,
                                        options.transpositionTableSizeSpecified))
                return false;
            break;
        case 'h':
            print_usage(argv[0]);
            helpRequested = true;
            return true;
        default:
            print_usage(argv[0]);
            return false;
        }
    }

    if (optind != argc) {
        cerr << "Unexpected argument: " << argv[optind] << '\n';
        print_usage(argv[0]);
        return false;
    }
    return true;
}

void time_benchmark(const Game& game, const State& state, int maxTime, int tableSize) {
    cout << "Benchmarking for " << maxTime << " seconds..." << endl;
    custom_mtd<State, Move, Turn, int> search(game, 3, maxTime, tableSize);
    auto start = chrono::high_resolution_clock::now();
    
    // search
    auto bestAction = search.makeDecision(state);

    // time taken
    auto end = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);
    cout << "Benchmark completed in " << duration.count() << " ms" << endl;

    // metrics
    SimpleMetricsResult metrics = search.getMetrics();
    cout << "  Metrics {" << metrics << "}" << endl;

    cout << endl << "--- Results ---" << endl;
    float sps = metrics.nodesExpanded / (duration.count() / 1000.0);
    float sps_m = sps / 1000000;
    cout << "millions of states per second: " << fixed << setprecision(4) << sps_m << endl;
}

void depth_benchmark(const Game& game, const State& state, int depth, int tableSize) {
    cout << "Depth Benchmarking to depth " << depth;
    cout << "..." << endl;

    depth_target_search<State, Move, Turn, int> search(game, 3, 0, tableSize);

    auto start = chrono::high_resolution_clock::now();
    search.search(state, depth);
    auto end = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);
    cout << "Depth Benchmark completed in " << duration.count() << " ms" << endl;

    // metrics
    SimpleMetricsResult metrics = search.getMetrics();
    cout << "  Metrics {" << metrics << "}" << endl;

    cout << endl << "--- Results ---" << endl;
    float sps = metrics.nodesExpanded / (duration.count() / 1000.0);
    float sps_m = sps / 1000000;
    cout << "millions of states per second: " << fixed << setprecision(4) << sps_m << endl;
    
}


void search_benchmark(const Game& game, int tableSize) {
    const int depth = 7;
    const int runs = 3;
    cout << "Search benchmark: depth " << depth << ", median of " << runs << " runs" << endl << endl;

    State state = game.getInitialState();
    depth_target_search<State, Move, Turn, int> search(game, 3, 0, tableSize);
    double totalMs = 0;         // all the runs, for the speed
    double totalMedianMs = 0;   // one median run per position
    uint64_t totalNodes = 0;

    // Apply a move, coordinates from 1 to 9
    auto play = [&state](cord from, cord to) {
        Move move({from.x - 1, from.y - 1}, {to.x - 1, to.y - 1});
        auto legal = Action::getActions(state);
        if (find(legal.begin(), legal.end(), move) == legal.end())
            throw invalid_argument("Illegal move in the benchmark: " + move.toString());
        state = Result::applyAction(state, move);
    };

    // nodes / ms / 1000 = millions of states per second
    auto statesPerSecond = [](uint64_t nodes, double ms) { return nodes / ms / 1000; };

    // Search the current position and print the median time and the speed
    auto measure = [&](const string& name) {
        vector<double> times;
        double positionMs = 0;
        uint64_t positionNodes = 0;
        uint64_t ttHit = 0, ttProbes = 0;
        for (int i = 0; i < runs; i++) {
            auto start = chrono::steady_clock::now();
            search.search(state, depth);
            auto end = chrono::steady_clock::now();
            times.push_back(chrono::duration<double, milli>(end - start).count());
            positionMs += times.back();
            const auto metrics = search.getMetrics();
            positionNodes += metrics.nodesExpanded;
            ttHit += metrics.tt_hit;
            ttProbes += metrics.tt_hit + metrics.tt_miss;
        }
        sort(times.begin(), times.end());
        totalMs += positionMs;
        totalMedianMs += times[runs / 2];
        totalNodes += positionNodes;

        cout << left << setw(16) << name
             << (state.getTurn() == Turn::White ? "White" : "Black") << right << fixed << setprecision(0)
             << setw(8) << times[runs / 2] << " ms   (min " << setw(4) << times.front() << ", max " << setw(4) << times.back() << ")   "
             << setprecision(1) << setw(6) << positionNodes / runs / 1e6 << "M nodes visited   "
             << setw(4) << 100.0 * ttHit / max<uint64_t>(ttProbes, 1) << "% TT hit   "
             << setprecision(2) << statesPerSecond(positionNodes, positionMs) << " M states/s" << endl;
    };

    // Moves of a real game: the AI against itself, 10 seconds per move
    measure("start");

    play({5, 3}, {8, 3}); // White
    play({6, 1}, {6, 3}); // Black
    play({5, 4}, {3, 4}); // White
    play({5, 2}, {8, 2}); // Black
    play({6, 5}, {6, 6}); // White
    play({9, 4}, {6, 4}); // Black
    play({7, 5}, {7, 6}); // White
    play({8, 5}, {8, 4}); // Black
    play({5, 6}, {4, 6}); // White
    measure("opening");

    play({1, 4}, {2, 4}); // Black
    play({4, 5}, {4, 4}); // White
    play({5, 8}, {7, 8}); // Black
    play({5, 7}, {7, 7}); // White
    play({4, 9}, {4, 7}); // Black
    play({4, 6}, {4, 5}); // White
    play({8, 4}, {8, 3}); // Black
    play({6, 6}, {3, 6}); // White
    play({2, 4}, {2, 3}); // Black
    measure("early mid-game");

    play({4, 5}, {4, 6}); // White
    play({6, 4}, {6, 7}); // Black
    play({4, 4}, {4, 5}); // White
    play({9, 6}, {9, 7}); // Black
    play({4, 5}, {4, 3}); // White
    play({9, 7}, {8, 7}); // Black
    play({4, 6}, {4, 5}); // White
    play({8, 2}, {8, 1}); // Black
    play({7, 6}, {7, 4}); // White
    measure("mid-game");

    play({5, 1}, {5, 4}); // Black
    play({4, 3}, {4, 4}); // White
    play({8, 1}, {8, 2}); // Black
    play({4, 4}, {4, 3}); // White
    play({5, 9}, {5, 6}); // Black
    play({4, 3}, {5, 3}); // White
    play({2, 3}, {4, 3}); // Black
    play({7, 4}, {4, 4}); // White
    play({7, 8}, {7, 2}); // Black
    measure("late mid-game");

    play({4, 5}, {4, 6}); // White
    play({4, 3}, {3, 3}); // Black
    play({4, 6}, {4, 5}); // White
    play({1, 6}, {1, 7}); // Black
    play({4, 5}, {4, 6}); // White
    play({1, 7}, {3, 7}); // Black
    play({4, 4}, {4, 5}); // White
    play({6, 7}, {6, 4}); // Black
    play({4, 5}, {4, 4}); // White
    measure("endgame");

    cout << endl << "Total time (sum of medians):   " << setprecision(0)
         << totalMedianMs << " ms (lower is better)" << endl;
    cout << "Millions of states per second: " << setprecision(2)
         << statesPerSecond(totalNodes, totalMs) << " (higher is better)" << endl;
}


int main(int argc, char* argv[]) {
    BenchmarkOptions options;
    bool helpRequested = false;
    if (!parse_options(argc, argv, options, helpRequested))
        return 1;
    if (helpRequested)
        return 0;

    // default team: white
    Turn team = Turn::White;

    cout << "|------------------------|" << endl;
    cout << "|=-- Tablut Benchmark --=|" << endl;
    cout << "|------------------------|" << endl;
    cout << endl;

    Game game = Game(State(), 
                     Action::getActions, 
                     Result::applyAction, 
                     Heuristics::getHeuristics, 
                     Heuristics::min, Heuristics::max, Heuristics::unknown);

    State state = game.getInitialState();

    if (options.timeSpecified)
        time_benchmark(game, state, options.timeSeconds, options.transpositionTableSize);
    else if (options.depthSpecified)
        depth_benchmark(game, state, options.depth, options.transpositionTableSize);
    else
        search_benchmark(game, options.transpositionTableSize);
    return 0;
}
