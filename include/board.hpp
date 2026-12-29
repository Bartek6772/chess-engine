#pragma once

#include "bitboard.hpp"
#include "constants.hpp"
#include "hashes.hpp"
#include "move.hpp"
#include "pieces.hpp"
#include "square.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <string>

struct Board {
private:
    std::array<Piece, BoardSize> squares{};
    std::array<Bitboard, MaxPiecesCount> bitboards{};
    std::array<Bitboard, 2> pieces_by_color;

    Piece::Color color_to_move = Piece::White;
    Square enpassant_square = Squares::None;
    uint8_t halfmove_clock = 0;
    uint8_t castling_rights = 0;

    struct HistoryState {
        uint64_t hash{};
        Move move;
        Square enpassant_square;
        Piece capture;
        uint8_t halfmove_clock{};
        uint8_t castling_rights{};
    };

    std::array<HistoryState, MaxMovesPerGame> history;
    int history_ptr = 0;

    inline static const Hashes hashes;
    uint64_t hash;

public:
    enum Castle : uint8_t {
        white_king_castle = 1,
        white_queen_castle = 2,
        black_king_castle = 4,
        black_queen_castle = 8,
    };

    Board();

    void addPiece(Square square, Piece piece);
    void removePiece(Square square);
    void movePiece(Square from, Square to);

    auto loadFEN(const std::string& fen) -> bool;
    void makeMove(const Move& move);
    void unmakeMove();

    bool isRepetition() const;
    void clear();

    void makeNullMove();
    void unmakeNullMove();

    bool whiteToMove() const {
        return color_to_move == Piece::White;
    }

    inline bool canCastle(Castle castle_type) const {
        return (castling_rights & castle_type) != 0;
    }

    inline void loadStartPos() {
        loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    }

    inline Bitboard pieces(Piece::Type type, Piece::Color color) const {
        return bitboards[Piece(type, color).value];
    }

    inline Bitboard pieces(Piece piece) const {
        return bitboards[piece.value];
    }

    inline Bitboard pieces(Piece::Color color) const {
        return pieces_by_color[color];
    }

    inline Bitboard pieces() const {
        return pieces_by_color[0] | pieces_by_color[1];
    }

    inline Bitboard pieces(Piece::Type type) const {
        return bitboards[Piece(type, Piece::White).value] |
               bitboards[Piece(type, Piece::Black).value];
    }

    inline bool isCapture(Move move) const {
        return squares[move.to()] != Pieces::None || move.type() == MoveType::EnPassant;
    }

    inline Piece square(Square square) const {
        return squares[square];
    }

    inline Piece::Color colorToMove() const {
        return color_to_move;
    }

    inline uint64_t getHash() const {
        return hash;
    }

    inline Square enpassantSquare() const {
        return enpassant_square;
    }

    inline int historySize() const {
        return history_ptr;
    }

    inline Move lastMove() const {
        assert(history_ptr > 0);
        return history[history_ptr - 1].move;
    }

    inline int halfMoveClock() const {
        return halfmove_clock;
    }

private:
    // clang-format off
    static constexpr std::array<uint8_t, 64> castling_masks = { 
        // Rank 1 (A1 = 0, E1 = 4, H1 = 7)
        static_cast<uint8_t>(~white_queen_castle), 0xFF, 0xFF, 0xFF,
        static_cast<uint8_t>(~(white_king_castle | white_queen_castle)), 0xFF, 0xFF,
        static_cast<uint8_t>(~white_king_castle),
        // Ranks 2–7
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF,
        // Rank 8 (A8 = 56, E8 = 60, H8 = 63)
        static_cast<uint8_t>(~black_queen_castle), 0xFF, 0xFF, 0xFF,
        static_cast<uint8_t>(~(black_king_castle | black_queen_castle)), 0xFF, 0xFF,
        static_cast<uint8_t>(~black_king_castle)
    };
    // clang-format on
};