// state.h

#ifndef STATE_H
#define STATE_H

#include <vector>
#include <string>
#include <iostream>
#include <cstring>
#include <algorithm>
#include <random>

#include "common.h"
#include "history.h"

enum class Piece : unsigned char {
    Empty = 0,
    Black = 1,
    White = 2,
    King = 3
};

inline std::string toString(Piece piece);

enum class Turn {
    Black = 0,
    White = 1,
    BlackWin = 2,
    WhiteWin = 3,
    Draw = 4
};

inline std::string toString(Turn turn);

class State {
private:
    int whiteP;
    int blackP;
    cord kingPos;

    int64_t boardHash; // hash of the pieces only, without the turn
    void togglePiece(const cord& c, Piece piece);

public:
    static const int size = 9;
    Piece board[size][size];
    Turn turn;
    History hashHistory;

    // Static constants
    static const std::vector<cord> whitePieces;
    static const cord throne;
    static const bool campsMask[size][size];

    // Static methods
    static bool isThrone(const cord& c);
    static bool isCamp(const cord& c);

    // Constructor
    State();
    State(const Piece (&board)[size][size], Turn turn);
    State(const Piece (&board)[size][size], Turn turn, std::vector<int> hashHistory);

    // Getters
    const Piece (&getBoard() const)[size][size];
    Turn getTurn() const;
    void setTurn(Turn newTurn);

    // pieces
    void removePiece(const cord& c);
    void movePiece(const cord& from, const cord& to);
    //void setPiece(cord c, Piece piece);
    Piece getPiece(const cord& c) const;

    // Utilities
    bool isEmpty(const cord& c) const;

    // Heuristics Utilities
    int getWhitePieces() const;
    int getBlackPieces() const;
    cord getKingPosition() const;
    
    // State History
    bool isHistoryRepeated();
    void clearHistory();
    void setHistory(std::vector<int> history);
    std::vector<int> getHistory() const;
    void addToHistory();                       // add the current position
    void continueHistory(const State& previous); // previous history + the current position
    void recalculateHash();
    
    // Print Utilities
    std::string boardString() const;

    bool equals(const State& other) const;
    int softHash() const;
    int64_t hash() const;
};

#endif // STATE_H