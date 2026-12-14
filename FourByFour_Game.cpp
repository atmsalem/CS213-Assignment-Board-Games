#include "FourByFour_Game.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

using namespace std;

namespace {

bool has_three(const FourByFour& b, char sym) {
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            for (int d = 0; d < 4; d++) {
                int er = r + 2 * dr[d];
                int ec = c + 2 * dc[d];

                if (b.in_bounds(er, ec) &&
                    b.get_cell(r, c) == sym &&
                    b.get_cell(r + dr[d], c + dc[d]) == sym &&
                    b.get_cell(er, ec) == sym)
                    return true;
            }

    return false;
}

}

FourByFour::FourByFour() : bgf::Board<char>(4, 4, ' ') {
    board[0] = {'X', 'O', 'X', 'O'};
    board[3] = {'O', 'X', 'O', 'X'};
}

bool FourByFour::update_board(const bgf::Move<char>& m) {
    auto origin = m.get_origin();

    if (!origin) return false;

    int fx = origin->first, fy = origin->second;
    int tx = m.get_x(), ty = m.get_y();
    char sym = m.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty) ||
        (sym != 'X' && sym != 'O') ||
        board[fx][fy] != sym || board[tx][ty] != ' ' ||
        abs(tx - fx) + abs(ty - fy) != 1)
        return false;

    board[fx][fy] = ' ';
    board[tx][ty] = sym;
    n_moves++;

    return true;
}

bool FourByFour::undo_move(const bgf::Move<char>& m) {
    auto origin = m.get_origin();

    if (!origin) return false;

    int fx = origin->first, fy = origin->second;
    int tx = m.get_x(), ty = m.get_y();
    char sym = m.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty) ||
        board[tx][ty] != sym || board[fx][fy] != ' ')
        return false;

    board[fx][fy] = sym;
    board[tx][ty] = ' ';

    if (n_moves > 0) n_moves--;

    return true;
}

bool FourByFour::is_win(const bgf::Player<char>& p) const {
    return has_three(*this, p.get_symbol());
}

bool FourByFour::is_draw(const bgf::Player<char>& p) const {
    return !is_win(p) && n_moves >= 120;
}

unique_ptr<bgf::Board<char>> FourByFour::clone() const {
    return make_unique<FourByFour>(*this);
}

vector<bgf::Move<char>> FourByFour::get_valid_moves(char sym) const {
    vector<bgf::Move<char>> moves;
    const int dr[] = {-1, 1, 0, 0};
    const int dc[] = {0, 0, -1, 1};

    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (board[r][c] == sym)
                for (int d = 0; d < 4; d++) {
                    int nr = r + dr[d], nc = c + dc[d];

                    if (in_bounds(nr, nc) && board[nr][nc] == ' ')
                        moves.emplace_back(nr, nc, sym, r, c);
                }

    return moves;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(4) {}

array<shared_ptr<bgf::Player<char>>, 2>
FourByFourConsoleUI::setup_players() {
    auto create = [this](string label, char sym)
        -> shared_ptr<bgf::Player<char>> {

        string name = prompt_player_name(label);
        auto type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
            return make_shared<FourByFourSmartAI>(name, sym, 4);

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
FourByFourConsoleUI::get_human_move(const bgf::Player<char>& p) {
    int fx, fy, tx, ty;

    cout << p.get_name() << " (" << p.get_symbol()
         << "), enter from_row from_col to_row to_col: ";

    if (!(cin >> fx >> fy >> tx >> ty)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return bgf::Move<char>(tx, ty, p.get_symbol(), fx, fy);
}

FourByFourSmartAI::FourByFourSmartAI(
    string name, char symbol, int depth)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI),
      opponent_symbol(symbol == 'X' ? 'O' : 'X'),
      max_depth(max(1, depth)) {}

int FourByFourSmartAI::count_lines(
    const FourByFour& b, char sym) const {
    int score = 0;
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            for (int d = 0; d < 4; d++) {
                int er = r + 2 * dr[d];
                int ec = c + 2 * dc[d];

                if (!b.in_bounds(er, ec)) continue;

                int own = 0, blocked = 0;

                for (int k = 0; k < 3; k++) {
                    char cell = b.get_cell(
                        r + k * dr[d], c + k * dc[d]);

                    if (cell == sym) own++;
                    else if (cell != ' ') blocked++;
                }

                if (!blocked)
                    score += (own == 1 ? 1 : own == 2 ? 10 : own == 3 ? 100 : 0);
            }

    return score;
}

int FourByFourSmartAI::evaluate_board(const FourByFour& b) const {
    if (has_three(b, get_symbol())) return 100000;
    if (has_three(b, opponent_symbol)) return -100000;

    return count_lines(b, get_symbol()) -
           count_lines(b, opponent_symbol);
}

int FourByFourSmartAI::minimax(
    FourByFour& b, int depth, int alpha, int beta,
    bool maximizing) const {

    if (has_three(b, get_symbol())) return 100000 + depth;
    if (has_three(b, opponent_symbol)) return -100000 - depth;
    if (depth == 0) return evaluate_board(b);

    char sym = maximizing ? get_symbol() : opponent_symbol;
    auto moves = b.get_valid_moves(sym);

    if (moves.empty()) return evaluate_board(b);

    int best = maximizing ? numeric_limits<int>::min()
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

optional<bgf::Move<char>> FourByFourSmartAI::choose_move() {
    const auto* base = get_board_ptr();
    if (!base) return nullopt;

    auto copy = base->clone();
    auto* b = dynamic_cast<FourByFour*>(copy.get());
    if (!b) return nullopt;

    auto moves = b->get_valid_moves(get_symbol());
    if (moves.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    for (const auto& m : moves) {
        if (!b->update_board(m)) continue;

        int score = minimax(
            *b, max_depth - 1,
            numeric_limits<int>::min(),
            numeric_limits<int>::max(), false);

        b->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}