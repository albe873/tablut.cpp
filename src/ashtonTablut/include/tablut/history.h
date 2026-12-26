// history.h

#ifndef HISTORY_H
#define HISTORY_H

#include <vector>

// Hashes of the previous positions, used to find repetitions. The last one is the current position.
// The most recent are in a fixed array, so copying a State usually doesn't allocate memory.
// When the array is full, its hashes are moved to "older", so there is no limit
class History {
private:
    static const int maxRecent = 16; // must be even, see isLastRepeated()
    int recent[maxRecent] = {};
    int count = 0;           // how many places of "recent" are used
    std::vector<int> older;  // usually empty

public:
    void push_back(int hash);
    void clear();
    bool empty() const;

    bool isLastRepeated() const;
    std::vector<int> toVector() const;
};

#endif // HISTORY_H
