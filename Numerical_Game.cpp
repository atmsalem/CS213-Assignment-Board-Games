#include "Numerical_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; ++i) {
        used_numbers[i] = false;
    }
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int val = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != 0) {
        return false;
    }

    if (val < 1 || val > 9 || used_numbers[val]) {
        return false;
    }

    bool is_player1_turn = (n_moves % 2 == 0);
    if (is_player1_turn && (val % 2 == 0)) {
        return false;
    }
    if (!is_player1_turn && (val % 2 != 0)) {
        return false;
    }

    board[x][y] = val;
    used_numbers[val] = true;
    n_moves++;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 &&
            (board[i][0] + board[i][1] + board[i][2] == 15)) {
            return true;
        }
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 &&
            (board[0][i] + board[1][i] + board[2][i] == 15)) {
            return true;
        }
    }

    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&
        (board[0][0] + board[1][1] + board[2][2] == 15)) {
        return true;
    }

    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&
        (board[0][2] + board[1][1] + board[2][0] == 15)) {
        return true;
    }

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9 && !is_win(player));
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    bool is_player1_turn = (n_moves % 2 == 0);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == 0) {
                for (int num = 1; num <= 9; ++num) {
                    if (!used_numbers[num]) {
                        if ((is_player1_turn && num % 2 == 1) ||
                            (!is_player1_turn && num % 2 == 0)) {
                            moves.emplace_back(r, c, num);
                        }
                    }
                }
            }
        }
    }
    return moves;
}

NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::cout << "\n=== Numerical Tic-Tac-Toe (Sum to 15) ===\n";

    std::string name1 = prompt_player_name("Player 1 (Odd: 1,3,5,7,9)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2 (Even: 2,4,6,8)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    std::shared_ptr<bgf::Player<int>> p1;
    std::shared_ptr<bgf::Player<int>> p2;

    if (type1 == bgf::PlayerType::HUMAN) {
        p1 = std::make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    } else {
        if (type1 == bgf::PlayerType::AI) {
            std::cout << "Smart AI not implemented for group games; using Random Computer.\n";
        }
        p1 = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
    }

    if (type2 == bgf::PlayerType::HUMAN) {
        p2 = std::make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    } else {
        if (type2 == bgf::PlayerType::AI) {
            std::cout << "Smart AI not implemented for group games; using Random Computer.\n";
        }
        p2 = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
    }

    return { p1, p2 };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, val;
    std::cout << player.get_name() << " ("
              << (player.get_symbol() == 1 ? "Odd: 1,3,5,7,9" : "Even: 2,4,6,8")
              << ") - Enter row (0-2), col (0-2), and number: ";

    if (!(std::cin >> x >> y >> val)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<int>(x, y, val);
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    std::cout << "\n     0   1   2\n";
    std::cout << "   +---+---+---+\n";
    for (int i = 0; i < 3; ++i) {
        std::cout << " " << i << " |";
        for (int j = 0; j < 3; ++j) {
            if (matrix[i][j] == 0) {
                std::cout << "   |";
            } else {
                std::cout << " " << matrix[i][j] << " |";
            }
        }
        std::cout << "\n   +---+---+---+\n";
    }
    std::cout << std::endl;
}