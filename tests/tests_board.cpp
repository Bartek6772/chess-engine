#include "board.hpp"
#include "move_generator.hpp"
#include "test_utils.hpp"
#include <array>
#include <gtest/gtest.h>
#include <random>

namespace {

uint64_t computeHash(const Board& board) {
    const Hashes& hashes = Board::hashes;
    uint64_t hash = hashes.castling_rights[board.castling_rights];

    for (int i = 0; i < BoardSize; i++) {
        Piece piece = board.squares[i];
        if (piece != Pieces::None) hash ^= hashes.piece_square[piece.value][i];
    }

    if (!board.whiteToMove()) hash ^= hashes.side_to_move;
    if (board.enpassant_square != Squares::None) {
        hash ^= hashes.enpassant_file[board.enpassant_square.file()];
    }
    return hash;
}

// Everything incrementally updated has to match values computed from squares
void expectConsistent(const Board& board) {
    std::array<Bitboard, MaxPiecesCount> bitboards{};
    std::array<Bitboard, 2> by_color{};

    for (int i = 0; i < BoardSize; i++) {
        Piece piece = board.squares[i];
        if (piece == Pieces::None) continue;
        bitboards[piece.value] |= Bitboard(Square(i));
        by_color[piece.color()] |= Bitboard(Square(i));
    }

    EXPECT_EQ(board.hash, computeHash(board));
    EXPECT_TRUE(board.bitboards == bitboards);
    EXPECT_TRUE(board.pieces_by_color == by_color);
}

void expectSameState(const Board& actual, const Board& expected) {
    EXPECT_TRUE(actual.squares == expected.squares);
    EXPECT_TRUE(actual.bitboards == expected.bitboards);
    EXPECT_TRUE(actual.pieces_by_color == expected.pieces_by_color);
    EXPECT_EQ(actual.color_to_move, expected.color_to_move);
    EXPECT_EQ(actual.enpassant_square, expected.enpassant_square);
    EXPECT_EQ(actual.castling_rights, expected.castling_rights);
    EXPECT_EQ(actual.halfmove_clock, expected.halfmove_clock);
    EXPECT_EQ(actual.history_ptr, expected.history_ptr);
    EXPECT_EQ(actual.hash, expected.hash);
}

} // namespace

TEST(BoardState, RandomGamesStayConsistent) {
    constexpr int GAMES = 20;
    constexpr int MAX_PLIES = 150;
    std::mt19937 rng(2026); // constant seed, so failures are reproducible

    for (int game = 0; game < GAMES; game++) {
        Board board;
        board.loadStartPos();

        for (int ply = 0; ply < MAX_PLIES; ply++) {
            MoveList moves = MoveGenerator::generateLegalMoves(board);
            if (moves.size() == 0) break;

            const Board before = board;
            for (Move move : moves) {
                SCOPED_TRACE("game " + std::to_string(game) + ", ply " + std::to_string(ply) +
                             ", move " + move.toString());

                board.makeMove(move);
                expectConsistent(board);
                board.unmakeMove();
                expectSameState(board, before);

                if (HasFailure()) return; // one broken move is enough to debug
            }

            board.makeMove(moves[static_cast<int>(rng() % moves.size())]);
        }
    }
}

TEST(BoardState, NullMoveRestoresState) {
    Board board;
    ASSERT_TRUE(board.loadFEN("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"));
    const Board before = board;

    board.makeNullMove();
    EXPECT_FALSE(board.whiteToMove());
    EXPECT_EQ(board.enpassant_square, Squares::None);
    expectConsistent(board);

    board.unmakeNullMove();
    expectSameState(board, before);
}

TEST(BoardState, DetectsRepetition) {
    Board board;
    board.loadStartPos();

    for (const char* name : { "g1f3", "g8f6", "f3g1" }) {
        Move move = findMove(board, name);
        ASSERT_FALSE(move.isNull()) << name;
        board.makeMove(move);
        EXPECT_FALSE(board.isRepetition()) << "after " << name;
    }

    board.makeMove(findMove(board, "f6g8"));
    EXPECT_TRUE(board.isRepetition());
}
