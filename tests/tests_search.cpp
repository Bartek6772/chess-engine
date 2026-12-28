#include "board.hpp"
#include "searcher.hpp"
#include "transposition_table.hpp"
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>

namespace {

constexpr int MATE = 30'000;
constexpr int MATE_THRESHOLD = 29'000;
constexpr int TIME_LIMIT = 30'000;

SearchResult search(const std::string& fen, int depth) {
    Board board;
    EXPECT_TRUE(board.loadFEN(fen)) << fen;

    // Transposition table is shared, results of other searches could affect this one
    TranspositionTable table{ 10 };
    Searcher searcher(board, table);
    return searcher.findBestMove(depth, TIME_LIMIT);
}

} // namespace

TEST(Search, MateInOne) {
    SearchResult result = search("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", 3);

    EXPECT_EQ(result.best_move.toString(), "a1a8");
    EXPECT_EQ(result.score, MATE - 1);
}

TEST(Search, MateInTwo) {
    // 1. Ra7 Kg8 2. Rb8#
    SearchResult result = search("7k/8/8/8/8/8/R7/1R4K1 w - - 0 1", 5);

    EXPECT_EQ(result.score, MATE - 3);
}

TEST(Search, StalemateIsDraw) {
    SearchResult result = search("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 2);

    EXPECT_TRUE(result.best_move.isNull());
    EXPECT_EQ(result.score, 0);
}

// Quiescence search used to return mate when checked side had no captures
TEST(Search, NoFalseMate) {
    const std::string fen = "8/3P4/n4Pk1/2bb2B1/1Pq5/1R5n/7K/4r3 b - - 0 1";

    for (int depth = 1; depth <= 2; depth++) {
        EXPECT_LT(std::abs(search(fen, depth).score), MATE_THRESHOLD) << "depth " << depth;
    }
}

// SEE does not support en passant, so calling it there triggers an assert.
// The assert is the actual check, so this test is only useful in the debug preset.
TEST(Search, EnPassantInQuiescence) {
    for (int depth = 1; depth <= 4; depth++) {
        SearchResult result = search("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1", depth);
        EXPECT_FALSE(result.best_move.isNull()) << "depth " << depth;
    }
}
