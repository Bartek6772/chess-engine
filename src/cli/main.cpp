#include "cli.hpp"
#include "utils.hpp"
#include <iostream>
#include <sstream>
#include <string>

auto main() -> int {
    std::cin.tie(nullptr);

    CLI cli;
    std::cout << "ChessEngine " << engine_version << " by Bartłomiej Borowski" << std::endl;

    std::string line;
    while (std::getline(std::cin, line)) {
        std::stringstream stream(line);
        std::string command;
        stream >> command;

        if (command == "uci") cli.uci(stream);
        else if (command == "isready") cli.isready(stream);
        else if (command == "ucinewgame") cli.ucinewgame(stream);
        else if (command == "position") cli.position(stream);
        else if (command == "go") cli.go(stream);
        else if (command == "stop") cli.stop();
        else if (command == "d") printBoard(cli.board);
        else if (command == "bench") cli.bench(stream);
        else if (command == "quit" || command == "exit") {
            break;
        }
    }
    return 0;
}