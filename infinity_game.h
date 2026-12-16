#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <deque>
#include <array>
#include <memory>
#include <optional>
#include <utility>

class InfinityBoard : public bgf::Board<char>
{
private:
    struct UndoEntry {
        int x;
        int y;
        char symbol;
        std::optional<std::pair<int, int>> removed_oldest;
    };

    std::deque<std::pair<int, int>> x_pieces;
    std::deque<std::pair<int, int>> o_pieces;
    std::vector<UndoEntry> history;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;
};

class InfinitySmartPlayer : public bgf::Player<char>
{
private:
    int minimax(bgf::Board<char>& board, int depth, int max_depth, bool is_maximizing,
        int alpha, int beta, char ai_sym, char opp_sym) const;

public:
    InfinitySmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityUI : public bgf::ConsoleUI<char>
{
public:
    InfinityUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};