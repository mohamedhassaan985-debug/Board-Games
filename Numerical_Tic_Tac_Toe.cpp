#include "Numerical_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::is_valid_number_for_move(int number) const {
    if (number < 1 || number > 9) return false;
    if (used_numbers.count(number) > 0) return false;

    bool expect_odd = (n_moves % 2 == 0);
    bool is_odd = (number % 2 != 0);
    return expect_odd == is_odd;
}

bool NumericalBoard::line_wins_15(int a, int b, int c) const {
    return a != BLANK && b != BLANK && c != BLANK && (a + b + c == TARGET_SUM);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (!is_valid_number_for_move(num)) {
        return false;
    }

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0; i < 3; ++i) {
        if (line_wins_15(board[i][0], board[i][1], board[i][2]) ||
            line_wins_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return line_wins_15(board[0][0], board[1][1], board[2][2]) ||
           line_wins_15(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int) const {
    std::vector<bgf::Move<int>> moves;
    bool expect_odd = (n_moves % 2 == 0);
    std::vector<int> avail = get_available_numbers(expect_odd);

    moves.reserve((9 - n_moves) * avail.size());

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : avail) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}

bool NumericalBoard::is_number_used(int number) const {
    return used_numbers.count(number) > 0;
}

std::vector<int> NumericalBoard::get_available_numbers(bool odd_turn) const {
    std::vector<int> result;
    for (int num = odd_turn ? 1 : 2; num <= 9; num += 2) {
        if (!is_number_used(num)) {
            result.push_back(num);
        }
    }
    return result;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI(std::shared_ptr<NumericalBoard> b)
    : bgf::ConsoleUI<int>(3), board_ref(std::move(b)) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int default_sym)
        -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
        case bgf::PlayerType::AI:
            return std::make_shared<bgf::RandomPlayer<int>>(name, default_sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, default_sym, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool odd_turn = (player.get_symbol() % 2 != 0);

    std::cout << "\n" << player.get_name() << " (" << (odd_turn ? "Odd" : "Even") << ")";
    if (board_ref) {
        auto avail = board_ref->get_available_numbers(odd_turn);
        std::cout << " - Available numbers: ";
        for (size_t i = 0; i < avail.size(); ++i) {
            std::cout << avail[i] << (i + 1 < avail.size() ? ", " : "");
        }
    }

    int x, y, num;
    std::cout << "\nEnter row (0..2), col (0..2), and number: ";

    while (true) {
        if (!(std::cin >> x >> y >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter three integers (row col number): ";
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (x < 0 || x > 2 || y < 0 || y > 2) {
            std::cout << "Row and col must be between 0 and 2. Try again: ";
            continue;
        }

        if (board_ref) {
            if (board_ref->get_board_matrix()[x][y] != 0) {
                std::cout << "Cell is already occupied. Choose an empty cell (0..2) and number: ";
                continue;
            }
            if (!board_ref->is_valid_number_for_move(num)) {
                std::cout << "Number is invalid, already used, or wrong parity for this turn. Try again: ";
                continue;
            }
        }

        return bgf::Move<int>(x, y, num);
    }
}