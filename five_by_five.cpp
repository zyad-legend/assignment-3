#include "five_by_five.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, ' ')
{
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != ' ')
        return false;
    if (symbol != 'X' && symbol != 'O')
        return false;
    if (n_moves >= 24)
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ')
        return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

int FiveByFiveBoard::count_three_in_a_row(char symbol) const
{
    int count = 0;

    // أفقي
    for (int r = 0; r < 5; r++)
    {
        for (int c = 0; c <= 2; c++)
        {
            if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol)
                count++;
        }
    }

    // رأسي
    for (int r = 0; r <= 2; r++)
    {
        for (int c = 0; c < 5; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol)
                count++;
        }
    }

    // قطري نازل لليمين
    for (int r = 0; r <= 2; r++)
    {
        for (int c = 0; c <= 2; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol)
                count++;
        }
    }

    // قطري صاعد لليمين
    for (int r = 2; r < 5; r++)
    {
        for (int c = 0; c <= 2; c++)
        {
            if (board[r][c] == symbol && board[r - 1][c + 1] == symbol && board[r - 2][c + 2] == symbol)
                count++;
        }
    }

    return count;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const
{
    if (n_moves < 24)
        return false;

    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return count_three_in_a_row(sym) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const
{
    if (n_moves < 24)
        return false;

    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return count_three_in_a_row(sym) < count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const
{
    if (n_moves < 24)
        return false;

    return count_three_in_a_row('X') == count_three_in_a_row('O');
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const
{
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24)
        return moves;

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            if (board[i][j] == ' ')
                moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

// ==================== Smart AI ====================

FiveByFiveSmartPlayer::FiveByFiveSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int FiveByFiveSmartPlayer::minimax(FiveByFiveBoard& board, int depth, int max_depth,
    bool is_maximizing, int alpha, int beta,
    char ai_sym, char opp_sym) const
{
    int ai_threes = board.count_three_in_a_row(ai_sym);
    int opp_threes = board.count_three_in_a_row(opp_sym);

    if (board.get_n_moves() == 24)
    {
        int diff = ai_threes - opp_threes;
        if (diff > 0) return 1000 + diff * 50 - depth;
        if (diff < 0) return -1000 + diff * 50 + depth;
        return 0;
    }

    if (depth >= max_depth)
    {
        return (ai_threes - opp_threes) * 20;
    }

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

            if (val > best) best = val;
            if (best > alpha) alpha = best;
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

            if (val < best) best = val;
            if (best < beta) beta = best;
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveSmartPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    auto cloned = base->clone();
    auto* sim = dynamic_cast<FiveByFiveBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = sim->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    // عمق البحث يزيد تلقائيًا في آخر اللعبة عندما تقل الخانات الفارغة
    int search_depth = (sim->get_n_moves() >= 16) ? 5 : 3;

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

FiveByFiveUI::FiveByFiveUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveUI::setup_players()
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
                return std::make_shared<FiveByFiveSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> FiveByFiveUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    const auto* game_board = dynamic_cast<const FiveByFiveBoard*>(player.get_board_ptr());

    if (game_board)
    {
        std::cout << "3-in-a-row count -> X: " << game_board->count_three_in_a_row('X')
            << " | O: " << game_board->count_three_in_a_row('O') << "\n";
    }

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter row (0-4) and column (0-4): ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (x < 0 || x > 4 || y < 0 || y > 4)
        {
            std::cout << "Position must be between 0 and 4!\n";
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