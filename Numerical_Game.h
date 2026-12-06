#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    bool used_numbers[10];

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_lose(const bgf::Player<int>& player) const override { return false; }
    bool is_draw(const bgf::Player<int>& player) const override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
};