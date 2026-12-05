#include "Infinity_Tic_Tac_Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

InfinityTicTacToeBorad::InfinityTicTacToeBorad()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityTicTacToeBorad::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    de.push_back({ x, y });
    ++n_moves;

    if (n_moves % 6 == 0 && !de.empty()) {
        auto oldest = de.front();
        de.pop_front();
        board[oldest.first][oldest.second] = BLANK;
    }

    return true;
}

bool InfinityTicTacToeBorad::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityTicTacToeBorad::is_lose(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool InfinityTicTacToeBorad::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool InfinityTicTacToeBorad::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_draw(player);
}

std::unique_ptr<bgf::Board<char>> InfinityTicTacToeBorad::clone() const {
    return std::make_unique<InfinityTicTacToeBorad>(*this);
}

std::vector<bgf::Move<char>> InfinityTicTacToeBorad::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== InfinitySmartAI ====================

InfinitySmartAI::InfinitySmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char InfinitySmartAI::opponent_symbol() const {
    if (this->symbol == 'X') return 'O';
    if (this->symbol == 'O') return 'X';
    return (this->symbol == 'Y') ? 'X' : 'Y';
}

int InfinitySmartAI::evaluate_board(const bgf::Board<char>& sim_board) const {
    const auto& grid = sim_board.get_board_matrix();
    char ai_sym = this->symbol;
    char opp_sym = opponent_symbol();

    static const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    int score = 0;
    for (const auto& line : lines) {
        int ai_count = 0;
        int opp_count = 0;

        for (int k = 0; k < 3; ++k) {
            char c = grid[line[k][0]][line[k][1]];
            if (c == ai_sym) ++ai_count;
            else if (c == opp_sym) ++opp_count;
        }

        if (ai_count == 3) score += 1000;
        else if (opp_count == 3) score -= 1000;
        else if (opp_count == 0 && ai_count == 2) score += 15;
        else if (ai_count == 0 && opp_count == 2) score -= 20;
        else if (opp_count == 0 && ai_count == 1) score += 3;
        else if (ai_count == 0 && opp_count == 1) score -= 3;
    }

    if (grid[1][1] == ai_sym) score += 5;
    else if (grid[1][1] == opp_sym) score -= 5;

    return score;
}

int InfinitySmartAI::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe("AI", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth * 10;
    if (sim_board.is_win(opp_probe)) return -1000 + depth * 10;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            auto next_board = sim_board.clone();
            if (next_board && next_board->update_board(move)) {
                best = std::max(best, minimax(*next_board, depth + 1, false));
            }
        }
        return (best == std::numeric_limits<int>::min()) ? evaluate_board(sim_board) : best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            auto next_board = sim_board.clone();
            if (next_board && next_board->update_board(move)) {
                best = std::min(best, minimax(*next_board, depth + 1, true));
            }
        }
        return (best == std::numeric_limits<int>::max()) ? evaluate_board(sim_board) : best;
    }
}

std::optional<bgf::Move<char>> InfinitySmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        auto next_board = board->clone();
        if (next_board && next_board->update_board(move)) {
            int score = minimax(*next_board, 0, false);
            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }
    }

    return best_move;
}

// ==================== InfinityTicTacToeConsoleUI ====================

InfinityTicTacToeConsoleUI::InfinityTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<InfinitySmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player Y", 'Y')
    };
}

std::optional<bgf::Move<char>> InfinityTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (true) {
        if (!(std::cin >> x >> y)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (x < 0 || x > 2 || y < 0 || y > 2) {
            std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
            continue;
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
}