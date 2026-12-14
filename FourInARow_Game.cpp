#include "FourInARow_Game.h"
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, ' ') {}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char s = move.get_symbol();

    if (col < 0 || col >= 7)
        return false;

    // drop piece in lowest empty row
    for (int r = 5; r >= 0; r--) {
        if (board[r][col] == ' ') {
            board[r][col] = s;
            n_moves++;
            return true;
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // rows
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == s && board[r][c+1] == s && board[r][c+2] == s && board[r][c+3] == s)
                return true;
        }
    }

    // cols
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 7; c++) {
            if (board[r][c] == s && board[r+1][c] == s && board[r+2][c] == s && board[r+3][c] == s)
                return true;
        }
    }

    // diagonals
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == s && board[r+1][c+1] == s && board[r+2][c+2] == s && board[r+3][c+3] == s)
                return true;
        }
    }
    for (int r = 3; r < 6; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == s && board[r-1][c+1] == s && board[r-2][c+2] == s && board[r-3][c+3] == s)
                return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int c = 0; c < 7; c++) {
        for (int r = 5; r >= 0; r--) {
            if (board[r][c] == ' ') {
                moves.push_back(bgf::Move<char>(r, c, symbol));
                break;
            }
        }
    }
    return moves;
}

FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    std::string n1 = prompt_player_name("Player 1 (X)");
    auto t1 = prompt_player_type("Player 1 (X)");
    if (t1 == bgf::PlayerType::HUMAN)
        players[0] = std::make_shared<bgf::Player<char>>(n1, 'X', bgf::PlayerType::HUMAN);
    else
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(n1, 'X');

    std::string n2 = prompt_player_name("Player 2 (O)");
    auto t2 = prompt_player_type("Player 2 (O)");
    if (t2 == bgf::PlayerType::HUMAN)
        players[1] = std::make_shared<bgf::Player<char>>(n2, 'O', bgf::PlayerType::HUMAN);
    else
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(n2, 'O');

    return players;
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter column (0-6): ";
    if (!(std::cin >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(0, col, player.get_symbol());
}