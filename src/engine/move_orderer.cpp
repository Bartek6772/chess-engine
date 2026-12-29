#include "move_orderer.hpp"
#include "board.hpp"
#include "evaluation.hpp"
#include "move.hpp"
#include "move_list.hpp"
#include "pieces.hpp"
#include "square.hpp"
#include <cstdint>

ScoredMoveList MoveOrderer::scoreMoves(
    const Board& board, const MoveList& moves, Move pv_move, const Killers& killers) {

    auto mvv_lva = [&](const Move& move) -> int {
        Square from = move.from();
        Square to = move.to();

        int attacker_value = Evaluation::getPieceValue(board.square(from));
        int victim_value = 0;

        if (move.type() == MoveType::EnPassant) {
            victim_value = Evaluation::PawnValue;
        } else {
            victim_value = Evaluation::getPieceValue(board.square(to));
        }

        return victim_value - attacker_value / 10;
    };

    ScoredMoveList scoredMoves;

    constexpr int PV_MOVE = 30'000;
    constexpr int QUEEN_PROMOTION = 29'000;
    constexpr int CAPTURE = 27'000; // [26'000, 28'000]
    constexpr int MINOR_PROMOTION = 24'000;
    constexpr int KILLER_1 = 23'000;
    constexpr int KILLER_2 = 22'000;
    constexpr int COUNTER_MOVE = 21'000;
    constexpr int QUIET = 10'000; // [0, 20'000]

    using MoveType::PromotionQueen;

    Move response;
    if (board.historySize() > 0) {
        Move previous_move = board.lastMove();
        response = counter_moves.get(previous_move);
    }

    for (const Move& move : moves) {
        uint16_t score = [&]() {
            // clang-format off
            if (move == pv_move)               return PV_MOVE;
            if (move.type() == PromotionQueen) return QUEEN_PROMOTION;
            if (board.isCapture(move))        return CAPTURE + mvv_lva(move);
            if (move == killers[0])            return KILLER_1;
            if (move == killers[1])            return KILLER_2;
            if (move == response)              return COUNTER_MOVE;
            if (move.isPromotion())            return MINOR_PROMOTION;
            return QUIET + history_table.get(move, board.colorToMove());
            // clang-format on
        }();

        scoredMoves.push({ move, score });
    }
    return scoredMoves;
}

void MoveOrderer::onBetaCutoff(
    const Board& board, Move move, const MoveList& failed_quiets, int ply, int remaining_depth) {

    if (board.isCapture(move)) return;

    killer_moves[ply][1] = killer_moves[ply][0];
    killer_moves[ply][0] = move;

    Piece::Color color = board.colorToMove();
    history_table.reward(remaining_depth, move, color);
    for (Move failed_move : failed_quiets) {
        history_table.penaltise(remaining_depth, failed_move, color);
    }

    if (ply > 0) {
        Move previous_move = board.lastMove();
        counter_moves.update(previous_move, move);
    }
}