#pragma once

#include "square.hpp"
#include <bit>
#include <cstdint>
#include <sys/types.h>

struct Bitboard {
    uint64_t value;

    constexpr Bitboard() : value() {}
    explicit constexpr Bitboard(uint64_t val) : value(val) {}
    explicit constexpr Bitboard(Square val) : value(1ULL << val) {}

    // clang-format off
    constexpr Bitboard& operator|=(Bitboard rhs) { value |= rhs.value; return *this; }
    constexpr Bitboard& operator&=(Bitboard rhs) { value &= rhs.value; return *this; }
    constexpr Bitboard& operator^=(Bitboard rhs) { value ^= rhs.value; return *this; }

    constexpr Bitboard operator~() const { return Bitboard(~value); }
    explicit operator bool() const { return value != 0; }

    // TODO: Try to come up with and idea how to use constants to represent mask - circular dependency issue
    constexpr Bitboard shift_north() const { return Bitboard(value << 8); }
    constexpr Bitboard shift_south() const { return Bitboard(value >> 8); }
    constexpr Bitboard shift_north_east() const;
    constexpr Bitboard shift_north_west() const;
    constexpr Bitboard shift_south_east() const;
    constexpr Bitboard shift_south_west() const;

    // clang-format on

    inline void clear() {
        value = 0ULL;
    }

    inline Square readBit() {
        assert(value != 0);
        int bit = std::countr_zero(value);
        value &= (value - 1);
        return Square(bit);
    }

    inline int count() const {
        return std::popcount(value);
    }

    inline bool test(Square square) const {
        return (value & (1ULL << square)) != 0;
    }
};

// clang-format off
constexpr Bitboard operator|(Bitboard lhs, Bitboard rhs) { return Bitboard(lhs.value | rhs.value); }
constexpr Bitboard operator&(Bitboard lhs, Bitboard rhs) { return Bitboard(lhs.value & rhs.value); }
constexpr Bitboard operator^(Bitboard lhs, Bitboard rhs) { return Bitboard(lhs.value ^ rhs.value); }
constexpr bool operator==(Bitboard lhs, Bitboard rhs) { return lhs.value == rhs.value; }
// clang-format on

inline constexpr Bitboard getFileMask(int file) {
    assert(file >= 0 && file <= 7);
    return Bitboard(0x0101010101010101ULL << file);
}

inline constexpr Bitboard getRankMask(int rank) {
    assert(rank >= 0 && rank <= 7);
    return Bitboard(0x00000000000000FFULL << (rank * 8));
}

constexpr Bitboard FILE_A = getFileMask(0);
constexpr Bitboard FILE_H = getFileMask(7);

constexpr Bitboard RANK_1 = getRankMask(0);
constexpr Bitboard RANK_2 = getRankMask(1);
constexpr Bitboard RANK_3 = getRankMask(2);
constexpr Bitboard RANK_4 = getRankMask(3);
constexpr Bitboard RANK_5 = getRankMask(4);
constexpr Bitboard RANK_6 = getRankMask(5);
constexpr Bitboard RANK_7 = getRankMask(6);
constexpr Bitboard RANK_8 = getRankMask(7);

constexpr Bitboard Bitboard::shift_north_east() const {
    return Bitboard(value << 9) & ~FILE_A;
}
constexpr Bitboard Bitboard::shift_north_west() const {
    return Bitboard(value << 7) & ~FILE_H;
}
constexpr Bitboard Bitboard::shift_south_east() const {
    return Bitboard(value >> 7) & ~FILE_A;
}
constexpr Bitboard Bitboard::shift_south_west() const {
    return Bitboard(value >> 9) & ~FILE_H;
}
