#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "Numerical_Game.h"
#include <iostream>
#include <limits>
#include <memory>

void play_numerical_tic_tac_toe() {
    std::cout << "\n=== Starting Numerical Tic-Tac-Toe ===\n";
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto players = ui->setup_players();
    auto board = std::make_shared<NumericalBoard>();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

void play_memory_tic_tac_toe() {
    std::cout << "\n=== Starting Memory Tic-Tac-Toe ===\n";
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto players = ui->setup_players();
    auto board = std::make_shared<MemoryBoard>();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

int main() {
    while (true) {
        std::cout << "\n========================================\n"
            << "       Welcome to our Board Game <3    \n"
            << "========================================\n"
            << "1. Numerical Tic-Tac-Toe\n"
            << "2. Memory Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Select a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }
        else if (choice == 1) {
            play_numerical_tic_tac_toe();
        }
        else if (choice == 2) {
            play_memory_tic_tac_toe();
        }
        else {
            std::cout << "Invalid choice. Please try again.\n";
        }
    }

    return 0;
}