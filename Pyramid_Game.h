
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <string>

class PyramidBoard : public bgf::Board<char> {
public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};

class PyramidSmartAI : public bgf::Player<char> {
private:
    char opponent_symbol;

    int evaluate_board(const PyramidBoard& board) const;
    int minimax(PyramidBoard& board, int depth,
                int alpha, int beta, bool maximizing) const;

public:
    PyramidSmartAI(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
