#include "BoardGame_Framework.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Misere_game.h"
#include "Diamond_game.h"
#include "Obstacles_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"

#include <iostream>
#include <limits>
#include <memory>

namespace {

void clear_bad_input() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int read_menu_choice(int min_val, int max_val) {
    int choice = 0;
    while (true) {
        if (std::cin >> choice && choice >= min_val && choice <= max_val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return choice;
        }
        std::cout << "Invalid choice. Please enter a number between "
                  << min_val << " and " << max_val << ": ";
        clear_bad_input();
    }
}

void play_numerical_game() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

void play_memory_game() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_five_by_five_game() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    for (auto& player : players) {
        if (auto smart_ai = std::dynamic_pointer_cast<FiveByFiveSmartAI>(player)) {
            smart_ai->set_board(board.get());
        }
    }

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_word_game() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>("dic.txt");
    auto players = ui->setup_players();

    for (auto& player : players) {
        if (auto smart_ai = std::dynamic_pointer_cast<WordSmartAI>(player)) {
            smart_ai->set_board(board.get());
        }
    }

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_misere_game() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_diamond_game() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_obstacles_game() {
    auto ui = std::make_shared<ObstaclesConsoleUI>();
    auto board = std::make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();

    for (auto& player : players) {
        if (auto smart_ai = std::dynamic_pointer_cast<ObstaclesSmartAI>(player)) {
            smart_ai->set_board(board.get());
        }
    }

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_four_by_four_game() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFour>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_pyramid_game() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

} // namespace

int main() {
    while (true) {
        std::cout << "\n====================================\n";
        std::cout << "          FCAI Board Games Menu\n";
        std::cout << "====================================\n";
        std::cout << "1. Numerical Tic-Tac-Toe (#9)\n";
        std::cout << "2. Memory Tic-Tac-Toe (#13)\n";
        std::cout << "3. 5x5 Tic Tac Toe (#3)\n";
        std::cout << "4. Word Tic-Tac-Toe (#4)\n";
        std::cout << "5. Misere Tic-Tac-Toe\n";
        std::cout << "6. Diamond Tic-Tac-Toe\n";
        std::cout << "7. Obstacles Tic-Tac-Toe (#10)\n";
        std::cout << "8. Four By Four Tic-Tac-Toe\n";
        std::cout << "9. Pyramid Tic-Tac-Toe\n";
        std::cout << "10. SUS Tic-Tac-Toe\n";
        std::cout << "11. Four in a Row\n";
        std::cout << "0. Exit\n";
        std::cout << "Choose an option: ";

        int choice = read_menu_choice(0, 11);

        if (choice == 0) {
            std::cout << "Exiting program. Good luck!\n";
            break;
        } else if (choice == 1) {
            play_numerical_game();
        } else if (choice == 2) {
            play_memory_game();
        } else if (choice == 3) {
            play_five_by_five_game();
        } else if (choice == 4) {
            play_word_game();
        } else if (choice == 5) {
            play_misere_game();
        } else if (choice == 6) {
            play_diamond_game();
        } else if (choice == 7) {
            play_obstacles_game();
        } else if (choice == 8) {
            play_four_by_four_game();
        } else if (choice == 9) {
            play_pyramid_game();
        } else if (choice == 10) {
            play_sus();
        } else if (choice == 11) {
            play_four_in_a_row();
        }
    }

    return 0;
}