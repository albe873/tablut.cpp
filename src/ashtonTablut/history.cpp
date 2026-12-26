// history.cpp

#include "tablut/history.h"

void History::push_back(int hash) {
    if (count == maxRecent) {
        older.insert(older.end(), recent, recent + maxRecent);
        count = 0;
    }
    recent[count] = hash;
    count++;
}

void History::clear() {
    count = 0;
    older.clear();
}

bool History::empty() const {
    return count == 0;
}

// A draw needs the same board AND the same player to move (like the server).
// The turn changes at every move, so only the positions 2, 4, 6... moves ago can match
bool History::isLastRepeated() const {
    const int last = count - 1;
    for (int i = last - 2; i >= 0; i -= 2)
        if (recent[i] == recent[last])
            return true;
    for (int i = last % 2; i < older.size(); i += 2)
        if (older[i] == recent[last])
            return true;
    return false;
}

std::vector<int> History::toVector() const {
    std::vector<int> all = older;
    all.insert(all.end(), recent, recent + count);
    return all;
}
