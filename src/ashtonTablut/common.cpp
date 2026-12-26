// common.cpp

#include "tablut/common.h"

// Move
// --- Constructor ---
Move::Move() = default;
Move::Move(cord from, cord to) : from(from), to(to) {}

// --- Getters ---
cord Move::getFrom() const { return from; }
cord Move::getTo() const { return to; }

// --- Utilities ---
cord Move::calculateNewCord(const cord& start, const cord& direction) {
    return cord(start.x + direction.x, start.y + direction.y);
}

std::string Move::toString() const {
    return "Move from (" + std::to_string(from.x) + ", " + std::to_string(from.y) + 
        ") to (" + std::to_string(to.x) + ", " + std::to_string(to.y) + ")";
}

// --- Operators ---
bool Move::operator==(const Move& other) const {
    return from == other.from && to == other.to;
}
bool Move::equals(const Move& other) const {
    return *this == other;
}