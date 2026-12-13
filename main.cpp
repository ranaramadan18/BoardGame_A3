#include "BoardGame_Framework.h"

// Individual Games Headers (#1 to #8)
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "5x5_Tic.h"
#include "word_Tic_Tac_Toe.h"
#include "Misere.h"
#include "Diamond.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"

// Group Games Headers (#9, #11, #13)
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <iostream>
#include <limits>
#include <memory>
#include <string>

template <typename T, typename BoardType, typename UIType>
void run_game(const std::string& title) {
    std::cout << "\n=== Starting " << title << " ===\n";
    auto ui = std::make_shared<UIType>();
    auto players = ui->setup_players();
    auto board = std::make_shared<BoardType>();

    bgf::GameEngine<T> engine(board, players, ui);
    engine.run();
}

int main() {
    while (true) {
        std::cout << "\n========================================\n"
            << "       Welcome to our Board Game <3     \n"
            << "========================================\n"
            << "--- Individual Games ---\n"
            << " 1. SUS\n"
            << " 2. Four-in-a-row\n"
            << " 3. 5x5 Tic-Tac-Toe\n"
            << " 4. Word Tic-Tac-Toe\n"
            << " 5. Misere Tic-Tac-Toe\n"
            << " 6. Diamond Tic-Tac-Toe\n"
            << " 7. 4x4 Tic-Tac-Toe\n"
            << " 8. Pyramid Tic-Tac-Toe\n"
            << "--- Group Games ---\n"
            << " 9. Numerical Tic-Tac-Toe\n"
            << "10. Infinity Tic-Tac-Toe\n"
            << "11. Memory Tic-Tac-Toe\n"
            << "----------------------------------------\n"
            << " 0. Exit\n"
            << "Select a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        switch (choice) {
        case 0:
            std::cout << "Goodbye!\n";
            return 0;
        case 1:
            run_game<char, SUSBoard, SUSConsoleUI>("SUS");
            break;
        case 2:
            run_game<char, FourInARowBoard, FourInARowConsoleUI>("Four-in-a-row");
            break;
        case 3:
            run_game<char, FiveByFiveBoard, FiveByFiveConsoleUI>("5x5 Tic-Tac-Toe");
            break;
        case 4:
            run_game<char, WordBoard, WordConsoleUI>("Word Tic-Tac-Toe");
            break;
        case 5:
            run_game<char, MisereBoard, MisereConsoleUI>("Misere Tic-Tac-Toe");
            break;
        case 6:
            run_game<char, DiamondBoard, DiamondConsoleUI>("Diamond Tic-Tac-Toe");
            break;
        case 7:
            run_game<char, FourByFourBoard, FourByFourConsoleUI>("4x4 Tic-Tac-Toe");
            break;
        case 8:
            run_game<char, PyramidBoard, PyramidConsoleUI>("Pyramid Tic-Tac-Toe");
            break;
        case 9:
            run_game<int, NumericalBoard, NumericalConsoleUI>("Numerical Tic-Tac-Toe");
            break;
        case 10:
            run_game<char, InfinityBoard, InfinityConsoleUI>("Infinity Tic-Tac-Toe");
            break;
        case 11:
            run_game<char, MemoryBoard, MemoryConsoleUI>("Memory Tic-Tac-Toe");
            break;
        default:
            std::cout << "Invalid choice. Please try again.\n";
            break;
        }
    }
}