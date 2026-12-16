#include "four_by_four.h"
#include <iostream>
#include <cmath>
#include <limits>
#include <algorithm>

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, ' ')
{
    // التوزيع الابتدائي للقطع حسب قواعد اللعبة
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move)
{
    if (!move.has_origin())
        return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y))
        return false;
    if (board[from_x][from_y] != symbol)
        return false;
    if (board[to_x][to_y] != ' ')
        return false;

    // الحركة المسموحة: خطوة واحدة أفقيًا أو رأسيًا فقط
    int dist = std::abs(to_x - from_x) + std::abs(to_y - from_y);
    if (dist != 1)
        return false;

    board[from_x][from_y] = ' ';
    board[to_x][to_y] = symbol;
    n_moves++;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move)
{
    if (!move.has_origin())
        return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y))
        return false;
    if (board[to_x][to_y] != symbol || board[from_x][from_y] != ' ')
        return false;

    board[to_x][to_y] = ' ';
    board[from_x][from_y] = symbol;
    n_moves--;
    return true;
}

bool FourByFourBoard::has_three(char symbol) const
{
    // أفقي
    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c <= 1; c++)
        {
            if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol)
                return true;
        }
    }

    // رأسي
    for (int r = 0; r <= 1; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol)
                return true;
        }
    }

    // قطري نازل لليمين
    for (int r = 0; r <= 1; r++)
    {
        for (int c = 0; c <= 1; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol)
                return true;
        }
    }

    // قطري صاعد لليمين
    for (int r = 2; r < 4; r++)
    {
        for (int c = 0; c <= 1; c++)
        {
            if (board[r][c] == symbol && board[r - 1][c + 1] == symbol && board[r - 2][c + 2] == symbol)
                return true;
        }
    }

    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const
{
    return has_three(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const
{
    // حد أقصى 60 نقلة لتفادي الدوران اللانهائي في اللعب العشوائي
    return n_moves >= 60 && !has_three('X') && !has_three('O');
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const
{
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (board[r][c] != symbol)
                continue;

            for (int k = 0; k < 4; k++)
            {
                int nr = r + dr[k];
                int nc = c + dc[k];
                if (in_bounds(nr, nc) && board[nr][nc] == ' ')
                    moves.emplace_back(nr, nc, symbol, r, c);
            }
        }
    }
    return moves;
}

// ==================== Smart AI ====================

FourByFourSmartPlayer::FourByFourSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int FourByFourSmartPlayer::evaluate_board(const FourByFourBoard& board,
    char ai_sym, char opp_sym) const
{
    int score = 0;
    const auto& m = board.get_board_matrix();

    // تفضيل السيطرة على المربعات الأربعة الوسطى
    for (int r = 1; r <= 2; r++)
    {
        for (int c = 1; c <= 2; c++)
        {
            if (m[r][c] == ai_sym) score += 10;
            else if (m[r][c] == opp_sym) score -= 10;
        }
    }

    return score;
}

int FourByFourSmartPlayer::minimax(FourByFourBoard& board, int depth, int max_depth,
    bool is_maximizing, int alpha, int beta,
    char ai_sym, char opp_sym) const
{
    bgf::Player<char> ai_dummy("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_dummy))  return 1000 - depth * 10;
    if (board.is_win(opp_dummy)) return depth * 10 - 1000;
    if (depth >= max_depth)      return evaluate_board(board, ai_sym, opp_sym);

    char turn_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = board.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    if (is_maximizing)
    {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves)
        {
            board.update_board(move);
            int val = minimax(board, depth + 1, max_depth, false, alpha, beta, ai_sym, opp_sym);
            board.undo_move(move);

            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else
    {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves)
        {
            board.update_board(move);
            int val = minimax(board, depth + 1, max_depth, true, alpha, beta, ai_sym, opp_sym);
            board.undo_move(move);

            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourSmartPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    auto cloned = base->clone();
    auto* sim = dynamic_cast<FourByFourBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = sim->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves)
    {
        sim->update_board(move);
        int score = minimax(*sim, 0, 5, false,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            ai_sym, opp_sym);
        sim->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== UI ====================

FourByFourUI::FourByFourUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourUI::setup_players()
{
    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>>
        {
            if (type == bgf::PlayerType::HUMAN)
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            if (type == bgf::PlayerType::AI)
                return std::make_shared<FourByFourSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> FourByFourUI::get_human_move(const bgf::Player<char>& player)
{
    int from_x, from_y, to_x, to_y;
    const bgf::Board<char>* game_board = player.get_board_ptr();

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter from_row from_col to_row to_col (0-3): ";

        if (!(std::cin >> from_x >> from_y >> to_x >> to_y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3 ||
            to_x < 0 || to_x > 3 || to_y < 0 || to_y > 3)
        {
            std::cout << "Coordinates must be between 0 and 3!\n";
            continue;
        }

        if (game_board && game_board->get_cell(from_x, from_y) != player.get_symbol())
        {
            std::cout << "You must select one of your own pieces!\n";
            continue;
        }

        if (game_board && game_board->get_cell(to_x, to_y) != ' ')
        {
            std::cout << "Target cell must be empty!\n";
            continue;
        }

        if (std::abs(to_x - from_x) + std::abs(to_y - from_y) != 1)
        {
            std::cout << "You can only move 1 step horizontally or vertically!\n";
            continue;
        }

        return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
    }
}