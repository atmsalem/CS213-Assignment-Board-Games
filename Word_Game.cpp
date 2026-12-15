#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
char to_upper_char(char ch) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
}
}

void WordBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return;
    }

    std::string word;
    while (file >> word) {
        if (word.size() == 3) {
            bool all_alpha = true;
            for (char& ch : word) {
                if (!std::isalpha(static_cast<unsigned char>(ch))) {
                    all_alpha = false;
                    break;
                }
                ch = to_upper_char(ch);
            }
            if (all_alpha) {
                dictionary.insert(word);
            }
        }
    }
}

bool WordBoard::is_valid_three_letter_word(char c1, char c2, char c3) const {
    if (c1 == BLANK || c2 == BLANK || c3 == BLANK) {
        return false;
    }
    std::string word;
    word.push_back(to_upper_char(c1));
    word.push_back(to_upper_char(c2));
    word.push_back(to_upper_char(c3));
    return dictionary.find(word) != dictionary.end();
}

bool WordBoard::forms_valid_word() const {
    for (int i = 0; i < SIZE; ++i) {
        if (is_valid_three_letter_word(board[i][0], board[i][1], board[i][2]) ||
            is_valid_three_letter_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return is_valid_three_letter_word(board[0][0], board[1][1], board[2][2]) ||
           is_valid_three_letter_word(board[0][2], board[1][1], board[2][0]);
}

WordBoard::WordBoard(const std::string& dict_path)
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
    load_dictionary(dict_path);
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = to_upper_char(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    return forms_valid_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == SIZE * SIZE && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(static_cast<std::size_t>(SIZE * SIZE - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    char chosen = std::isalpha(static_cast<unsigned char>(symbol)) ? to_upper_char(symbol) : ch;
                    moves.emplace_back(i, j, chosen);
                }
            }
        }
    }
    return moves;
}

WordSmartAI::WordSmartAI(const std::string& name, char symbol, const WordBoard* board, int depth)
    : bgf::Player<char>(name, to_upper_char(symbol), bgf::PlayerType::AI),
      board_ptr(board),
      ai_symbol(to_upper_char(symbol)),
      max_depth(depth) {
}

std::vector<char> WordSmartAI::get_candidate_letters() const {
    std::vector<char> letters;
    letters.reserve(26);
    for (char ch = 'A'; ch <= 'Z'; ++ch) {
        letters.push_back(ch);
    }
    return letters;
}

int WordSmartAI::score_state(const WordBoard& sim_board, int depth, bool is_ai_turn) const {
    
    if (sim_board.is_win(*this)) {
        return is_ai_turn ? (-1000 - depth * 10) : (1000 + depth * 10);
    }
    return 0;
}

int WordSmartAI::search_best(WordBoard& sim_board, int depth, bool is_ai_turn, int alpha, int beta) const {
    if (sim_board.is_win(*this)) {
        return score_state(sim_board, depth, is_ai_turn);
    }
    if (depth == 0 || sim_board.get_valid_moves('A').empty()) {
        return 0;
    }

    const auto& grid = sim_board.get_board_matrix();
    auto letters = get_candidate_letters();

    if (is_ai_turn) {
        int best = std::numeric_limits<int>::min();
        for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
            for (int c = 0; c < static_cast<int>(grid[r].size()); ++c) {
                if (grid[r][c] == ' ') {
                    for (char ch : letters) {
                        bgf::Move<char> mv(r, c, ch);
                        if (!sim_board.update_board(mv)) continue;
                        int val = search_best(sim_board, depth - 1, false, alpha, beta);
                        sim_board.undo_move(mv);

                        best = std::max(best, val);
                        alpha = std::max(alpha, best);
                        if (beta <= alpha) return best;
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::min()) ? 0 : best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
            for (int c = 0; c < static_cast<int>(grid[r].size()); ++c) {
                if (grid[r][c] == ' ') {
                    for (char ch : letters) {
                        bgf::Move<char> mv(r, c, ch);
                        if (!sim_board.update_board(mv)) continue;
                        int val = search_best(sim_board, depth - 1, true, alpha, beta);
                        sim_board.undo_move(mv);

                        best = std::min(best, val);
                        beta = std::min(beta, best);
                        if (beta <= alpha) return best;
                    }
                }
            }
        }
        return (best == std::numeric_limits<int>::max()) ? 0 : best;
    }
}

std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    if (!board_ptr) {
        return std::nullopt;
    }

    auto cloned = board_ptr->clone();
    auto* sim_board = dynamic_cast<WordBoard*>(cloned.get());
    if (!sim_board) {
        return std::nullopt;
    }

    const auto& grid = sim_board->get_board_matrix();
    auto letters = get_candidate_letters();

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
        for (int c = 0; c < static_cast<int>(grid[r].size()); ++c) {
            if (grid[r][c] == ' ') {
                for (char ch : letters) {
                    bgf::Move<char> mv(r, c, ch);
                    if (!sim_board->update_board(mv)) continue;

                    
                    if (sim_board->is_win(*this)) {
                        sim_board->undo_move(mv);
                        return mv;
                    }

                    int val = search_best(*sim_board, max_depth - 1, false,
                                          std::numeric_limits<int>::min(),
                                          std::numeric_limits<int>::max());
                    sim_board->undo_move(mv);

                    if (!best_move.has_value() || val > best_score) {
                        best_score = val;
                        best_move = mv;
                    }
                }
            }
        }
    }

    return best_move;
}

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char placeholder_sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, placeholder_sym);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<WordSmartAI>(name, placeholder_sym, nullptr, 2);
        }
        return std::make_shared<bgf::Player<char>>(name, placeholder_sym, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1", 'A'),
        create_player("Player 2", 'B')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;

    std::cout << "\n" << player.get_name()
              << ", enter row (0-2), col (0-2), and letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and a letter (A-Z): ";
    }

    return bgf::Move<char>(x, y, to_upper_char(letter));
}