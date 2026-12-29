#pragma once

#include "board.hpp"
#include "move.hpp"
#include "move_list.hpp"
#include <array>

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

class MoveOrderer {
public:
    void onBetaCutoff(
        const Board& board, Move move, const MoveList& failed_quiets, int ply, int remaining_depth);

    ScoredMoveList score(const Board& board, const MoveList& moves, Move pv_move, int ply) {
        return scoreMoves(board, moves, pv_move, killer_moves[ply]);
    }
    ScoredMoveList scoreQuienscence(const Board& board, const MoveList& moves) {
        return scoreMoves(board, moves, Move(), {});
    }

    void clear() {
        history_table.clear();
    }

    void ageHistory() {
        history_table.age();
    }

private:
    using Killers = std::array<Move, 2>;

    std::array<Killers, MaxEnginePLY + 1> killer_moves{};
    HistoryTable history_table{};
    CounterMoveHistory counter_moves{};

    ScoredMoveList scoreMoves(
        const Board& board, const MoveList& moves, Move pv_move, const Killers& killers);
};