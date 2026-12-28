#pragma once
#include "board.hpp"
#include "searcher.hpp"
#include "transposition_table.hpp"
#include <memory>
#include <string>
#include <thread>

const std::string engine_version = "v6.1";
const int TT_SIZE_MB = 20;

struct CLI {
    Board board;
    std::unique_ptr<Searcher> current_search = nullptr;
    std::thread search_thread;
    TranspositionTable table{ TT_SIZE_MB };

    CLI() {
        board.loadStartPos();
    }

    ~CLI() {
        stop();
    }

    void uci(std::stringstream& stream);
    void isready(std::stringstream& stream);
    void ucinewgame(std::stringstream& stream);
    void position(std::stringstream& stream);
    void go(std::stringstream& stream);
    void stop();

    void bench(std::stringstream& stream);
};
