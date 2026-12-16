#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class FourInARowBoard : public bgf::Board<char>
{
private:
    bool has_four(char symbol) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;

    // ترجع رقم الصف المتاح للوقوع في العمود col، أو -1 إذا كان العمود ممتلئًا
    int get_drop_row(int col) const;
};

class FourInARowSmartPlayer : public bgf::Player<char>
{
private:
    int evaluate_window(char c1, char c2, char c3, char c4, char ai_sym, char opp_sym) const;
    int evaluate_board(const FourInARowBoard& board, char ai_sym, char opp_sym) const;

    int minimax(FourInARowBoard& board, int depth, int max_depth,
        bool is_maximizing, int alpha, int beta,
        char ai_sym, char opp_sym) const;

public:
    FourInARowSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowUI : public bgf::ConsoleUI<char>
{
public:
    FourInARowUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};