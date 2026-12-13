#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    bool check_four(char s) const;
    int score_window(char c1, char c2, char c3, char c4, char ai_sym, char opp_sym) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // دالة تقييم ذكية لحالة اللوحة لمساعدة الـ AI
    int evaluate_board(char ai_sym, char opp_sym) const;
};

class FourInARowAIPlayer : public bgf::Player<char> {
private:
    int max_depth;
    char opp_symbol;

    int minimax(FourInARowBoard& board, int depth, int alpha, int beta, bool is_maximizing);

public:
    FourInARowAIPlayer(std::string name, char symbol, int depth = 6);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
