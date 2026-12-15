#include "Obstacles_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

ObstaclesBoard::ObstaclesBoard()
    : bgf::Board<char>(6, 6, EMPTY_CELL), rng_(std::random_device{}()) {}

std::vector<std::pair<int, int>> ObstaclesBoard::get_empty_cells() const {
    std::vector<std::pair<int, int>> empty;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == EMPTY_CELL) {
                empty.emplace_back(r, c);
            }
        }
    }
    return empty;
}

void ObstaclesBoard::add_random_obstacles(int count) {
    auto empty = get_empty_cells();
    if (empty.empty() || count <= 0) {
        return;
    }

    std::shuffle(empty.begin(), empty.end(), rng_);
    int to_place = std::min(count, static_cast<int>(empty.size()));
    for (int i = 0; i < to_place; ++i) {
        int r = empty[i].first;
        int c = empty[i].second;
        board[r][c] = OBSTACLE_CELL;
    }
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) {
        return false;
    }
    if (board[r][c] != EMPTY_CELL) {
        return false;
    }
    if (sym == EMPTY_CELL || sym == OBSTACLE_CELL) {
        return false;
    }

    board[r][c] = sym;
    ++n_moves;
    ++completed_turns_;

    // بعد كل جولة كاملة (حركتان: لاعب أول + لاعب ثاني)، نضيف عائقين عشوائيين
    if (completed_turns_ % 2 == 0) {
        add_random_obstacles(2);
    }

    return true;
}

bool ObstaclesBoard::check_four_in_row(char symbol) const {
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) {
                continue;
            }
            for (int dir = 0; dir < 4; ++dir) {
                int count = 1;
                for (int step = 1; step < 4; ++step) {
                    int nr = r + dr[dir] * step;
                    int nc = c + dc[dir] * step;
                    if (!in_bounds(nr, nc) || board[nr][nc] != symbol) {
                        break;
                    }
                    ++count;
                }
                if (count == 4) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool ObstaclesBoard::has_four_in_row(char symbol) const {
    return check_four_in_row(symbol);
}

int ObstaclesBoard::get_completed_turns() const {
    return completed_turns_;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    return check_four_in_row(player.get_symbol());
}

bool ObstaclesBoard::is_lose(const bgf::Player<char>&) const {
    return false;
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>&) const {
    if (check_four_in_row('X') || check_four_in_row('O')) {
        return false;
    }
    return get_empty_cells().empty();
}

std::vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == EMPTY_CELL) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

ObstaclesSmartAI::ObstaclesSmartAI(std::string name, char symbol, const ObstaclesBoard* board)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      obstacles_board_(board) {}

void ObstaclesSmartAI::set_board(const ObstaclesBoard* board) {
    obstacles_board_ = board;
}

bool ObstaclesSmartAI::check_grid_four(const std::vector<std::vector<char>>& grid, char sym) const {
    int r_cnt = static_cast<int>(grid.size());
    int c_cnt = r_cnt > 0 ? static_cast<int>(grid[0].size()) : 0;
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < r_cnt; ++r) {
        for (int c = 0; c < c_cnt; ++c) {
            if (grid[r][c] != sym) {
                continue;
            }
            for (int dir = 0; dir < 4; ++dir) {
                int count = 1;
                for (int step = 1; step < 4; ++step) {
                    int nr = r + dr[dir] * step;
                    int nc = c + dc[dir] * step;
                    if (nr < 0 || nr >= r_cnt || nc < 0 || nc >= c_cnt || grid[nr][nc] != sym) {
                        break;
                    }
                    ++count;
                }
                if (count == 4) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool ObstaclesSmartAI::is_grid_full(const std::vector<std::vector<char>>& grid) const {
    for (const auto& row : grid) {
        for (char cell : row) {
            if (cell == ObstaclesBoard::EMPTY_CELL) {
                return false;
            }
        }
    }
    return true;
}

int ObstaclesSmartAI::evaluate_line(char a, char b, char c, char d, char ai_sym, char opp_sym) const {
    char cells[4] = {a, b, c, d};
    int ai_count = 0;
    int opp_count = 0;
    int empty_count = 0;

    for (char ch : cells) {
        if (ch == ai_sym) {
            ++ai_count;
        } else if (ch == opp_sym) {
            ++opp_count;
        } else if (ch == ObstaclesBoard::EMPTY_CELL) {
            ++empty_count;
        }
    }

    // نافذة فيها عائق '#' لا يمكن تكوين 4 متتالية فيها
    if (ai_count > 0 && opp_count > 0) {
        return 0;
    }
    if (ai_count == 4) return 100000;
    if (opp_count == 4) return -100000;

    if (ai_count == 3 && empty_count == 1) return 250;
    if (ai_count == 2 && empty_count == 2) return 30;
    if (ai_count == 1 && empty_count == 3) return 4;

    if (opp_count == 3 && empty_count == 1) return -300;
    if (opp_count == 2 && empty_count == 2) return -35;
    if (opp_count == 1 && empty_count == 3) return -4;

    return 0;
}

int ObstaclesSmartAI::evaluate_board(char ai_sym, char opp_sym) const {
    const auto& grid = obstacles_board_->get_board_matrix();
    int r_cnt = static_cast<int>(grid.size());
    int c_cnt = r_cnt > 0 ? static_cast<int>(grid[0].size()) : 0;
    int score = 0;

    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < r_cnt; ++r) {
        for (int c = 0; c < c_cnt; ++c) {
            for (int dir = 0; dir < 4; ++dir) {
                int r3 = r + dr[dir] * 3;
                int c3 = c + dc[dir] * 3;
                if (r3 >= 0 && r3 < r_cnt && c3 >= 0 && c3 < c_cnt) {
                    score += evaluate_line(
                        grid[r][c],
                        grid[r + dr[dir]][c + dc[dir]],
                        grid[r + dr[dir] * 2][c + dc[dir] * 2],
                        grid[r3][c3],
                        ai_sym,
                        opp_sym
                    );
                }
            }
        }
    }

    return score;
}

int ObstaclesSmartAI::minimax(std::vector<std::vector<char>>& grid,
                             int depth,
                             int max_depth,
                             bool is_maximizing,
                             int alpha,
                             int beta,
                             char ai_sym,
                             char opp_sym) const {
    if (check_grid_four(grid, ai_sym)) {
        return 100000 - depth * 100;
    }
    if (check_grid_four(grid, opp_sym)) {
        return -100000 + depth * 100;
    }
    if (is_grid_full(grid) || depth >= max_depth) {
        int score = 0;
        int r_cnt = static_cast<int>(grid.size());
        int c_cnt = r_cnt > 0 ? static_cast<int>(grid[0].size()) : 0;
        const int dr[4] = {0, 1, 1, 1};
        const int dc[4] = {1, 0, 1, -1};

        for (int r = 0; r < r_cnt; ++r) {
            for (int c = 0; c < c_cnt; ++c) {
                for (int dir = 0; dir < 4; ++dir) {
                    int r3 = r + dr[dir] * 3;
                    int c3 = c + dc[dir] * 3;
                    if (r3 >= 0 && r3 < r_cnt && c3 >= 0 && c3 < c_cnt) {
                        score += evaluate_line(
                            grid[r][c],
                            grid[r + dr[dir]][c + dc[dir]],
                            grid[r + dr[dir] * 2][c + dc[dir] * 2],
                            grid[r3][c3],
                            ai_sym,
                            opp_sym
                        );
                    }
                }
            }
        }
        return score;
    }

    int r_cnt = static_cast<int>(grid.size());
    int c_cnt = r_cnt > 0 ? static_cast<int>(grid[0].size()) : 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (int r = 0; r < r_cnt; ++r) {
            for (int c = 0; c < c_cnt; ++c) {
                if (grid[r][c] == ObstaclesBoard::EMPTY_CELL) {
                    grid[r][c] = ai_sym;
                    int val = minimax(grid, depth + 1, max_depth, false, alpha, beta, ai_sym, opp_sym);
                    grid[r][c] = ObstaclesBoard::EMPTY_CELL;
                    best = std::max(best, val);
                    alpha = std::max(alpha, best);
                    if (beta <= alpha) {
                        return best;
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::min()) ? 0 : best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (int r = 0; r < r_cnt; ++r) {
            for (int c = 0; c < c_cnt; ++c) {
                if (grid[r][c] == ObstaclesBoard::EMPTY_CELL) {
                    grid[r][c] = opp_sym;
                    int val = minimax(grid, depth + 1, max_depth, true, alpha, beta, ai_sym, opp_sym);
                    grid[r][c] = ObstaclesBoard::EMPTY_CELL;
                    best = std::min(best, val);
                    beta = std::min(beta, best);
                    if (beta <= alpha) {
                        return best;
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::max()) ? 0 : best;
    }
}

std::optional<bgf::Move<char>> ObstaclesSmartAI::choose_move() {
    const ObstaclesBoard* b = obstacles_board_;
    if (!b) {
        b = dynamic_cast<const ObstaclesBoard*>(this->get_board_ptr());
    }
    if (!b) {
        return std::nullopt;
    }
    obstacles_board_ = b;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    auto moves = b->get_valid_moves(ai_sym);
    if (moves.empty()) {
        return std::nullopt;
    }

    // 1. فوز فوري لو متاح
    for (const auto& m : moves) {
        auto copy_grid = b->get_board_matrix();
        copy_grid[m.get_x()][m.get_y()] = ai_sym;
        if (check_grid_four(copy_grid, ai_sym)) {
            return m;
        }
    }

    // 2. منع فوز فوري للخصم لو متاح
    for (const auto& m : moves) {
        auto copy_grid = b->get_board_matrix();
        copy_grid[m.get_x()][m.get_y()] = opp_sym;
        if (check_grid_four(copy_grid, opp_sym)) {
            return bgf::Move<char>(m.get_x(), m.get_y(), ai_sym);
        }
    }

    // 3. Minimax مع Alpha-Beta بعمق 3 لسرعة واستجابة كويسة على 6x6
    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        auto copy_grid = b->get_board_matrix();
        copy_grid[m.get_x()][m.get_y()] = ai_sym;
        int score = minimax(copy_grid, 1, 3, false, alpha, beta, ai_sym, opp_sym);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

ObstaclesConsoleUI::ObstaclesConsoleUI(int width)
    : bgf::ConsoleUI<char>(width) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    display_message("=== Obstacles Tic-Tac-Toe (6x6) ===");

    std::string p1_name = prompt_player_name("Player 1 (X)");
    bgf::PlayerType p1_type = prompt_player_type("Player 1 (X)");

    std::string p2_name = prompt_player_name("Player 2 (O)");
    bgf::PlayerType p2_type = prompt_player_type("Player 2 (O)");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<ObstaclesSmartAI>(name, sym);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, type);
    };

    return {
        make_player(p1_name, 'X', p1_type),
        make_player(p2_name, 'O', p2_type)
    };
}

std::optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0 to 5): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return bgf::Move<char>(r, c, player.get_symbol());
}