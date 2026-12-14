#include "BoardGame_Framework.h"
#include "Diamond_Tic_Tac_Toe.h"
#include "Infinity_Tic_Tac_Toe.h"
#include "Misere_Tic_Tac_Toe.h"
#include "XO_Game.h"

#include <iostream>
#include <limits>
#include <memory>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_MisereTicTacToe() {
    auto ui = std::make_shared<MisereTicTacToeConsoleUI>();
    auto board = std::make_shared<MisereTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_InfinityTicTacToe() {
    auto ui = std::make_shared<InfinityTicTacToeConsoleUI>();
    auto board = std::make_shared<InfinityTicTacToeBorad>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_DiamondTicTacToe() {
    auto ui = std::make_shared<DiamondTicTacToeConsoleUI>();
    auto board = std::make_shared<DiamondTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "1. Classic X-O (3x3)\n"
                  << "2. Misere Tic Tac Toe\n"
                  << "3. Infinity Tic Tac Toe\n"
                  << "4. Diamond Tic Tac Toe\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_MisereTicTacToe();
            break;
        case 3:
            play_InfinityTicTacToe();
            break;
        case 4:
            play_DiamondTicTacToe();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}