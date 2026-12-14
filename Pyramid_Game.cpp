
#include "Pyramid_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

using namespace std;

namespace {

bool valid_position(int r, int c) {
    if (r == 0) return c == 2;
    if (r == 1) return c >= 1 && c <= 3;
    if (r == 2) return c >= 0 && c <= 4;
    return false;
}

bool has_three(const PyramidBoard& b, char sym) {
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 5; c++)
            for (int d = 0; d < 4; d++) {
                int r2 = r + dr[d];
                int c2 = c + dc[d];
                int r3 = r + 2 * dr[d];
                int c3 = c + 2 * dc[d];

                if (valid_position(r, c) &&
                    valid_position(r2, c2) &&
                    valid_position(r3, c3) &&
                    b.get_cell(r, c) == sym &&
                    b.get_cell(r2, c2) == sym &&
                    b.get_cell(r3, c3) == sym)
                    return true;
            }

    return false;
}

}

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, ' ') {}

bool PyramidBoard::update_board(const bgf::Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();
    char sym = m.get_symbol();

    if (!valid_position(r, c) ||
        (sym != 'X' && sym != 'O') ||
        board[r][c] != ' ')
        return false;

    board[r][c] = sym;
    n_moves++;

    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& p) const {
    return has_three(*this, p.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& p) const {
    return !is_win(p) && n_moves == 9;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();

    if (!valid_position(r, c) || board[r][c] != m.get_symbol())
        return false;

    board[r][c] = ' ';
    n_moves--;

    return true;
}

unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return make_unique<PyramidBoard>(*this);
}

vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char sym) const {
    vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 5; c++)
            if (valid_position(r, c) && board[r][c] == ' ')
                moves.emplace_back(r, c, sym);

    return moves;
}

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2>
PyramidConsoleUI::setup_players() {
    auto create = [this](string label, char sym)
        -> shared_ptr<bgf::Player<char>> {

        string name = prompt_player_name(label);
        auto type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
            return make_shared<PyramidSmartAI>(name, sym);

        if (type == bgf::PlayerType::RANDOM)
            return make_shared<bgf::RandomPlayer<char>>(name, sym);

        return make_shared<bgf::Player<char>>(
            name, sym, bgf::PlayerType::HUMAN);
    };

    return {
        create("Player 1 (X)", 'X'),
        create("Player 2 (O)", 'O')
    };
}

optional<bgf::Move<char>>
PyramidConsoleUI::get_human_move(const bgf::Player<char>& p) {
    int r, c;

    cout << p.get_name() << " (" << p.get_symbol()
         << "), enter row and column: ";

    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return bgf::Move<char>(r, c, p.get_symbol());
}

PyramidSmartAI::PyramidSmartAI(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI),
      opponent_symbol(symbol == 'X' ? 'O' : 'X') {}

int PyramidSmartAI::evaluate_board(const PyramidBoard& b) const {
    if (has_three(b, get_symbol())) return 100;
    if (has_three(b, opponent_symbol)) return -100;
    return 0;
}

int PyramidSmartAI::minimax(
    PyramidBoard& b, int depth, int alpha, int beta,
    bool maximizing) const {

    if (has_three(b, get_symbol()))
        return 100 + depth;

    if (has_three(b, opponent_symbol))
        return -100 - depth;

    if (depth == 0)
    return evaluate_board(b);

    char sym = maximizing ? get_symbol() : opponent_symbol;
    auto moves = b.get_valid_moves(sym);

    if (moves.empty())
        return evaluate_board(b);

    int best = maximizing
        ? numeric_limits<int>::min()
        : numeric_limits<int>::max();

    for (const auto& m : moves) {
        if (!b.update_board(m)) continue;

        int score = minimax(b, depth - 1, alpha, beta, !maximizing);
        b.undo_move(m);

        if (maximizing) {
            best = max(best, score);
            alpha = max(alpha, best);
        } else {
            best = min(best, score);
            beta = min(beta, best);
        }

        if (beta <= alpha) break;
    }

    return best;
}

optional<bgf::Move<char>> PyramidSmartAI::choose_move() {
    const auto* base = get_board_ptr();
    if (!base) return nullopt;

    auto copy = base->clone();
    auto* b = dynamic_cast<PyramidBoard*>(copy.get());

    if (!b) return nullopt;

    auto moves = b->get_valid_moves(get_symbol());
    if (moves.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    for (const auto& m : moves) {
        if (!b->update_board(m)) continue;

        int score = minimax(
            *b, 8,
            numeric_limits<int>::min(),
            numeric_limits<int>::max(),
            false
        );

        b->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}
