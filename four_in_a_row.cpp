#include "four_in_a_row.h"
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, ' ')
{
}

int FourInARowBoard::get_drop_row(int col) const
{
    if (col < 0 || col >= columns)
        return -1;

    for (int r = rows - 1; r >= 0; r--)
    {
        if (board[r][col] == ' ')
            return r;
    }
    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;
    if (symbol != 'X' && symbol != 'O')
        return false;
    if (board[x][y] != ' ')
        return false;

    // التحقق من الجاذبية: يجب أن تكون الخانة في القاع أو فوق قطعة موجودة
    if (x != rows - 1 && board[x + 1][y] == ' ')
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ')
        return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool FourInARowBoard::has_four(char symbol) const
{
    // فحص أفقي
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c <= columns - 4; c++)
        {
            if (board[r][c] == symbol && board[r][c + 1] == symbol &&
                board[r][c + 2] == symbol && board[r][c + 3] == symbol)
                return true;
        }
    }

    // فحص رأسي
    for (int r = 0; r <= rows - 4; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c] == symbol &&
                board[r + 2][c] == symbol && board[r + 3][c] == symbol)
                return true;
        }
    }

    // فحص قطري (نازل لليمين)
    for (int r = 0; r <= rows - 4; r++)
    {
        for (int c = 0; c <= columns - 4; c++)
        {
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol &&
                board[r + 2][c + 2] == symbol && board[r + 3][c + 3] == symbol)
                return true;
        }
    }

    // فحص قطري (صاعد لليمين)
    for (int r = 3; r < rows; r++)
    {
        for (int c = 0; c <= columns - 4; c++)
        {
            if (board[r][c] == symbol && board[r - 1][c + 1] == symbol &&
                board[r - 2][c + 2] == symbol && board[r - 3][c + 3] == symbol)
                return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const
{
    return has_four(player.get_symbol());
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == rows * columns && !has_four('X') && !has_four('O');
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const
{
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    // ترتيب الأعمدة من المنتصف للأطراف لتحسين كفاءة تقليم Alpha-Beta
    const int col_order[7] = { 3, 2, 4, 1, 5, 0, 6 };
    for (int idx = 0; idx < 7; idx++)
    {
        int c = col_order[idx];
        int r = get_drop_row(c);
        if (r != -1)
            moves.emplace_back(r, c, symbol);
    }
    return moves;
}

// ==================== Smart AI ====================

FourInARowSmartPlayer::FourInARowSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

int FourInARowSmartPlayer::evaluate_window(char c1, char c2, char c3, char c4,
    char ai_sym, char opp_sym) const
{
    char arr[4] = { c1, c2, c3, c4 };
    int ai_cnt = 0, opp_cnt = 0, empty_cnt = 0;

    for (char ch : arr)
    {
        if (ch == ai_sym) ai_cnt++;
        else if (ch == opp_sym) opp_cnt++;
        else empty_cnt++;
    }

    if (ai_cnt == 4) return 1000;
    if (ai_cnt == 3 && empty_cnt == 1) return 15;
    if (ai_cnt == 2 && empty_cnt == 2) return 4;
    if (opp_cnt == 3 && empty_cnt == 1) return -80;

    return 0;
}

int FourInARowSmartPlayer::evaluate_board(const FourInARowBoard& board,
    char ai_sym, char opp_sym) const
{
    int score = 0;
    const auto& m = board.get_board_matrix();

    // تفضيل العمود الأوسط استراتيجيًا
    for (int r = 0; r < 6; r++)
    {
        if (m[r][3] == ai_sym) score += 6;
        else if (m[r][3] == opp_sym) score -= 6;
    }

    // تقييم النوافذ الأفقية والرأسية والقطرية
    for (int r = 0; r < 6; r++)
        for (int c = 0; c <= 3; c++)
            score += evaluate_window(m[r][c], m[r][c + 1], m[r][c + 2], m[r][c + 3], ai_sym, opp_sym);

    for (int r = 0; r <= 2; r++)
        for (int c = 0; c < 7; c++)
            score += evaluate_window(m[r][c], m[r + 1][c], m[r + 2][c], m[r + 3][c], ai_sym, opp_sym);

    for (int r = 0; r <= 2; r++)
        for (int c = 0; c <= 3; c++)
            score += evaluate_window(m[r][c], m[r + 1][c + 1], m[r + 2][c + 2], m[r + 3][c + 3], ai_sym, opp_sym);

    for (int r = 3; r < 6; r++)
        for (int c = 0; c <= 3; c++)
            score += evaluate_window(m[r][c], m[r - 1][c + 1], m[r - 2][c + 2], m[r - 3][c + 3], ai_sym, opp_sym);

    return score;
}

int FourInARowSmartPlayer::minimax(FourInARowBoard& board, int depth, int max_depth,
    bool is_maximizing, int alpha, int beta,
    char ai_sym, char opp_sym) const
{
    bgf::Player<char> ai_dummy("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_dummy))  return 100000 - depth * 100;
    if (board.is_win(opp_dummy)) return depth * 100 - 100000;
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

std::optional<bgf::Move<char>> FourInARowSmartPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    auto cloned = base->clone();
    auto* sim = dynamic_cast<FourInARowBoard*>(cloned.get());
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

FourInARowUI::FourInARowUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowUI::setup_players()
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
                return std::make_shared<FourInARowSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> FourInARowUI::get_human_move(const bgf::Player<char>& player)
{
    int col;
    const auto* game_board = dynamic_cast<const FourInARowBoard*>(player.get_board_ptr());

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter column (0-6): ";

        if (!(std::cin >> col))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (col < 0 || col > 6)
        {
            std::cout << "Column must be between 0 and 6!\n";
            continue;
        }

        if (!game_board) return std::nullopt;

        int row = game_board->get_drop_row(col);
        if (row == -1)
        {
            std::cout << "This column is full!\n";
            continue;
        }

        return bgf::Move<char>(row, col, player.get_symbol());
    }
}