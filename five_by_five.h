#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class FiveByFiveBoard : public bgf::Board<char>
{
public:
    FiveByFiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;

    // يحسب إجمالي عدد سلاسل (3 متتالية) لصاحب الرمز symbol على اللوحة
    int count_three_in_a_row(char symbol) const;
};

class FiveByFiveSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(FiveByFiveBoard& board, int depth, int max_depth,
        bool is_maximizing, int alpha, int beta,
        char ai_sym, char opp_sym) const;

public:
    FiveByFiveSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveUI : public bgf::ConsoleUI<char>
{
public:
    FiveByFiveUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};