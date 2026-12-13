#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

int FiveByFiveBoard::count_three_in_a_row(char sym) const {
    int count = 0;

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c <= SIZE - 3; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                ++count;
            }
        }
    }

    for (int c = 0; c < SIZE; ++c) {
        for (int r = 0; r <= SIZE - 3; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    for (int r = 0; r <= SIZE - 3; ++r) {
        for (int c = 0; c <= SIZE - 3; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym) {
                ++count;
            }
        }
    }

    for (int r = 2; r < SIZE; ++r) {
        for (int c = 0; c <= SIZE - 3; ++c) {
            if (board[r][c] == sym && board[r - 1][c + 1] == sym && board[r - 2][c + 2] == sym) {
                ++count;
            }
        }
    }

    return count;
}

char FiveByFiveBoard::get_opponent_symbol(char sym) const {
    return (sym == 'X') ? 'O' : 'X';
}

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    if (n_moves >= MAX_MOVES) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }

    char sym = player.get_symbol();
    char opp = get_opponent_symbol(sym);
    return count_three_in_a_row(sym) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }

    char sym = player.get_symbol();
    char opp = get_opponent_symbol(sym);
    return count_three_in_a_row(sym) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) {
        return moves;
    }

    moves.reserve(static_cast<std::size_t>(MAX_MOVES - n_moves));
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(5) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        case bgf::PlayerType::AI:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}