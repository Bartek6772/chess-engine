#include "board.hpp"
#include "evaluation.hpp"
#include <gtest/gtest.h>

namespace {

// Flips the board vertically and swaps colors, so it is the same position for the other side
Board mirror(const Board& board) {
    Board mirrored;
    for (int i = 0; i < BoardSize; i++) {
        Piece piece = board.square(Square(i));
        if (piece == Pieces::None) continue;
        mirrored.addPiece(Square(i ^ 56), Piece(piece.type(), Piece::flipColor(piece.color())));
    }
    // A new board has white to move, null move passes the turn to black
    if (board.whiteToMove()) mirrored.makeNullMove();
    return mirrored;
}

} // namespace

TEST(Evaluation, StartPositionIsEqual) {
    Board board;
    board.loadStartPos();
    EXPECT_EQ(Evaluation::evaluate(board), 0);
}

TEST(Evaluation, IsSymmetric) {
    for (const char* fen : {
             "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
             "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
             "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
         }) {
        Board board;
        ASSERT_TRUE(board.loadFEN(fen)) << fen;
        EXPECT_EQ(Evaluation::evaluateRelative(board), Evaluation::evaluateRelative(mirror(board)))
            << fen;
    }
}
