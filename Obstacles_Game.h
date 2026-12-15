#ifndef OBSTACLES_GAME_H
#define OBSTACLES_GAME_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

class ObstaclesBoard : public bgf::Board<char> {
public:
    static constexpr char EMPTY_CELL = '.';
    static constexpr char OBSTACLE_CELL = '#';

private:
    int completed_turns_ = 0;
    std::mt19937 rng_;

    bool check_four_in_row(char symbol) const;
    std::vector<std::pair<int, int>> get_empty_cells() const;
    void add_random_obstacles(int count);

public:
    ObstaclesBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_four_in_row(char symbol) const;
    int get_completed_turns() const;
};

class ObstaclesSmartAI : public bgf::Player<char> {
private:
    const ObstaclesBoard* obstacles_board_ = nullptr;

    int evaluate_board(char ai_sym, char opp_sym) const;
    int evaluate_line(char a, char b, char c, char d, char ai_sym, char opp_sym) const;
    int minimax(std::vector<std::vector<char>>& grid,
                int depth,
                int max_depth,
                bool is_maximizing,
                int alpha,
                int beta,
                char ai_sym,
                char opp_sym) const;
    bool check_grid_four(const std::vector<std::vector<char>>& grid, char sym) const;
    bool is_grid_full(const std::vector<std::vector<char>>& grid) const;

public:
    ObstaclesSmartAI(std::string name, char symbol, const ObstaclesBoard* board = nullptr);
    void set_board(const ObstaclesBoard* board);
    std::optional<bgf::Move<char>> choose_move() override;
};

class ObstaclesConsoleUI : public bgf::ConsoleUI<char> {
public:
    explicit ObstaclesConsoleUI(int width = 3);
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif 