#include "alice_bot.hpp"
#include "dungeon.hpp"
#include "simulator.hpp"

#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Запуск: " << argv[0] << " <входной файл>\n";
        return 1;
    }

    const std::string input_file = argv[1];
    const std::string output_file = "result.txt";

    Dungeon dungeon;

    if (!dungeon.load(input_file)) {
        std::ofstream out(output_file);
        out << dungeon.errorLine() << "\n";
        return 0;
    }

    GameState state = dungeon.buildState();
    AliceBot bot;
    Simulator simulator(output_file);

    simulator.run(state, bot);

    return 0;
}
