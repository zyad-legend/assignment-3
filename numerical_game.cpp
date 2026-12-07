
#include "Numerical_Game.h"
#include <iostream>
#include <limits>

NumericalBoard::NumericalBoard()
    : bgf::Board<char>(3, 3, ' ')
{
    last_number = ' ';
}

bool NumericalBoard::number_used(char number) const
{
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == number)
                return true;
        }
    }

    return false;
}

bool NumericalBoard::update_board(
    const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char number = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != ' ')
        return false;

    if (number < '1' || number > '9')
        return false;

    if (number_used(number))
        return false;

    old_numbers.push_back(last_number);

    board[x][y] = number;
    last_number = number;

    n_moves++;

    return true;
}

bool NumericalBoard::undo_move(
    const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] == ' ' || old_numbers.empty())
        return false;

    board[x][y] = ' ';
    n_moves--;

    last_number = old_numbers.back();
    old_numbers.pop_back();

    return true;
}


bool NumericalBoard::check_sum() const
{
    
    for (int i = 0; i < 3; i++)
    {
        int row_sum = 0;
        int col_sum = 0;

        bool row_full = true;
        bool col_full = true;

        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
                row_full = false;
            else
                row_sum += board[i][j] - '0';

            if (board[j][i] == ' ')
                col_full = false;
            else
                col_sum += board[j][i] - '0';
        }

        if (row_full && row_sum == 15)
            return true;

        if (col_full && col_sum == 15)
            return true;
    }

    
    if (board[0][0] != ' ' &&
        board[1][1] != ' ' &&
        board[2][2] != ' ')
    {
        int sum = (board[0][0] - '0') +
                  (board[1][1] - '0') +
                  (board[2][2] - '0');

        if (sum == 15)
            return true;
    }

    
    if (board[0][2] != ' ' &&
        board[1][1] != ' ' &&
        board[2][0] != ' ')
    {
        int sum = (board[0][2] - '0') +
                  (board[1][1] - '0') +
                  (board[2][0] - '0');

        if (sum == 15)
            return true;
    }

    return false;
}


bool NumericalBoard::is_win(
    const bgf::Player<char>& player) const
{
    if (last_number == ' ')
        return false;

    int number = last_number - '0';

    if (player.get_symbol() == 'O' && number % 2 != 0)
        return check_sum();

    if (player.get_symbol() == 'E' && number % 2 == 0)
        return check_sum();

    return false;
}


bool NumericalBoard::is_draw(
    const bgf::Player<char>& player) const
{
    return n_moves == 9 && !check_sum();
}

std::unique_ptr<bgf::Board<char>>
NumericalBoard::clone() const
{
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<char>>
NumericalBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] != ' ')
                continue;

            for (char number = '1'; number <= '9'; number++)
            {
                int value = number - '0';

                bool correct_number = false;

                if (symbol == 'O' && value % 2 != 0)
                    correct_number = true;

                if (symbol == 'E' && value % 2 == 0)
                    correct_number = true;

                if (correct_number && !number_used(number))
                {
                    moves.emplace_back(i, j, number);
                }
            }
        }
    }

    return moves;
}

NumericalUI::NumericalUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
NumericalUI::setup_players()
{
    std::string name1 = prompt_player_name("Odd Player");
    bgf::PlayerType type1 = prompt_player_type("Odd Player");

    std::string name2 = prompt_player_name("Even Player");
    bgf::PlayerType type2 = prompt_player_type("Even Player");

    std::shared_ptr<bgf::Player<char>> player1;
    std::shared_ptr<bgf::Player<char>> player2;

    if (type1 == bgf::PlayerType::HUMAN)
    {
        player1 = std::make_shared<bgf::Player<char>>(
            name1, 'O', bgf::PlayerType::HUMAN);
    }
    else
    {
        player1 = std::make_shared<bgf::RandomPlayer<char>>(
            name1, 'O');
    }

    if (type2 == bgf::PlayerType::HUMAN)
    {
        player2 = std::make_shared<bgf::Player<char>>(
            name2, 'E', bgf::PlayerType::HUMAN);
    }
    else
    {
        player2 = std::make_shared<bgf::RandomPlayer<char>>(
            name2, 'E');
    }

    return { player1, player2 };
}

std::optional<bgf::Move<char>>
NumericalUI::get_human_move(
    const bgf::Player<char>& player)
{
    int x, y, number;

    const NumericalBoard* game_board =
        dynamic_cast<const NumericalBoard*>(
            player.get_board_ptr());

    while (true)
    {
        std::cout << "\n" << player.get_name()
                  << ", enter row, column and number: ";

        if (!(std::cin >> x >> y >> number))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n');

            std::cout << "Invalid input!\n";
            continue;
        }

        if (x < 0 || x > 2 || y < 0 || y > 2)
        {
            std::cout << "Invalid position!\n";
            continue;
        }

        if (number < 1 || number > 9)
        {
            std::cout << "Number must be between 1 and 9!\n";
            continue;
        }

        if (player.get_symbol() == 'O' && number % 2 == 0)
        {
            std::cout << "You must use an odd number!\n";
            continue;
        }

        if (player.get_symbol() == 'E' && number % 2 != 0)
        {
            std::cout << "You must use an even number!\n";
            continue;
        }

        if (game_board == nullptr)
            return std::nullopt;

        if (game_board->get_cell(x, y) != ' ')
        {
            std::cout << "This cell is already occupied!\n";
            continue;
        }

        char selected_number = '0' + number;

        if (game_board->number_used(selected_number))
        {
            std::cout << "This number was already used!\n";
            continue;
        }

        return bgf::Move<char>(
            x, y, selected_number);
    }
}
