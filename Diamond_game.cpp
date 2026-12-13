#include "Diamond_game.h"
#include <cmath>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, BLOCKED) {
    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (is_diamond_cell(i, j)) {
                board[i][j] = BLANK;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int x, int y) const {
    return in_bounds(x, y) && (std::abs(x - 3) + std::abs(y - 3) <= 3);
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_diamond_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_diamond_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::has_line_in_direction(char symbol, int dx, int dy, int target_len) const {
    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (!is_diamond_cell(i, j) || board[i][j] != symbol) {
                continue;
            }

            int count = 0;
            int r = i, c = j;
            while (is_diamond_cell(r, c) && board[r][c] == symbol) {
                ++count;
                if (count >= target_len) {
                    return true;
                }
                r += dx;
                c += dy;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    bool has_3[4] = {false, false, false, false};
    bool has_4[4] = {false, false, false, false};

    for (int d = 0; d < 4; ++d) {
        has_3[d] = has_line_in_direction(s, dirs[d][0], dirs[d][1], 3);
        has_4[d] = has_line_in_direction(s, dirs[d][0], dirs[d][1], 4);
    }

    for (int d1 = 0; d1 < 4; ++d1) {
        for (int d2 = 0; d2 < 4; ++d2) {
            if (d1 != d2 && has_3[d1] && has_4[d2]) {
                return true;
            }
        }
    }

    return false;
}

bool DiamondBoard::is_lose(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == MAX_MOVES && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(MAX_MOVES - n_moves);

    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (is_diamond_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 6, playable cells are blanks, '#' is blocked): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6 ||
           (std::abs(x - 3) + std::abs(y - 3) > 3)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid move (out of diamond bounds). Enter x and y (0 to 6): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}