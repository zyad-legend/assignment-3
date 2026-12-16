#include "BoardGame_Framework.h"
#include "sus_game.h"
#include "four_in_a_row.h"
#include "five_by_five.h"
#include "word_game.h"
#include "misere_game.h"
#include "diamond_game.h"
#include "four_by_four.h"
#include "pyramid_game.h"
#include "numerical_game.h"
#include "infinity_game.h"
#include "memory_game.h"
#include <iostream>
#include <limits>
#include <memory>

template <typename BoardT, typename UIT>
void launch_game()
{
    auto ui = std::make_shared<UIT>();
    auto board = std::make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main()
{
    while (true)
    {
        std::cout << "\n=========================================\n";
        std::cout << "       FCAI Board Games Collection\n";
        std::cout << "=========================================\n";
        std::cout << " 1. SUS Tic-Tac-Toe\n";
        std::cout << " 2. Four-in-a-Row\n";
        std::cout << " 3. 5x5 Tic-Tac-Toe\n";
        std::cout << " 4. Word Tic-Tac-Toe\n";
        std::cout << " 5. Misere Tic-Tac-Toe\n";
        std::cout << " 6. Diamond Tic-Tac-Toe\n";
        std::cout << " 7. 4x4 Moving Tic-Tac-Toe\n";
        std::cout << " 8. Pyramid Tic-Tac-Toe\n";
        std::cout << " 9. Numerical Tic-Tac-Toe\n";
        std::cout << "10. Infinity Tic-Tac-Toe\n";
        std::cout << "11. Memory Tic-Tac-Toe\n";
        std::cout << " 0. Exit\n";
        std::cout << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
            break;

        switch (choice)
        {
        case 1:  launch_game<SUSBoard, SUSConsoleUI>();        break;
        case 2:  launch_game<FourInARowBoard, FourInARowUI>(); break;
        case 3:  launch_game<FiveByFiveBoard, FiveByFiveUI>(); break;
        case 4:  launch_game<WordBoard, WordUI>();             break;
        case 5:  launch_game<MisereBoard, MisereUI>();         break;
        case 6:  launch_game<DiamondBoard, DiamondUI>();       break;
        case 7:  launch_game<FourByFourBoard, FourByFourUI>(); break;
        case 8:  launch_game<PyramidBoard, PyramidUI>();       break;
        case 9:  launch_game<NumericalBoard, NumericalUI>();   break;
        case 10: launch_game<InfinityBoard, InfinityUI>();     break;
        case 11: launch_game<MemoryBoard, MemoryUI>();         break;
        default: std::cout << "Invalid choice!\n";
        }
    }

    return 0;
}