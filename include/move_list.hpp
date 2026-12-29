#pragma once

#include "move.hpp"
#include <array>

template <typename T>
struct FixedList {
    std::array<T, 256> moves;
    int count = 0;

    void push(T move) {
        moves[count++] = move;
    }

    int size() const {
        return count;
    }

    T* begin() {
        return moves.begin();
    }

    T* end() {
        return moves.begin() + count;
    }

    const T* begin() const {
        return moves.begin();
    }

    const T* end() const {
        return moves.begin() + count;
    }

    T& operator[](int i) {
        return moves[i];
    }

    const T& operator[](int i) const {
        return moves[i];
    }
};

using MoveList = FixedList<Move>;
using ScoredMoveList = FixedList<ScoredMove>;