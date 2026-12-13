#include "Diamond_game.h"
#include <algorithm>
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

bool DiamondBoard::has_line_in_direction(char symbol, int dx, int dy, int target_len) const {
    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (!is_diamond_cell(i, j) || board[i][j] != symbol) continue;

            int count = 0;
            int cx = i, cy = j;
            while (is_diamond_cell(cx, cy) && board[cx][cy] == symbol) {
                ++count;
                if (count >= target_len) return true;
                cx += dx;
                cy += dy;
            }
        }
    }
    return false;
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

    if (!is_diamond_cell(x, y) || board[x][y] == BLANK || board[x][y] == BLOCKED) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    constexpr int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    bool has_3[4] = { false, false, false, false };
    bool has_4[4] = { false, false, false, false };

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

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondAIPlayer::get_opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::evaluate_board(const bgf::Board<char>& board) const {
    const auto& mat = board.get_board_matrix();
    char opp = get_opponent_symbol();
    constexpr int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    auto score_player = [&](char p) -> int {
        int total = 0;
        int dirs_with_3 = 0;
        int dirs_with_4 = 0;

        for (int d = 0; d < 4; ++d) {
            int max_run = 0;
            for (int i = 0; i < 7; ++i) {
                for (int j = 0; j < 7; ++j) {
                    if (mat[i][j] != p) continue;
                    int run = 0;
                    int cx = i, cy = j;
                    while (cx >= 0 && cx < 7 && cy >= 0 && cy < 7 && mat[cx][cy] == p) {
                        ++run;
                        cx += dirs[d][0];
                        cy += dirs[d][1];
                    }
                    max_run = std::max(max_run, run);
                }
            }
            if (max_run >= 4) {
                ++dirs_with_4;
                total += 120;
            } else if (max_run == 3) {
                ++dirs_with_3;
                total += 45;
            } else if (max_run == 2) {
                total += 10;
            }
        }

        // Bonus for threatening dual-line condition across distinct directions
        if (dirs_with_4 >= 1 && (dirs_with_3 + dirs_with_4) >= 2) {
            total += 500;
        }
        return total;
    };

    int center_bonus = 0;
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 7; ++j) {
            int dist = std::abs(i - 3) + std::abs(j - 3);
            if (dist <= 3) {
                if (mat[i][j] == symbol) center_bonus += (4 - dist);
                else if (mat[i][j] == opp) center_bonus -= (4 - dist);
            }
        }
    }

    return score_player(symbol) - score_player(opp) + center_bonus;
}

int DiamondAIPlayer::minimax(bgf::Board<char>& board, int depth, int max_depth,
                             bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> ai_player(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_player("Opponent", get_opponent_symbol(), bgf::PlayerType::HUMAN);

    if (board.is_win(ai_player)) return 10000 - depth;
    if (board.is_win(opp_player)) return -10000 + depth;
    if (board.is_draw(ai_player)) return 0;
    if (depth >= max_depth) return evaluate_board(board);

    if (is_maximizing) {
        int best_score = -100000;
        for (const auto& move : board.get_valid_moves(symbol)) {
            board.update_board(move);
            int score = minimax(board, depth + 1, max_depth, false, alpha, beta);
            board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = 100000;
        char opp_sym = get_opponent_symbol();
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            board.update_board(move);
            int score = minimax(board, depth + 1, max_depth, true, alpha, beta);
            board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;

    auto sim_board = boardPtr->clone();
    if (!sim_board) return std::nullopt;

    auto valid_moves = sim_board->get_valid_moves(symbol);
    if (valid_moves.empty()) return std::nullopt;

    // Order moves closer to the diamond center first to improve Alpha-Beta pruning
    std::sort(valid_moves.begin(), valid_moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        int da = std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3);
        int db = std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
        return da < db;
    });

    int max_depth = (sim_board->get_n_moves() < 12) ? 3 : 4;
    int best_score = -100000;
    bgf::Move<char> best_move = valid_moves[0];

    for (const auto& move : valid_moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, max_depth, false, -100000, 100000);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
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
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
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

    while (true) {
        if (!(std::cin >> x >> y)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter x and y (0 to 6): ";
            continue;
        }
        if (x < 0 || x >= 7 || y < 0 || y >= 7 || (std::abs(x - 3) + std::abs(y - 3) > 3)) {
            std::cout << "Invalid move (out of diamond bounds). Enter x and y (0 to 6): ";
            continue;
        }
        break;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}