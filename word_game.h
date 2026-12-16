#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <unordered_set>
#include <string>
#include <memory>
#include <optional>

class WordBoard : public bgf::Board<char>
{
private:
    std::unordered_set<std::string> dictionary;

    void load_dictionary();
    bool is_valid_word(const std::string& word) const;
    bool has_any_word() const;

public:
    WordBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;

    const std::unordered_set<std::string>& get_dictionary() const { return dictionary; }
};

class WordSmartPlayer : public bgf::Player<char>
{
public:
    WordSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordUI : public bgf::ConsoleUI<char>
{
public:
    WordUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};