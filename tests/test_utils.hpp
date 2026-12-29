#pragma once

#include "board.hpp"
#include "move_generator.hpp"
#include <string>

// Castling rights as a bit mask of Board::Castle values
inline int castlingRights(const Board& board) {
    int rights = 0;
    for (Board::Castle castle : { Board::white_king_castle, Board::white_queen_castle,
             Board::black_king_castle, Board::black_queen_castle }) {
        if (board.canCastle(castle)) rights |= castle;
    }
    return rights;
}

// Returns a null move if the given move is not legal
inline Move findMove(Board& board, const std::string& name) {
    for (Move move : MoveGenerator::generateLegalMoves(board)) {
        if (move.toString() == name) return move;
    }
    return {};
}
