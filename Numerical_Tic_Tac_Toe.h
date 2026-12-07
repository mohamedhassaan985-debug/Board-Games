#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    static constexpr int TARGET_SUM = 15;

    std::set<int> used_numbers;

    bool line_wins_15(int a, int b, int c) const;

public:
    NumericalBoard();

    bool is_valid_number_for_move(int number) const;
    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

    bool is_number_used(int number) const;
    std::vector<int> get_available_numbers(bool odd_turn) const;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
private:
    std::shared_ptr<NumericalBoard> board_ref;

public:
    explicit NumericalConsoleUI(std::shared_ptr<NumericalBoard> b = nullptr);

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};