#include "board.hpp"
#include "move.hpp"
#include "square.hpp"
#include "static_exchange.hpp"
#include <gtest/gtest.h>

TEST(SEE, Pos1) {
    Board board;
    Move d1d5 = Move({ 3, 0 }, { 3, 4 });
    Move d2d5 = Move({ 3, 1 }, { 3, 4 });

    board.loadFEN("7k/8/8/3p4/8/8/8/3R3K w - - 0 1");
    EXPECT_EQ(StaticExchange::SEE(d1d5, board), 100) << "1 attacker, 0 defenders";

    board.loadFEN("3r3k/8/8/3p4/8/8/8/3R3K w - - 0 1");
    EXPECT_EQ(StaticExchange::SEE(d1d5, board), -400) << "1 attacker, 1 defender";

    board.loadFEN("3r3k/8/8/3p4/8/8/3R4/3R3K w - - 0 1");
    EXPECT_EQ(StaticExchange::SEE(d2d5, board), 100) << "2 attackers, 1 defender";

    board.loadFEN("3r3k/3r4/8/3p4/8/8/3R4/3R3K w - - 0 1");
    EXPECT_EQ(StaticExchange::SEE(d2d5, board), -400) << "2 attackers, 2 defenders";
}

TEST(SEE, PawnTakesDefendedRook) {
    Board board;
    ASSERT_TRUE(board.loadFEN("3r3k/8/8/3r4/4P3/8/8/7K w - - 0 1"));
    EXPECT_EQ(StaticExchange::SEE(Move({ 4, 3 }, { 3, 4 }), board), 400);
}

TEST(SEE, QueenBehindBishop) {
    Board board;
    ASSERT_TRUE(board.loadFEN("7k/8/4p3/3p4/8/1B6/Q7/7K w - - 0 1"));
    EXPECT_EQ(StaticExchange::SEE(Move({ 1, 2 }, { 3, 4 }), board), -150);
}

TEST(SEE, KingCanNotRecaptureDefendedPiece) {
    Board board;
    ASSERT_TRUE(board.loadFEN("8/8/4k3/3p4/8/8/3R4/3R3K w - - 0 1"));
    EXPECT_EQ(StaticExchange::SEE(Move({ 3, 1 }, { 3, 4 }), board), 100);
}

TEST(SEE, PawnDoesNotDefendBackwards) {
    Board board;
    board.loadFEN("7k/8/8/4n3/3p4/8/8/4R2K w - - 0 1");
    EXPECT_EQ(StaticExchange::SEE(Move({ 4, 0 }, { 4, 4 }), board), 320);
}
