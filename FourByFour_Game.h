#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFour : public bgf::Board<char> {
private:
    char blank_symbol = ' ';

public:
    FourByFour();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

class FourByFourSmartAI : public bgf::Player<char> {
private:
    char opponent_symbol;
    int max_depth;

    int evaluate_board(const FourByFour& b) const;
    int count_lines(const FourByFour& b, char sym) const;
    int minimax(FourByFour& b, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourByFourSmartAI(std::string name, char symbol, int depth = 4);
    std::optional<bgf::Move<char>> choose_move() override;
};
