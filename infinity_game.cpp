#include "infinity_game.h"
#include <iostream>
#include <limits>
#include <algorithm>

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, ' ')
{
}

bool InfinityBoard::update_board(const bgf::Move<char>& move)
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

    auto& queue = (symbol == 'X') ? x_pieces : o_pieces;
    std::optional<std::pair<int, int>> removed = std::nullopt;

    if (queue.size() == 3)
    {
        removed = queue.front();
        queue.pop_front();
        board[removed->first][removed->second] = ' ';
    }

    board[x][y] = symbol;
    queue.emplace_back(x, y);
    history.push_back({ x, y, symbol, removed });
    n_moves++;

    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move)
{
    if (history.empty())
        return false;

    UndoEntry last = history.back();
    history.pop_back();

    auto& queue = (last.symbol == 'X') ? x_pieces : o_pieces;
    board[last.x][last.y] = ' ';
    if (!queue.empty())
        queue.pop_back();

    if (last.removed_oldest.has_value())
    {
        auto old_pos = last.removed_oldest.value();
        board[old_pos.first][old_pos.second] = last.symbol;
        queue.push_front(old_pos);
    }

    n_moves--;
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const
{
    char symbol = player.get_symbol();

    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol)
            return true;
        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)
            return true;
    }

    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol)
        return true;
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol)
        return true;

    return false;
}

bool InfinityBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves >= 50;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const
{
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const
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

// ==================== Smart AI (Depth-Limited Minimax) ====================

InfinitySmartPlayer::InfinitySmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int InfinitySmartPlayer::minimax(bgf::Board<char>& board, int depth, int max_depth,
    bool is_maximizing, int alpha, int beta,
    char ai_sym, char opp_sym) const
{
    bgf::Player<char> ai_dummy("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_dummy))  return 100 - depth;
    if (board.is_win(opp_dummy)) return depth - 100;
    if (depth >= max_depth || board.is_draw(ai_dummy)) return 0;

    char turn_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = board.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves)
        {
            board.update_board(move);
            int score = minimax(board, depth + 1, max_depth, false, alpha, beta, ai_sym, opp_sym);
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
            int score = minimax(board, depth + 1, max_depth, true, alpha, beta, ai_sym, opp_sym);
            board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> InfinitySmartPlayer::choose_move()
{
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    char ai_sym = this->get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, 7, false,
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

InfinityUI::InfinityUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityUI::setup_players()
{
    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>>
        {
            if (type == bgf::PlayerType::HUMAN)
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            if (type == bgf::PlayerType::AI)
                return std::make_shared<InfinitySmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> InfinityUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    const bgf::Board<char>* game_board = player.get_board_ptr();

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

        if (game_board->get_cell(x, y) != ' ')
        {
            std::cout << "This cell is already occupied!\n";
            continue;
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
}