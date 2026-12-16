#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class DiamondBoard : public bgf::Board<char>
{
private:
    bool is_inside_diamond(int r, int c) const;
    bool has_line_of_length(char symbol, int target_len, int dir) const;
    bool check_diamond_win(char symbol) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;

    int count_lines_of_length(char symbol, int target_len) const;
};

class DiamondSmartPlayer : public bgf::Player<char>
{
private:
    int evaluate_board(const DiamondBoard& board, char ai_sym, char opp_sym) const;

    int minimax(DiamondBoard& board, int depth, int max_depth,
        bool is_maximizing, int alpha, int beta,
        char ai_sym, char opp_sym) const;

public:
    DiamondSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondUI : public bgf::ConsoleUI<char>
{
public:
    DiamondUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};