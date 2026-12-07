
#include "BoardGame_Framework.h"
#include "numerical_game.h"
#include "memory_game.h"
#include <iostream>
#include <limits>

void play_numerical()
{
    auto ui = std::make_shared<NumericalUI>();
    auto board = std::make_shared<NumericalBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}

void play_memory()
{
    auto ui = std::make_shared<MemoryUI>();
    auto board = std::make_shared<MemoryBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}


int main()
{
    while (true)
    {
        std::cout << "\n============================\n";
        std::cout << "     FCAI Board Games\n";
        std::cout << "============================\n";
        std::cout << "1. Numerical Tic-Tac-Toe\n";
        std::cout << "2. Memory Tic-Tac-Toe\n";
        std::cout << "0. Exit\n";
        std::cout << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n');

            continue;
        }

        if (choice == 0)
            break;

        switch (choice)
        {
        case 1:
            play_numerical();
            break;

        case 2:
            play_memory();
            break;

        default:
            std::cout << "Invalid choice!\n";
        }
    }

    return 0;
}
