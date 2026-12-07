#include "BoardGame_Framework.h"
#include "Infinity_Tic_Tac_Toe.h"
#include "Numerical_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>

void play_NumericalTicTacToe() {
    auto board = std::make_shared<NumericalBoard>();
    auto ui = std::make_shared<NumericalConsoleUI>(board);
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_InfinityTicTacToe() {
    auto ui = std::make_shared<InfinityTicTacToeConsoleUI>();
    auto board = std::make_shared<InfinityTicTacToeBorad>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Infinity Tic Tac Toe\n"
            << "2. Numerical Tic Tac Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_InfinityTicTacToe();
            break;
        case 2:
            play_NumericalTicTacToe();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}