#pragma once

#include "board.hpp"
#include "move_generator.hpp"
#include <string>

// Returns a null move if the given move is not legal
inline Move findMove(Board& board, const std::string& name) {
    for (Move move : MoveGenerator::generateLegalMoves(board)) {
        if (move.toString() == name) return move;
    }
    return {};
}
