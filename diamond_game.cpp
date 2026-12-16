#include "diamond_game.h"
#include <iostream>
#include <cmath>
#include <limits>
#include <algorithm>

bool DiamondBoard::is_inside_diamond(int r, int c) const
{
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, '#')
{
    // تهيئة الـ 25 خانة الواقعة داخل شكل المعين (Diamond)
    for (int r = 0; r < 7; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (is_inside_diamond(r, c))
                board[r][c] = ' ';
        }
    }
}

bool DiamondBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != ' ') // يرفض الخانات المحجوزة والخانات خارج المعين '#'
        return false;
    if (symbol != 'X' && symbol != 'O')
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || (board[x][y] != 'X' && board[x][y] != 'O'))
        return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool DiamondBoard::has_line_of_length(char symbol, int target_len, int dir) const
{
    // الاتجاهات الأربعة:
    // 0: أفقي (0, 1) | 1: رأسي (1, 0) | 2: قطر رئيسي (1, 1) | 3: قطر فرعي (1, -1)
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < 7; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (board[r][c] != symbol)
                continue;

            int count = 0;
            int nr = r;
            int nc = c;
            while (in_bounds(nr, nc) && board[nr][nc] == symbol)
            {
                count++;
                if (count >= target_len)
                    return true;
                nr += dr[dir];
                nc += dc[dir];
            }
        }
    }
    return false;
}

bool DiamondBoard::check_diamond_win(char symbol) const
{
    // الفوز يتطلب خطًا من 3 رموز وخطًا من 4 رموز في اتجاهين مختلفين
    for (int dir3 = 0; dir3 < 4; dir3++)
    {
        if (!has_line_of_length(symbol, 3, dir3))
            continue;

        for (int dir4 = 0; dir4 < 4; dir4++)
        {
            if (dir3 != dir4 && has_line_of_length(symbol, 4, dir4))
                return true;
        }
    }
    return false;
}

int DiamondBoard::count_lines_of_length(char symbol, int target_len) const
{
    int dirs = 0;
    for (int d = 0; d < 4; d++)
    {
        if (has_line_of_length(symbol, target_len, d))
            dirs++;
    }
    return dirs;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const
{
    return check_diamond_win(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 25 && !check_diamond_win('X') && !check_diamond_win('O');
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const
{
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 7; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (board[r][c] == ' ')
                moves.emplace_back(r, c, symbol);
        }
    }

    // ترتيب الحركات الأقرب لمركز المعين (3, 3) أولًا لتسريع تقليم Alpha-Beta
    std::sort(moves.begin(), moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        int dist_a = std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3);
        int dist_b = std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
        return dist_a < dist_b;
        });

    return moves;
}

// ==================== Smart AI ====================

DiamondSmartPlayer::DiamondSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int DiamondSmartPlayer::evaluate_board(const DiamondBoard& board,
    char ai_sym, char opp_sym) const
{
    int score = 0;

    // السيطرة على مركز المعين تفتح 4 اتجاهات في نفس الوقت
    if (board.get_cell(3, 3) == ai_sym) score += 15;
    else if (board.get_cell(3, 3) == opp_sym) score -= 15;

    score += board.count_lines_of_length(ai_sym, 4) * 50;
    score += board.count_lines_of_length(ai_sym, 3) * 20;

    score -= board.count_lines_of_length(opp_sym, 4) * 60;
    score -= board.count_lines_of_length(opp_sym, 3) * 25;

    return score;
}

int DiamondSmartPlayer::minimax(DiamondBoard& board, int depth, int max_depth,
    bool is_maximizing, int alpha, int beta,
    char ai_sym, char opp_sym) const
{
    bgf::Player<char> ai_dummy("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_dummy))  return 10000 - depth * 50;
    if (board.is_win(opp_dummy)) return depth * 50 - 10000;
    if (board.is_draw(ai_dummy)) return 0;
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

std::optional<bgf::Move<char>> DiamondSmartPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    auto cloned = base->clone();
    auto* sim = dynamic_cast<DiamondBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = sim->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    int search_depth = (sim->get_n_moves() >= 15) ? 5 : 3;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves)
    {
        sim->update_board(move);
        int score = minimax(*sim, 0, search_depth, false,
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

DiamondUI::DiamondUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondUI::setup_players()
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
                return std::make_shared<DiamondSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> DiamondUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    const bgf::Board<char>* game_board = player.get_board_ptr();

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter row (0-6) and column (0-6): ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (x < 0 || x > 6 || y < 0 || y > 6)
        {
            std::cout << "Position out of range (0-6)!\n";
            continue;
        }

        if (game_board)
        {
            char cell = game_board->get_cell(x, y);
            if (cell == '#')
            {
                std::cout << "This cell is outside the diamond!\n";
                continue;
            }
            if (cell != ' ')
            {
                std::cout << "This cell is already occupied!\n";
                continue;
            }
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
}   