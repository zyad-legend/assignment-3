#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class PyramidBoard : public bgf::Board<char>
{
private:
    bool has_three(char symbol) const;

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;
};

class PyramidSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(bgf::Board<char>& board, int depth, bool is_maximizing,
        int alpha, int beta, char ai_sym, char opp_sym) const;

public:
    PyramidSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidUI : public bgf::ConsoleUI<char>
{
public:
    PyramidUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};