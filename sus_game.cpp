#include "sus_game.h"
#include <iostream>
#include <limits>
#include <algorithm>

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, ' ')
{
}

int SUSBoard::count_new_sus(int x, int y) const
{
    int gained = 0;

    // فحص الصف x
    if (board[x][0] == 'S' && board[x][1] == 'U' && board[x][2] == 'S')
        gained++;

    // فحص العمود y
    if (board[0][y] == 'S' && board[1][y] == 'U' && board[2][y] == 'S')
        gained++;

    // فحص القطر الرئيسي إذا كانت الخانة تقع عليه
    if (x == y)
    {
        if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S')
            gained++;
    }

    // فحص القطر الفرعي إذا كانت الخانة تقع عليه
    if (x + y == 2)
    {
        if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S')
            gained++;
    }

    return gained;
}

bool SUSBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != ' ')
        return false;
    if (symbol != 'S' && symbol != 'U')
        return false;

    board[x][y] = symbol;
    n_moves++;

    // حساب النقاط المكتسبة من هذه الحركة وإضافتها للاعب صاحب الرمز
    int pts = count_new_sus(x, y);
    if (symbol == 'S')
        s_score += pts;
    else
        u_score += pts;

    history.push_back({ x, y, symbol, pts });
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move)
{
    if (history.empty())
        return false;

    MoveRecord last = history.back();
    history.pop_back();

    // خصم النقاط التي أُضيفت بسبب هذه الحركة تحديدًا
    if (last.symbol == 'S')
        s_score -= last.points_earned;
    else
        u_score -= last.points_earned;

    board[last.x][last.y] = ' ';
    n_moves--;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const
{
    // اللعبة تنتهي عند امتلاء الـ 9 خانات؛ الفائز هو صاحب النقاط الأعلى
    if (n_moves < 9)
        return false;

    if (player.get_symbol() == 'S')
        return s_score > u_score;
    return u_score > s_score;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const
{
    if (n_moves < 9)
        return false;

    if (player.get_symbol() == 'S')
        return s_score < u_score;
    return u_score < s_score;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && (s_score == u_score);
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const
{
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
                moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

// ==================== Smart AI (Minimax + Alpha-Beta) ====================

SUSSmartPlayer::SUSSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int SUSSmartPlayer::minimax(SUSBoard& board, int depth, bool is_maximizing,
    int alpha, int beta, char ai_sym, char opp_sym) const
{
    // عند امتلاء اللوحة نُقيّم النتيجة بفرق النقاط الفعلي لتعظيم المكسب
    if (board.get_n_moves() == 9)
    {
        int diff = (ai_sym == 'S')
            ? (board.get_s_score() - board.get_u_score())
            : (board.get_u_score() - board.get_s_score());

        if (diff > 0) return 100 + diff - depth;
        if (diff < 0) return -100 + diff + depth;
        return 0;
    }

    char turn_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = board.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves)
        {
            board.update_board(move);
            int score = minimax(board, depth + 1, false, alpha, beta, ai_sym, opp_sym);
            board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves)
        {
            board.update_board(move);
            int score = minimax(board, depth + 1, true, alpha, beta, ai_sym, opp_sym);
            board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move()
{
    const bgf::Board<char>* base_board = this->get_board_ptr();
    if (!base_board) return std::nullopt;

    auto cloned = base_board->clone();
    auto* sim_board = dynamic_cast<SUSBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'S') ? 'U' : 'S';

    auto moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            ai_sym, opp_sym);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== UI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

void SUSConsoleUI::display_board_matrix(
    const std::vector<std::vector<char>>& matrix) const
{
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players()
{
    std::string name1 = prompt_player_name("Player 1 (S)");
    bgf::PlayerType type1 = prompt_player_type("Player 1 (S)");

    std::string name2 = prompt_player_name("Player 2 (U)");
    bgf::PlayerType type2 = prompt_player_type("Player 2 (U)");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>>
        {
            if (type == bgf::PlayerType::HUMAN)
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            if (type == bgf::PlayerType::AI)
                return std::make_shared<SUSSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'S', type1), make_player(name2, 'U', type2) };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    const auto* game_board = dynamic_cast<const SUSBoard*>(player.get_board_ptr());

    if (game_board)
    {
        std::cout << "Current Score -> S: " << game_board->get_s_score()
            << " | U: " << game_board->get_u_score() << "\n";
    }

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter row (0-2) and column (0-2): ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (x < 0 || x > 2 || y < 0 || y > 2)
        {
            std::cout << "Position must be between 0 and 2!\n";
            continue;
        }

        if (game_board && game_board->get_cell(x, y) != ' ')
        {
            std::cout << "This cell is already occupied!\n";
            continue;
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
}