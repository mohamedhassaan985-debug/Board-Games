#include "Diamond_Tic_Tac_Toe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>

namespace {

constexpr int BOARD_SIZE = 5;
constexpr int CENTER = 2;
constexpr int DIAMOND_RADIUS = 2;

constexpr std::array<std::pair<int, int>, 4> DIRS = {{
    {0, 1},
    {1, 0},
    {1, 1},
    {1, -1}
}};

bool is_diamond_cell(int r, int c) {
    return (std::abs(r - CENTER) + std::abs(c - CENTER)) <= DIAMOND_RADIUS;
}


std::vector<std::pair<int, std::vector<std::pair<int, int>>>> get_all_diamond_lines() {
    std::vector<std::pair<int, std::vector<std::pair<int, int>>>> lines;

    for (int dir = 0; dir < 4; ++dir) {
        int dr = DIRS[dir].first;
        int dc = DIRS[dir].second;

        for (int r = 0; r < BOARD_SIZE; ++r) {
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (!is_diamond_cell(r, c)) continue;

                int prev_r = r - dr;
                int prev_c = c - dc;
                bool has_prev = (prev_r >= 0 && prev_r < BOARD_SIZE &&
                                 prev_c >= 0 && prev_c < BOARD_SIZE &&
                                 is_diamond_cell(prev_r, prev_c));
                if (has_prev) continue; // Start only from the beginning of a line

                std::vector<std::pair<int, int>> segment;
                int cur_r = r;
                int cur_c = c;
                while (cur_r >= 0 && cur_r < BOARD_SIZE &&
                       cur_c >= 0 && cur_c < BOARD_SIZE &&
                       is_diamond_cell(cur_r, cur_c)) {
                    segment.emplace_back(cur_r, cur_c);
                    cur_r += dr;
                    cur_c += dc;
                }

                if (segment.size() >= 3) {
                    lines.emplace_back(dir, std::move(segment));
                }
            }
        }
    }

    return lines;
}

} 

// ==================== DiamondTicTacToeBoard ====================

DiamondTicTacToeBoard::DiamondTicTacToeBoard()
    : bgf::Board<char>(BOARD_SIZE, BOARD_SIZE, BLANK) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_diamond_cell(r, c)) {
                board[r][c] = BLOCKED;
            }
        }
    }
}

bool DiamondTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !is_diamond_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    static const auto lines = get_all_diamond_lines();

    bool has_len_3_in_dir[4] = { false, false, false, false };
    bool has_len_4_in_dir[4] = { false, false, false, false };

    for (const auto& [dir, cells] : lines) {
        int streak = 0;
        for (const auto& [r, c] : cells) {
            if (board[r][c] == sym) {
                ++streak;
                if (streak >= 3) has_len_3_in_dir[dir] = true;
                if (streak >= 4) has_len_4_in_dir[dir] = true;
            } else {
                streak = 0;
            }
        }
    }

    // Must simultaneously have a line of 3 and a line of 4 in DIFFERENT directions
    for (int d3 = 0; d3 < 4; ++d3) {
        if (!has_len_3_in_dir[d3]) continue;
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d3 != d4 && has_len_4_in_dir[d4]) {
                return true;
            }
        }
    }

    return false;
}

bool DiamondTicTacToeBoard::is_lose(const bgf::Player<char>& player) const {
    char opp_sym = (player.get_symbol() == 'X') ? 'O' : 'X';
    bgf::Player<char> opp_probe("Opponent", opp_sym, bgf::PlayerType::HUMAN);
    return is_win(opp_probe);
}

bool DiamondTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player) || is_lose(player)) {
        return false;
    }
    return n_moves >= 13;
}

bool DiamondTicTacToeBoard::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

std::unique_ptr<bgf::Board<char>> DiamondTicTacToeBoard::clone() const {
    return std::make_unique<DiamondTicTacToeBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_diamond_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondTicTacToeSmartAI ====================

DiamondTicTacToeSmartAI::DiamondTicTacToeSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondTicTacToeSmartAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondTicTacToeSmartAI::evaluate_board(const bgf::Board<char>& sim_board) const {
    static const auto lines = get_all_diamond_lines();
    const auto& grid = sim_board.get_board_matrix();
    char ai_sym = this->symbol;
    char opp_sym = opponent_symbol();

    int score = 0;

    for (const auto& [dir, cells] : lines) {
        (void)dir;
        for (size_t start = 0; start < cells.size(); ++start) {
            for (int win_len : {3, 4}) {
                if (start + static_cast<size_t>(win_len) > cells.size()) continue;

                int ai_count = 0;
                int opp_count = 0;

                for (int k = 0; k < win_len; ++k) {
                    char cell = grid[cells[start + k].first][cells[start + k].second];
                    if (cell == ai_sym) ++ai_count;
                    else if (cell == opp_sym) ++opp_count;
                }

                if (ai_count > 0 && opp_count == 0) {
                    score += (win_len == 4 ? ai_count * ai_count * 12 : ai_count * ai_count * 6);
                } else if (opp_count > 0 && ai_count == 0) {
                    score -= (win_len == 4 ? opp_count * opp_count * 14 : opp_count * opp_count * 7);
                }
            }
        }
    }

   
    if (grid[CENTER][CENTER] == ai_sym) score += 15;
    else if (grid[CENTER][CENTER] == opp_sym) score -= 15;

    return score;
}

int DiamondTicTacToeSmartAI::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth * 100;
    if (sim_board.is_win(opp_probe)) return -10000 + depth * 100;
    if (sim_board.is_draw(self_probe) || depth >= MAX_DEPTH) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        auto moves = sim_board.get_valid_moves(this->symbol);
        if (moves.empty()) return evaluate_board(sim_board);

        for (const auto& move : moves) {
            std::unique_ptr<bgf::Board<char>> next_board = sim_board.clone();
            if (!next_board) continue;
            if (next_board->update_board(move)) {
                best = std::max(best, minimax(*next_board, depth + 1, false));
            }
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        auto moves = sim_board.get_valid_moves(opponent_symbol());
        if (moves.empty()) return evaluate_board(sim_board);

        for (const auto& move : moves) {
            std::unique_ptr<bgf::Board<char>> next_board = sim_board.clone();
            if (!next_board) continue;
            if (next_board->update_board(move)) {
                best = std::min(best, minimax(*next_board, depth + 1, true));
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> DiamondTicTacToeSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
        if (!sim_board) continue;

        if (sim_board->update_board(move)) {
            int score = minimax(*sim_board, 0, false);
            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }
    }

    return best_move;
}

// ==================== DiamondTicTacToeConsoleUI ====================

DiamondTicTacToeConsoleUI::DiamondTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondTicTacToeConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n    ";
    for (int j = 0; j < cols; ++j) {
        std::cout << std::setw(cell_width + 1) << j;
    }
    std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            char display_ch = is_diamond_cell(i, j) ? matrix[i][j] : '.';
            std::cout << std::setw(cell_width) << display_ch << " |";
        }
        std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
    }
    std::cout << "(Note: '.' indicates outside the diamond shape)\n" << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondTicTacToeSmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE || !is_diamond_cell(x, y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond cell. Enter valid row and col inside the diamond (0 to 4): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}