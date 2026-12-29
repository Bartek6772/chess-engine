#include "board.hpp"
#include <sstream>
#include <string>
#include <vector>

auto Board::loadFEN(const std::string& fen) -> bool {
    // TODO: handle errors and invalid strings, maybe return bool as veryfication

    clear();

    std::vector<std::string> parts;
    std::stringstream stream(fen);
    std::string str;

    while (std::getline(stream, str, ' ')) {
        parts.push_back(str);
    }

    if (parts.size() > 6) {
        return false;
    }

    { // 1. Position part
        if (parts.size() < 1) {
            return false;
        }

        int row = BoardLength - 1;
        int col = 0;

        for (char c : parts[0]) {
            if (c == '/') {
                row -= 1;
                col = 0;
            } else if (std::isdigit(c) != 0) {
                col += c - '0';
            } else {
                Piece piece = Piece::getPiece(c);
                addPiece(Square(col, row), piece);
                col++;
            }
        }
    }

    { // 2. Side to move
        if (parts.size() < 2) {
            return false;
        }

        if (parts[1] == "w") {
            color_to_move = Piece::White;
        } else if (parts[1] == "b") {
            color_to_move = Piece::Black;
        } else {
            return false;
        }
    }

    { // 3. Castling rights
        if (parts.size() < 3) {
            return false;
        }

        castling_rights = 0;
        for (char c : parts[2]) {
            switch (c) {
                case 'K': castling_rights |= white_king_castle; break;
                case 'k': castling_rights |= black_king_castle; break;
                case 'Q': castling_rights |= white_queen_castle; break;
                case 'q': castling_rights |= black_queen_castle; break;
            }
        }
    }

    { // 4. Enpassant
        if (parts.size() < 4) {
            return false;
        }

        if (parts[3] != "-") {
            int file = parts[3][0] - 'a';
            int rank = parts[3][1] - '1';
            enpassant_square = Square(file, rank);
        } else {
            enpassant_square = Squares::None;
        }
    }

    { // 5. 50 moves rule counter
        if (parts.size() < 5) {
            return false;
        }
        halfmove_clock = std::stoi(parts[4]);
    }

    { // 6. Total moves counter
        if (parts.size() < 6) {
            return false;
        }
        // fullmove_number = std::stoi(parts[5]);
    }

    hash ^= hashes.castling_rights[castling_rights];

    if (!whiteToMove()) {
        hash ^= hashes.side_to_move;
    }

    if (enpassant_square != Squares::None) {
        hash ^= hashes.enpassant_file[enpassant_square.file()];
    }

    return true;
}