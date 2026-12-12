#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>


// 7x7 board with 25 diamond-shaped playable cells
class DiamondBoard : public bgf::Board<char> {
private:
    // Checks if the player formed a 3-line and a 4-line in different directions sharing at most 1 cell
    bool has_win_lines(char sym) const;
public:
    static constexpr char BLANK = '.';
    static constexpr char BLOCKED = '#';
    // Initializes the 7x7 diamond board
    DiamondBoard();
    // Checks if (x, y) lies inside the diamond shape
    static bool is_valid_cell(int x, int y);
    // Places a player's symbol on a valid empty cell
    bool update_board(const bgf::Move<char>& move) override;
    // Reverts a move back to BLANK during AI simulation
    bool undo_move(const bgf::Move<char>& move) override;
    // Returns true if the player satisfies the diamond win condition
    bool is_win(const bgf::Player<char>& player) const override;
    // Returns true if all 25 valid cells are filled with no winne
    bool is_draw(const bgf::Player<char>& player) const override;
    // Creates a deep copy of the board for AI search
    std::unique_ptr<bgf::Board<char>> clone() const override;
    // Returns all remaining valid moves on the board
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


// Smart AI using Minimax with Alpha-Beta pruning
class DiamondAIPlayer : public bgf::Player<char> {
private:
    // Returns the opponent's symbol ('X' or 'O')
    char opponent_symbol() const;
    // Heuristic score favoring center control and consecutive streaks
    int evaluate(const bgf::Board<char>& sim_board) const;
    // Recursive Minimax search with Alpha-Beta pruning
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    // Constructs the AI player with a name and symbol
    DiamondAIPlayer(std::string name, char symbol);
    // Selects the best move for the AI player
    std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI for player setup and human input
class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    // Sets cell display width for console printing
    DiamondConsoleUI();
    // Prompts names and types for both players
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    // Reads row and column coordinates from a human player
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

