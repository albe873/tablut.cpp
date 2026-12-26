// zobrist.h

#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <cstdint>

// Random numbers for Zobrist hashing: the hash of a position is the XOR of the numbers of its pieces and of the turn.
// The table is created by the compiler, so there is nothing to initialize
struct Zobrist {
    int64_t piece[9][9][4] = {}; // [y][x][piece]
    int64_t turn[5] = {};

    constexpr Zobrist() {
        uint64_t seed = 0;
        for (auto& row : piece)
            for (auto& square : row)
                for (auto& value : square)
                    value = random(seed);
        for (auto& value : turn)
            value = random(seed);
    }

private:
    // splitmix64, a simple random generator that the compiler can run
    static constexpr int64_t random(uint64_t& seed) {
        seed += 0x9E3779B97F4A7C15ULL;
        uint64_t z = seed;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return static_cast<int64_t>(z ^ (z >> 31));
    }
};

inline constexpr Zobrist zobrist;

#endif // ZOBRIST_H
