#include "board.hpp"
#include "bitboard.hpp"
#include "constants.hpp"
#include "move.hpp"
#include "pieces.hpp"
#include "square.hpp"
#include <array>
#include <cassert>
#include <cctype>

namespace {
std::pair<Square, Square> rookCastlingSquares(Square king_target) {
    int rank = king_target.rank();
    if (king_target == Squares::G1 || king_target == Squares::G8) {
        return { Square(7, rank), Square(5, rank) };
    } else {
        return { Square(0, rank), Square(3, rank) };
    }
}

Square getEnpassant(Move move, bool whiteToMove) {
    if (whiteToMove) {
        return move.to() - BoardLength;
    } else {
        return move.to() + BoardLength;
    }
}
} // namespace

Board::Board() {
    clear();
}

void Board::clear() {
    bitboards.fill({});
    squares.fill(Piece());
    pieces_by_color.fill({});
    history_ptr = 0;
    enpassant_square = Squares::None;
    castling_rights = 0;
    halfmove_clock = 0;
    hash = 0;
}

void Board::addPiece(Square square, Piece piece) {
    squares[square] = piece;
    bitboards[piece.value] |= Bitboard(square);
    pieces_by_color[piece.color()] |= Bitboard(square);

    hash ^= hashes.piece_square[piece.value][square];
}

void Board::removePiece(Square square) {
    Piece piece = squares[square];

    squares[square] = Pieces::None;
    bitboards[piece.value] ^= Bitboard(square);
    pieces_by_color[piece.color()] ^= Bitboard(square);

    hash ^= hashes.piece_square[piece.value][square];
}

// does not handle captures
void Board::movePiece(Square from, Square to) {
    Piece piece = squares[from];

    squares[from] = Pieces::None;
    squares[to] = piece;

    bitboards[piece.value] ^= (Bitboard(from)) | (Bitboard(to));
    pieces_by_color[piece.color()] ^= (Bitboard(from)) | (Bitboard(to));

    hash ^= hashes.piece_square[piece.value][from];
    hash ^= hashes.piece_square[piece.value][to];
}

void Board::makeMove(const Move& move) {
    assert(!move.isNull());
    assert(history_ptr < MaxMovesPerGame);

    Piece piece = squares[move.from()];
    Piece capture = squares[move.to()];

    HistoryState new_state{
        hash,
        move,
        enpassant_square,
        capture,
        halfmove_clock,
        castling_rights,
    };
    history[history_ptr++] = new_state;

    castling_rights &= castling_masks[move.from()];
    castling_rights &= castling_masks[move.to()];

    if (capture != Pieces::None) {
        removePiece(move.to());
    }

    if (move.isPromotion()) {
        removePiece(move.from());

        const Piece::Type type = [&]() {
            switch (move.type()) {
                case MoveType::PromotionRook: return Piece::Rook;
                case MoveType::PromotionKnight: return Piece::Knight;
                case MoveType::PromotionBishop: return Piece::Bishop;
                default: return Piece::Queen;
            }
        }();

        addPiece(move.to(), Piece(type, color_to_move));
        enpassant_square = Squares::None;
    } else {

        if (move.type() == MoveType::Castling) {
            auto [rook_start, rook_target] = rookCastlingSquares(move.to());
            movePiece(rook_start, rook_target);
        }

        if (move.type() == MoveType::EnPassant) {
            const Square enpassant = [&]() {
                if (whiteToMove()) {
                    return move.to() - BoardLength;
                } else {
                    return move.to() + BoardLength;
                }
            }();
            removePiece(enpassant);
        }

        if (move.type() == MoveType::DoublePush) {
            enpassant_square = getEnpassant(move, whiteToMove());
        } else {
            enpassant_square = Squares::None;
        }

        movePiece(move.from(), move.to());
    }

    color_to_move = Piece::flipColor(color_to_move);

    if (castling_rights != new_state.castling_rights) {
        hash ^= hashes.castling_rights[new_state.castling_rights];
        hash ^= hashes.castling_rights[castling_rights];
    }

    if (new_state.enpassant_square != Squares::None) {
        hash ^= hashes.enpassant_file[new_state.enpassant_square.file()];
    }

    if (enpassant_square != Squares::None) {
        hash ^= hashes.enpassant_file[enpassant_square.file()];
    }

    hash ^= hashes.side_to_move;

    if (piece.type() == Piece::Pawn || capture != Pieces::None) {
        halfmove_clock = 0;
    } else {
        halfmove_clock++;
    }
}

void Board::unmakeMove() {
    assert(history_ptr > 0);

    HistoryState state = history[--history_ptr];
    Move& move = state.move;

    color_to_move = Piece::flipColor(color_to_move);
    enpassant_square = state.enpassant_square;
    castling_rights = state.castling_rights;
    halfmove_clock = state.halfmove_clock;

    if (move.isPromotion()) {
        removePiece(move.to());
        addPiece(move.from(), Piece(Piece::Pawn, color_to_move));
    } else {

        if (move.type() == MoveType::Castling) {
            auto [rook_start, rook_target] = rookCastlingSquares(move.to());
            movePiece(rook_target, rook_start);
        }

        if (move.type() == MoveType::EnPassant) {
            Square enpassant = getEnpassant(move, whiteToMove());
            addPiece(enpassant, Piece(Piece::Pawn, Piece::flipColor(color_to_move)));
        }

        movePiece(move.to(), move.from());
    }

    if (state.capture != Pieces::None) {
        addPiece(move.to(), state.capture);
    }

    hash = state.hash;
}

bool Board::isRepetition() const {
    int start = std::max(0, history_ptr - halfmove_clock);

    for (int i = history_ptr - 2; i >= start; i -= 2) {
        if (history[i].hash == hash) {
            return true;
        }
    }
    return false;
}

void Board::makeNullMove() {
    history[history_ptr++] = {
        hash,
        Move(),
        enpassant_square,
        Pieces::None,
        halfmove_clock,
        castling_rights,
    };

    if (enpassant_square != Squares::None) {
        hash ^= hashes.enpassant_file[enpassant_square.file()];
        enpassant_square = Squares::None;
    }

    color_to_move = Piece::flipColor(color_to_move);
    hash ^= hashes.side_to_move;

    halfmove_clock++;
}

void Board::unmakeNullMove() {
    HistoryState state = history[--history_ptr];

    color_to_move = Piece::flipColor(color_to_move);
    enpassant_square = state.enpassant_square;
    castling_rights = state.castling_rights;
    halfmove_clock = state.halfmove_clock;
    hash = state.hash;
}