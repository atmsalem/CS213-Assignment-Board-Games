#include "SUS_Game.h"
#include <iostream>
#include <limits>

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, ' ') {}

int SUSBoard::count_sus() const {
    int cnt = 0;
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') cnt++;
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') cnt++;
    }
    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') cnt++;
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') cnt++;
    return cnt;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ')
        return false;

    board[x][y] = s;
    n_moves++;

    int now = count_sus();
    if (now > prev_sus) {
        if (s == 'S') s_points += (now - prev_sus);
        else u_points += (now - prev_sus);
        prev_sus = now;
    }

    std::cout << "Score -> S: " << s_points << " | U: " << u_points << std::endl;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    if (player.get_symbol() == 'S')
        return s_points > u_points;
    return u_points > s_points;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && s_points == u_points;
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ')
                moves.push_back(bgf::Move<char>(i, j, symbol));
        }
    }
    return moves;
}

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    std::string n1 = prompt_player_name("Player 1 (S)");
    auto t1 = prompt_player_type("Player 1 (S)");
    if (t1 == bgf::PlayerType::HUMAN)
        players[0] = std::make_shared<bgf::Player<char>>(n1, 'S', bgf::PlayerType::HUMAN);
    else
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(n1, 'S');

    std::string n2 = prompt_player_name("Player 2 (U)");
    auto t2 = prompt_player_type("Player 2 (U)");
    if (t2 == bgf::PlayerType::HUMAN)
        players[1] = std::make_shared<bgf::Player<char>>(n2, 'U', bgf::PlayerType::HUMAN);
    else
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(n2, 'U');

    return players;
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter row & col (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}