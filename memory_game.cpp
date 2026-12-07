
#include "Memory_Game.h"
#include <iostream>
#include <limits>

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, ' ')
{
}

bool MemoryBoard::update_board(
    const bgf::Move<char>& move)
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

    board[x][y] = symbol;
    n_moves++;

    return true;
}


bool MemoryBoard::undo_move(
    const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] == ' ')
        return false;

    board[x][y] = ' ';
    n_moves--;

    return true;
}


bool MemoryBoard::is_win(
    const bgf::Player<char>& player) const
{
    char symbol = player.get_symbol();

    
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
            return true;

        if (board[0][i] == symbol &&
            board[1][i] == symbol &&
            board[2][i] == symbol)
            return true;
    }

    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
        return true;

    
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
        return true;

    return false;
}

bool MemoryBoard::is_draw(
    const bgf::Player<char>& player) const
{
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>>
MemoryBoard::clone() const
{
    return std::make_unique<MemoryBoard>(*this);
}


std::vector<bgf::Move<char>>
MemoryBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

std::vector<std::vector<char>>
MemoryBoard::get_display_matrix() const
{
    std::vector<std::vector<char>> display(3,
        std::vector<char>(3, ' '));

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
            {
                display[i][j] = '1' + (i * 3 + j);
            }
            else
            {
                display[i][j] = ' ';
            }
        }
    }

    return display;
}

MemoryUI::MemoryUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MemoryUI::setup_players()
{
    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");

    std::shared_ptr<bgf::Player<char>> player1;
    std::shared_ptr<bgf::Player<char>> player2;

    if (type1 == bgf::PlayerType::HUMAN)
    {
        player1 = std::make_shared<bgf::Player<char>>(
            name1, 'X', bgf::PlayerType::HUMAN);
    }
    else
    {
        player1 = std::make_shared<bgf::RandomPlayer<char>>(
            name1, 'X');
    }

    if (type2 == bgf::PlayerType::HUMAN)
    {
        player2 = std::make_shared<bgf::Player<char>>(
            name2, 'O', bgf::PlayerType::HUMAN);
    }
    else
    {
        player2 = std::make_shared<bgf::RandomPlayer<char>>(
            name2, 'O');
    }

    return { player1, player2 };
}


std::optional<bgf::Move<char>>
MemoryUI::get_human_move(
    const bgf::Player<char>& player)
{
    int x, y;

    const bgf::Board<char>* game_board =
        player.get_board_ptr();

    while (true)
    {
        std::cout << "\n" << player.get_name()
                  << " (" << player.get_symbol()
                  << "), enter row and column: ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n');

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
            std::cout << "This cell is already used!\n";
            continue;
        }

        return bgf::Move<char>(
            x, y, player.get_symbol());
    }
}
