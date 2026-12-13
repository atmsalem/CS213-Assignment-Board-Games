#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr int SIZE = 7;
    static constexpr int MAX_MOVES = 25;
    static constexpr char BLANK = ' ';
    static constexpr char BLOCKED = '#';

    bool is_diamond_cell(int x, int y) const;
    bool has_line_in_direction(char symbol, int dx, int dy, int target_len) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondAIPlayer : public bgf::Player<char> {
private:
    char get_opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};