#include "board.hpp"
#include "constants.hpp"
#include "move_generator.hpp"
#include "test_utils.hpp"
#include <array>
#include <gtest/gtest.h>
#include <random>

namespace {

uint64_t computeHash(const Board& board) {
    static const Hashes hashes; // constant seed, so the values are the same as in Board
    uint64_t hash = hashes.castling_rights[castlingRights(board)];

    for (int i = 0; i < BoardSize; i++) {
        Piece piece = board.square(Square(i));
        if (piece != Pieces::None) hash ^= hashes.piece_square[piece.value][i];
    }

    if (!board.whiteToMove()) hash ^= hashes.side_to_move;
    if (board.enpassantSquare() != Squares::None) {
        hash ^= hashes.enpassant_file[board.enpassantSquare().file()];
    }
    return hash;
}

// Everything incrementally updated has to match values computed from squares
void expectConsistent(const Board& board) {
    std::array<Bitboard, MaxPiecesCount> bitboards{};
    std::array<Bitboard, 2> by_color{};

    for (int i = 0; i < BoardSize; i++) {
        Piece piece = board.square(Square(i));
        if (piece == Pieces::None) continue;
        bitboards[piece.value] |= Bitboard(Square(i));
        by_color[piece.color()] |= Bitboard(Square(i));
    }

    EXPECT_EQ(board.getHash(), computeHash(board));
    for (Piece::Color color : { Piece::White, Piece::Black }) {
        EXPECT_EQ(board.pieces(color).value, by_color[color].value);
        for (int type = Piece::Pawn; type <= Piece::King; type++) {
            Piece piece(static_cast<Piece::Type>(type), color);
            EXPECT_EQ(board.pieces(piece).value, bitboards[piece.value].value)
                << "piece: " << piece.getSymbol();
        }
    }
}

void expectSameState(const Board& actual, const Board& expected) {
    for (int i = 0; i < BoardSize; i++) {
        EXPECT_TRUE(actual.square(Square(i)) == expected.square(Square(i))) << "square: " << i;
    }
    for (Piece::Color color : { Piece::White, Piece::Black }) {
        EXPECT_EQ(actual.pieces(color).value, expected.pieces(color).value);
        for (int type = Piece::Pawn; type <= Piece::King; type++) {
            Piece piece(static_cast<Piece::Type>(type), color);
            EXPECT_EQ(actual.pieces(piece).value, expected.pieces(piece).value)
                << "piece: " << piece.getSymbol();
        }
    }
    EXPECT_EQ(actual.colorToMove(), expected.colorToMove());
    EXPECT_EQ(actual.enpassantSquare(), expected.enpassantSquare());
    EXPECT_EQ(castlingRights(actual), castlingRights(expected));
    EXPECT_EQ(actual.halfMoveClock(), expected.halfMoveClock());
    EXPECT_EQ(actual.historySize(), expected.historySize());
    EXPECT_EQ(actual.getHash(), expected.getHash());
}

} // namespace

TEST(BoardState, RandomGamesStayConsistent) {
    constexpr int GAMES = 20;
    constexpr int MAX_PLIES = 150;
    std::mt19937 rng(HashesSeed); // constant seed, so failures are reproducible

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
    EXPECT_EQ(board.enpassantSquare(), Squares::None);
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
