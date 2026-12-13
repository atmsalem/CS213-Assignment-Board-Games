#include "Misere_game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== MisereBoard ====================

MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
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

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }

    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;

    return false;
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== MisereAIPlayer ====================

MisereAIPlayer::MisereAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char MisereAIPlayer::get_opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int MisereAIPlayer::minimax(bgf::Board<char>& board, int depth, bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> ai_player(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_player("Opponent", get_opponent_symbol(), bgf::PlayerType::HUMAN);

    if (board.is_lose(ai_player)) {
        return -10 + depth; // AI completed 3-in-a-row -> AI loses
    }
    if (board.is_lose(opp_player)) {
        return 10 - depth;  // Opponent completed 3-in-a-row -> AI wins
    }
    if (board.is_draw(ai_player)) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = -1000;
        for (const auto& move : board.get_valid_moves(symbol)) {
            board.update_board(move);
            int score = minimax(board, depth + 1, false, alpha, beta);
            board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = 1000;
        char opp_sym = get_opponent_symbol();
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            board.update_board(move);
            int score = minimax(board, depth + 1, true, alpha, beta);
            board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> MisereAIPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;

    auto sim_board = boardPtr->clone();
    if (!sim_board) return std::nullopt;

    auto valid_moves = sim_board->get_valid_moves(symbol);
    if (valid_moves.empty()) return std::nullopt;

    int best_score = -1000;
    bgf::Move<char> best_move = valid_moves[0];

    for (const auto& move : valid_moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, -1000, 1000);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== MisereConsoleUI ====================

MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<MisereAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x and y (0 to 2): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}