#pragma once

#include "board.hpp"
#include "constants.hpp"
#include "move_list.hpp"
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

    std::array<std::array<Move, 2>, MaxEnginePLY + 1> killer_moves{};
    std::chrono::time_point<std::chrono::steady_clock> start_point;
    int time_limit = 0;

    enum NodeType { ROOT, PV, NON_PV };

    int quiescence(int alpha, int beta, int ply, int reached_depth);
    template <NodeType>
    int negamax(int depth, int ply, int alpha, int beta);
    void scoreMoves(MoveList& moves, Move pv_move, int ply);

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

    struct HistoryTable {
        std::array<std::array<std::array<int, BoardSize>, BoardSize>, 2> table;
        static constexpr int MAX_VALUE = 10000;

        void clear() {
            table.fill({});
        }

        void reward(int depth, Move move, Piece::Color color) {
            int bonus = depth * depth;
            int val = table[color][move.from()][move.to()];
            table[color][move.from()][move.to()] += bonus - (val * bonus / MAX_VALUE);
        }

        void penaltise(int depth, Move move, Piece::Color color) {
            int bonus = depth * depth;
            int val = table[color][move.from()][move.to()];
            table[color][move.from()][move.to()] -= bonus + (val * bonus / MAX_VALUE);
        }

        int get(Move move, Piece::Color color) const {
            return table[color][move.from()][move.to()];
        }

        void age() {
            for (auto& color : table) {
                for (auto& from : color) {
                    for (int& score : from) {
                        score /= 2;
                    }
                }
            }
        }
    };

    struct CounterMoveHistory {
        std::array<std::array<Move, BoardSize>, BoardSize> table;

        void clear() {
            table.fill({});
        }

        void update(Move previous, Move response) {
            table[previous.from()][previous.to()] = response;
        }

        Move get(Move previous) const {
            return table[previous.from()][previous.to()];
        }
    };

    HistoryTable history_table{};
    CounterMoveHistory counter_moves{};
};