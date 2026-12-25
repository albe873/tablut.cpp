// transpositionTable.h

#ifndef TRANSPOSITIONTABLE_H
#define TRANSPOSITIONTABLE_H

#include <stdexcept>
#include <iostream>
#include <cstdint>
#include <atomic>
#include <cstring>
#include <string>
#include <type_traits>

enum class entry_type {
    exact,
    l_bound,    // beta
    u_bound     // alpha
};

template <typename U>
struct tt_data {
    entry_type type;
    int depth;
    U score;
    int best_action_index;
};

template <typename T>
class tt_entry {
    static_assert(std::is_trivially_copyable<T>::value, "tt_entry must be trivially copyable");

    static constexpr int words = (sizeof(T) + 7) / 8; // How many 64 bit words needed for T
    std::atomic<uint64_t> key;
    std::atomic<uint64_t> data[words];

    static uint64_t checksum(uint64_t hash, const uint64_t (&w)[words]) {
        auto c = hash;
        for (int i = 0; i < words; i++) {
            c = (c ^w[i]) * 0x9E3779B97F4A7C15ULL;
            c ^= c >> 32;
        }
        return c;
    }
public:
    void store(uint64_t hash, const T& value) {
        uint64_t w[words] = {};
        std::memcpy(w, &value, sizeof(T));

        key.store(checksum(hash, w), std::memory_order_relaxed);
        for (int i = 0; i < words; i++)
            data[i].store(w[i], std::memory_order_relaxed);
    }

    bool load(uint64_t hash, T& value) const {
        uint64_t w[words];
        for (int i = 0; i < words; i++)
            w[i] = data[i].load(std::memory_order_relaxed);
        
        if (key.load(std::memory_order_relaxed) != checksum(hash, w))
            return false;

        std::memcpy(&value, w, sizeof(T));
        return true;
    }

    void clear() {
        key.store(0, std::memory_order_relaxed);
        for (auto& d : data)
            d.store(0, std::memory_order_relaxed);
    }
};

template <typename U>
class t_table {
private:
    tt_entry<tt_data<U>>* table;
    int size;
    static const int preferredSize = 200000000;
    U unknown;

    inline int get_index(int64_t hash) {
        return static_cast<uint64_t>(hash) % size;
    }

public:
    t_table(int size, U unknown) {
        this->unknown = unknown;
        this->size = size;
        if (size <= 0) {
            std::cout << "preferredSize: " << preferredSize << std::endl;
            throw std::invalid_argument("Size must be greater than 0, not " + std::to_string(size));
        }
        while (size > 0) {
            try {
                table = new tt_entry<tt_data<U>>[size];
                if (table == nullptr) {
                    std::cerr << "Failed to allocate memory for transposition table of size " << size << std::endl;
                    throw std::bad_alloc();
                }
                break;
            } catch (const std::bad_alloc&) {
                size /= 2;
            }
        }

        if (size == 0) {
            table = nullptr;
            throw std::runtime_error("Failed to allocate memory for transposition table");
        } else {
            this->size = size;
            for (int i = 0; i < size; i++)
                table[i].clear();
        }
    }

    t_table(U unknown) : t_table(t_table::preferredSize, unknown) {}

    ~t_table() {
        delete[] table;
    }


    void insert(int64_t hash, entry_type type, U score, int depth, int best_action_index) {       
        int index = get_index(hash);
        table[index].store(hash, {type, depth, score, best_action_index});
    }

    void insert(int64_t hash, entry_type type, U score, int depth) {        
        int index = get_index(hash);
        table[index].store(hash, {type, depth, score, 0}); // no best_action_index provided
    }

    U probe(int64_t hash, U alpha, U beta, int depth, int& best_action_index) {        
        int index = get_index(hash);
        tt_data<U> entry;
        if (!table[index].load(hash, entry))
            return unknown;

        if (entry.best_action_index != 0)
            best_action_index = entry.best_action_index;

        if (entry.depth >= depth) {
            
            if (entry.type == entry_type::exact)
                return entry.score;
            
            if (entry.type == entry_type::u_bound && entry.score <= alpha)
                return entry.score;
            
            if (entry.type == entry_type::l_bound && entry.score >= beta)
                return entry.score;
        }
        
        return unknown;
    }

    void clear() {
        for (int i = 0; i < size; i++)
            table[i].clear();
    }

};



#endif // TRANSPOSITIONTABLE_H