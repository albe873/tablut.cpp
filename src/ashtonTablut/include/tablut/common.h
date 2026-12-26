// common.h

#include <cstdint>
#include <vector>
#include <string>

#ifndef COMMON_H
#define COMMON_H

struct cord {
    int8_t x;
    int8_t y;

    constexpr cord(): x(0), y(0) {}
    constexpr cord(int x, int y) : x(x), y(y) {}

    constexpr bool operator==(const cord& other) const {
        return x == other.x && y == other.y;
    }
};

class Directions {
public:
    static constexpr cord UP    { 0, -1};
    static constexpr cord DOWN  { 0,  1};
    static constexpr cord LEFT  {-1,  0};
    static constexpr cord RIGHT { 1,  0};

    static constexpr cord ALL_DIRECTIONS[4] = {UP, DOWN, LEFT, RIGHT};
};

class Move {
private:
    cord from;
    cord to;
public:
    // --- Constructor ---
    Move();
    Move(cord from, cord to);
    
    // --- Getters ---
    cord getFrom() const;
    cord getTo() const;

    // --- Utilities ---
    static cord calculateNewCord(const cord& start, const cord& direction);
    std::string toString() const;

    // --- Operators ---
    bool operator==(const Move& other) const;
    bool equals(const Move& other) const;
};

#endif // COMMON_H