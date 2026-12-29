#pragma once

#include "square.hpp"
#include <cassert>
#include <cstdint>
#include <string>

// +-----------------+------+--------+--------+
// |      Score      | Type |   To   |  From  |
// |       16b       |  4b  |   6b   |   6b   |
// +-----------------+------+--------+--------+

enum class MoveType : int {
    Normal,
    DoublePush,
    Castling,
    EnPassant,
    PromotionKnight,
    PromotionBishop,
    PromotionRook,
    PromotionQueen,
};

struct Move {
    uint16_t data;

    static constexpr int square_mask = 0x3F;
    static constexpr int type_mask = 0xF;

    inline Square from() const {
        return Square(data & square_mask);
    }

    inline Square to() const {
        return Square((data >> 6) & square_mask);
    }

    inline MoveType type() const {
        return static_cast<MoveType>((data >> 12) & type_mask);
    }

    [[nodiscard]] std::string toString() const {
        if (isNull()) return "0000";

        std::string move{};
        move += (char)(from().file() + 'a');
        move += (char)(from().rank() + '1');

        move += (char)(to().file() + 'a');
        move += (char)(to().rank() + '1');

        if (isPromotion()) {
            switch (type()) {
                case MoveType::PromotionQueen: move += 'q'; break;
                case MoveType::PromotionRook: move += 'r'; break;
                case MoveType::PromotionBishop: move += 'b'; break;
                case MoveType::PromotionKnight: move += 'n'; break;
                default: break;
            }
        }
        return move;
    }

    Move() : data(0) {}

    Move(Square from, Square to, MoveType type = MoveType::Normal) {
        data = (from) | (to << 6) | ((int)type << 12);
    }

    auto operator==(const Move other) const -> bool {
        return (data) == (other.data);
    }

    auto operator!=(const Move other) const -> bool {
        return (data) != (other.data);
    }

    bool isNull() const {
        return (data) == 0;
    }

    bool isPromotion() const {
        switch (type()) {
            case MoveType::PromotionQueen:
            case MoveType::PromotionRook:
            case MoveType::PromotionBishop:
            case MoveType::PromotionKnight: return true;
            default: return false;
        }
    }
};

struct ScoredMove {
    Move move;
    uint16_t score = 0;
};