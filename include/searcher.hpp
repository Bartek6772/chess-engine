#pragma once

#include "board.hpp"
#include "constants.hpp"
#include "move_orderer.hpp"
#include "transposition_table.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <vector>

// TODO: Consider merging those two:
struct SearchStats {
    unsigned long long nodes = 0;
    unsigned long long quiescence_nodes = 0;
    unsigned long long beta_cutoffs = 0;
    unsigned long long nodes_per_second = 0;
    unsigned long long mln_nodes_per_second = 0;
    long time_ms = 0;
    int depth = 0;
    int quienscence_depth = 0;
};

struct SearchInfo {
    int depth;
    int seldepth;
    int score;
    long time_ms;
    unsigned long long nodes;
    unsigned long long nps;
};

struct SearchResult {
    Move best_move;
    std::vector<Move> pv;
    SearchStats stats;
    int score;
};

class Searcher {
public:
    Searcher(Board board, TranspositionTable& tt) : board(board), table(tt){};
    SearchResult findBestMove(int depth, int time);

    void stop();

    using InfoCallback = std::function<void(const SearchInfo&)>;

    void onInfo(InfoCallback callback) {
        info_callback = std::move(callback);
    }

private:
    Board board;
    SearchStats stats;
    std::atomic<bool> stop_search = false;
    bool info = false;

    std::chrono::time_point<std::chrono::steady_clock> start_point;
    int time_limit = 0;

    enum NodeType { ROOT, PV, NON_PV };

    int quiescence(int alpha, int beta, int ply, int reached_depth);
    template <NodeType>
    int negamax(int depth, int ply, int alpha, int beta);

    long searchTime();
    bool shouldStop();
    void reportInfo(int depth, int score, long time);

    InfoCallback info_callback;
    TranspositionTable& table;

    struct PVLine {
        int count = 0;
        std::array<Move, MaxEnginePLY + 1> moves;

        void push(const Move& move) {
            moves[count++] = move;
        }
        void clear() {
            count = 0;
        }

        void insert(const PVLine& other) {
            std::memcpy(&moves[1], other.moves.data(), other.count * sizeof(Move));
            count = other.count + 1;
        }
    };

    std::array<PVLine, MaxEnginePLY + 1> pv_table;
    MoveOrderer move_orderer{};
};