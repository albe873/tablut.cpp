// new_test.cpp
// various tests for debug

#include <iostream>
#include <string>
#include <chrono>

#include <tablut/game.h>
#include <tablut/customSearch.h>

using namespace std;


int main (int argc, char **argv) {
    Piece pieces[9][9] = {
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Black, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty},
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty, Piece::White, Piece::Black, Piece::Black},
        {Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
        {Piece::Black, Piece::Black, Piece::White, Piece::White, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty},
        {Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black},
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::White, Piece::Empty, Piece::Empty, Piece::King, Piece::Black},
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Empty},
        {Piece::Empty, Piece::Empty, Piece::Empty, Piece::Black, Piece::Black, Piece::Black, Piece::Empty, Piece::Empty, Piece::Empty}
    };
    
    auto state = State(pieces, Turn::White);
    std::cout << state.boardString() << std::endl;

    int maxTime = (argc > 1) ? atoi(argv[1]) : 5;

    auto start = chrono::high_resolution_clock::now();
    Game game = Game(State(), Action::getActions, Result::applyAction, Heuristics::getHeuristics, 
                    Heuristics::min, Heuristics::max, Heuristics::unknown);

    cout << "Finding best move..." << endl;
    
    
    // search
    auto search = CustomSearch<State, Move, Turn, int>(game, 3, maxTime);
    auto result = search.makeDecision(state);
    Move move = result.first;
    
    // metrics
    cout << "Metrics: " << search.getMetrics() << endl;
    auto bestValue = Heuristics::getHeuristics(state, state.getTurn());
    cout << "Best move found, value: " << to_string(bestValue) << " Playing for "<< result.second << endl;

    // Print the selected move
    cout << "Selected move from: [" << to_string(move.getFrom().x) << "," << to_string(move.getFrom().y) 
    << "] to: [" << to_string(move.getTo().x) << "," << to_string(move.getTo().y) << "]" << endl;

    // time taken
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    cout << "Time taken to find best move: " << duration.count() << " ms" << endl;

    state = Result::applyAction(state, move);
    std::cout << state.boardString() << std::endl;
    std::cout << std::to_string( (int) state.getTurn()) << std::endl;




    // second move
    auto search2 = CustomSearch<State, Move, Turn, int>(game, 3, maxTime);
    //auto search2 = IteDeepAlphaBetaSearch<State, Move, Turn, int>(game, Heuristics::min, Heuristics::max, maxTime);
    move = search2.makeDecision(state).first;
    cout << "Metrics: " << search2.getMetrics() << endl;
    bestValue = Heuristics::getHeuristics(state, state.getTurn());
    cout << "Best move found, value: " << to_string(bestValue) << endl;
    cout << "Selected move from: [" << to_string(move.getFrom().x) << "," << to_string(move.getFrom().y)
    << "] to: [" << to_string(move.getTo().x) << "," << to_string(move.getTo().y) << "]" << endl;
    state = Result::applyAction(state, move);
    std::cout << state.boardString() << std::endl;
    std::cout << std::to_string( (int) state.getTurn()) << std::endl;
}