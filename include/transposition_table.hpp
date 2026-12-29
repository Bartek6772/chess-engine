#pragma once

#include "move.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

constexpr inline int CLUSTER_SIZE = 4;

enum NodeFlag : uint8_t { NONE, EXACT, LOWER_BOUND, UPPER_BOUND };

struct TTEntry {
    uint16_t key = 0;         // 2
    int16_t score = 0;        // 2
    uint8_t depth = 0;        // 1
    NodeFlag flag : 2 = NONE; // 2/8
    uint8_t age : 6 = 0;      // 6/8
    Move best_move;           // 2
};

struct alignas(32) TTCluster {
    std::array<TTEntry, CLUSTER_SIZE> entries;
};

static_assert(sizeof(TTCluster) == 32);

class TranspositionTable {
private:
    std::vector<TTCluster> table;
    int size;
    int age = 0;

    inline size_t indexFrom(unsigned long long hash) const {
        return (static_cast<unsigned __int128>(hash) * size) >> 64;
    }

    inline uint16_t key16From(uint64_t hash) const {
        return static_cast<uint16_t>(hash);
    }

public:
    TranspositionTable(int size_mb) {
        constexpr int MB_TO_BYTES = 1024 * 1024;
        size = static_cast<int>((1LL * size_mb * MB_TO_BYTES) / sizeof(TTCluster));

        table.resize(size);
    }

    void newSearch() {
        age = (age + 1) % (1 << 6);
    }

    const TTEntry* get(unsigned long long hash) const {
        size_t index = indexFrom(hash);
        size_t key = key16From(hash);

        for (const auto& entry : table[index].entries) {
            if (entry.key == key && entry.flag != NONE) {
                return &entry;
            }
        }

        return nullptr;
    }

    void store(Move move, uint64_t hash, int score, int remaining_depth, NodeFlag flag) {
        size_t index = indexFrom(hash);
        uint16_t key = key16From(hash);

        TTEntry* victim = nullptr;
        int victim_value = 0;

        for (auto& entry : table[index].entries) {
            // high priority: key match or empty
            if (entry.key == key || entry.flag == NONE) {
                victim = &entry;
                break;
            }

            // low priority: age
            int age_diff = (age - entry.age) & 63;
            int keep_value = entry.depth - 4 * age_diff;

            if (!victim || keep_value < victim_value) {
                victim_value = keep_value;
                victim = &entry;
            }
        }

        *victim = {
            key,
            static_cast<int16_t>(score),
            static_cast<uint8_t>(remaining_depth),
            flag,
            static_cast<uint8_t>(age),
            move,
        };
    }

    void clear() {
        for (auto& cluster : table) {
            for (auto& entry : cluster.entries) {
                entry.flag = NONE;
            }
        }
    }

    int fillRate() const {
        int sample = std::min(size, 1000);
        int used = 0;
        for (int i = 0; i < sample; i++) {
            for (const auto& entry : table[i].entries) {
                if (entry.flag != NONE) {
                    used++;
                }
            }
        }
        return (used * 1000) / (sample * CLUSTER_SIZE);
    }
};