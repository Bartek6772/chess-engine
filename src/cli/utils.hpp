#pragma once
#include "board.hpp"
#include "constants.hpp"
#include "move_list.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include <syncstream>

inline void printBitboard(unsigned long long moves) {
    std::osyncstream out(std::cout);
    for (int row = BoardLength - 1; row >= 0; row--) {
        for (int col = 0; col < BoardLength; col++) {
            int bit = row * BoardLength + col;
            out << std::setw(2) << (moves & (1ULL << bit) ? "1" : "0");
        }
        out << std::endl;
    }
}

inline void printMoves(const MoveList& moves) {
    std::osyncstream out(std::cout);
    for (int row = BoardLength - 1; row >= 0; row--) {
        for (int col = 0; col < BoardLength; col++) {
            int square = row * BoardLength + col;

            bool containing = std::ranges::find_if(moves.begin(), moves.end(), [square](Move m) {
                return m.to() == square;
            }) != moves.end();

            out << std::setw(2) << (containing ? "1" : "0");
        }
        out << std::endl;
    }
}

inline void printBoard(const Board& board) {
    using namespace std;
    osyncstream out(cout);

    for (int row = BoardLength - 1; row >= 0; row--) {
        for (int col = 0; col < BoardLength; col++) {
            int square = row * BoardLength + col;
            char symbol = board.square(Square(square)).getSymbol();
            out << setw(2) << symbol;
        }
        out << "  " << row + 1 << endl;
    }

    out << endl;
    for (int i = 0; i < BoardLength; i++) {
        out << setw(2) << char('a' + i);
    }

    out << endl << endl;
}

inline std::string readableNumber(unsigned long long number) {
    std::string result;

    int counter = 0;
    while (number > 0) {
        int digit = number % 10;
        number /= 10;

        if (counter >= 3) {
            counter = 0;
            result += "'";
        }

        result += ('0' + digit);
        counter++;
    }

    std::reverse(result.begin(), result.end());
    return result;
}