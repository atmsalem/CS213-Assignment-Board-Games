#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
private:
    static constexpr int SIZE = 3;
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);
    bool is_valid_three_letter_word(char c1, char c2, char c3) const;
    bool forms_valid_word() const;

public:
    explicit WordBoard(const std::string& dict_path = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordSmartAI : public bgf::Player<char> {
private:
    const WordBoard* board_ptr;
    char ai_symbol;
    int max_depth;

    std::vector<char> get_candidate_letters() const;
    int score_state(const WordBoard& sim_board, int depth, bool is_ai_turn) const;
    int search_best(WordBoard& sim_board, int depth, bool is_ai_turn, int alpha, int beta) const;

public:
    WordSmartAI(const std::string& name, char symbol, const WordBoard* board, int depth = 2);

    void set_board(const WordBoard* board) { board_ptr = board; }
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};