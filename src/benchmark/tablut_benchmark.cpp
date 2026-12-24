// Player1.cpp

#include <cerrno>
#include <cstdlib>
#include <getopt.h>
#include <iostream>
#include <iomanip>
#include <limits>
#include <string>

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
         << "  -t, --time SECONDS Run a time benchmark (default: 10 seconds)\n"
         << "  -d, --depth DEPTH  Run a fixed-depth benchmark (default: 5)\n"
         << "                     If both are specified, time mode is selected\n"
         << "  -s, --tt-size SIZE Set transposition table size (default: 1024)\n"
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
    cout << "Search Benchmarking..." << endl;

    // --- 1 ---
    // First depth benchmark with d=7 from initial state
    State state = game.getInitialState();
    depth_target_search<State, Move, Turn, int> search(game, 3, 0, tableSize);
    auto s1 = chrono::high_resolution_clock::now();
    search.search(state, 7);
    auto e1 = chrono::high_resolution_clock::now();
    // get metrics
    SimpleMetricsResult metrics1 = search.getMetrics();

    // --- 2 ---
    // Second depth benchmark with d=7 from a mid-game arbitrary state
    // Apply some moves to reach a mid-game state
    state.movePiece({3, 5}, {3, 4}); // White
    state.setTurn(Turn::Black);
    state.movePiece({5, 2}, {3, 2}); // Black
    state.setTurn(Turn::White);
    state.movePiece({4, 5}, {4, 3}); // White
    state.setTurn(Turn::Black);
    state.movePiece({3, 2}, {3, 3}); // Black
    state.setTurn(Turn::White);
    state.movePiece({3, 4}, {3, 8}); // White
    state.setTurn(Turn::Black);
    state.movePiece({2, 5}, {2, 7}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 5}, {7, 6}); // White
    state.setTurn(Turn::Black);
    state.movePiece({4, 9}, {3, 9}); // Black
    state.setTurn(Turn::White);
    state.movePiece({3, 8}, {3, 6}); // White
    

    // search
    auto s2 = chrono::high_resolution_clock::now();
    search.search(state, 7);
    auto e2 = chrono::high_resolution_clock::now();
    // get metrics
    SimpleMetricsResult metrics2 = search.getMetrics();


    // --- 3 ---
    // Third search to end game
    // Apply some moves to reach an end-game state
    state.setTurn(Turn::Black);
    state.movePiece({2, 7}, {3, 7}); // Black
    state.setTurn(Turn::White);
    state.movePiece({6, 5}, {6, 3}); // White
    state.setTurn(Turn::Black);
    state.movePiece({3, 3}, {3, 5}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 6}, {6, 6}); // White
    state.setTurn(Turn::Black);
    state.movePiece({5, 8}, {7, 8}); // Black
    state.setTurn(Turn::White);
    state.movePiece({6, 6}, {6, 7}); // White
    state.setTurn(Turn::Black);
    state.movePiece({1, 6}, {4, 6}); // Black
    state.setTurn(Turn::White);
    state.movePiece({6, 3}, {6, 6}); // White
    state.setTurn(Turn::Black);
    state.movePiece({3, 5}, {3, 2}); // Black
    state.setTurn(Turn::White);
    state.movePiece({5, 3}, {7, 3}); // White
    state.setTurn(Turn::Black);
    state.movePiece({5, 1}, {3, 1}); // Black
    state.setTurn(Turn::White);
    state.movePiece({5, 5}, {5, 4}); // White
    state.setTurn(Turn::Black);
    state.movePiece({9, 6}, {7, 6}); // Black
    state.setTurn(Turn::White);
    state.movePiece({4, 3}, {6, 3}); // White
    state.setTurn(Turn::Black);
    state.movePiece({8, 5}, {8, 7}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 3}, {7, 4}); // White
    state.setTurn(Turn::Black);
    state.movePiece({4, 1}, {4, 3}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 4}, {7, 2}); // White
    state.setTurn(Turn::Black);
    state.movePiece({9, 4}, {7, 4}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 2}, {7, 3}); // White
    state.setTurn(Turn::Black);
    state.movePiece({1, 4}, {4, 4}); // Black
    state.setTurn(Turn::White);
    state.movePiece({7, 3}, {7, 2}); // White
    state.setTurn(Turn::Black);
    state.movePiece({4, 3}, {5, 3}); // Black
    state.setTurn(Turn::White);
    state.movePiece({6, 3}, {6, 4}); // White

    // search
    auto s3 = chrono::high_resolution_clock::now();
    search.makeDecision(state);
    auto e3 = chrono::high_resolution_clock::now();

    // get metrics
    SimpleMetricsResult metrics3 = search.getMetrics();

    // calculate results
    auto duration1 = chrono::duration_cast<chrono::milliseconds>(e1 - s1);
    auto duration2 = chrono::duration_cast<chrono::milliseconds>(e2 - s2);
    auto duration3 = chrono::duration_cast<chrono::milliseconds>(e3 - s3);

    // print results
    cout << "Depth Benchmark 1 completed in " << duration1.count() << " ms" << endl;
    cout << "Depth Benchmark 2 completed in " << duration2.count() << " ms" << endl;
    cout << "Depth Benchmark 3 completed in " << duration3.count() << " ms" << endl;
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

    if (options.timeSpecified || !options.depthSpecified)
        time_benchmark(game, state, options.timeSeconds, options.transpositionTableSize);
    else
        depth_benchmark(game, state, options.depth, options.transpositionTableSize);
    return 0;
}
