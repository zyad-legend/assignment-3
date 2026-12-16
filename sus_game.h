#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

class SUSBoard : public bgf::Board<char>
{
private:
    // سجل الحركات للتراجع الدقيق في الـ Minimax (يحفظ الإحداثيات وكم نقطة أضافتها الحركة)
    struct MoveRecord {
        int x;
        int y;
        char symbol;
        int points_earned;
    };

    int s_score = 0; // نقاط اللاعب الأول ('S')
    int u_score = 0; // نقاط اللاعب الثاني ('U')
    std::vector<MoveRecord> history;

    // يحسب عدد كلمات "SUS" الجديدة التي اكتملت بسبب وضع آخر رمز في (x, y)
    int count_new_sus(int x, int y) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;

    int get_s_score() const { return s_score; }
    int get_u_score() const { return u_score; }
};

class SUSSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(SUSBoard& board, int depth, bool is_maximizing,
        int alpha, int beta, char ai_sym, char opp_sym) const;

public:
    // يمرر PlayerType::AI للـ Base Constructor كما يطلب الـ Framework
    SUSSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
public:
    SUSConsoleUI();

    void display_board_matrix(
        const std::vector<std::vector<char>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};