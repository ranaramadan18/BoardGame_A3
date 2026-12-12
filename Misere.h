#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 3x3 board where forming 3-in-a-row causes a loss
class MisereBoard : public bgf::Board<char> {
private:
	static constexpr char BLANK = ' ';
public:
	// Initializes an empty 3x3 board
	MisereBoard();
	// Places a player's symbol on an empty cell
	bool update_board(const bgf::Move<char>& move) override;
	// Reverts a move back to BLANK during AI simulation
	bool undo_move(const bgf::Move<char>& move) override;
	// Always returns false (players win only when the opponent loses)
	bool is_win(const bgf::Player<char>& player) const override;
	// Returns true if the player aligned 3 of their own marks
	bool is_lose(const bgf::Player<char>& player) const override;
	// Returns true if all 9 cells are filled with no loser
	bool is_draw(const bgf::Player<char>& player) const override;
	// Creates a deep copy of the board for AI search
	std::unique_ptr<bgf::Board<char>> clone() const override;
	// Returns all empty cells as valid moves
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI using full-tree Minimax search
class MisereAIPlayer : public bgf::Player<char> {
private:
	// Returns the opponent's symbol ('X' or 'O')
	char opponent_symbol() const; 
	// Full-depth recursive Minimax search
	int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;
public:
	// Constructs the AI player with a name and symbol
	MisereAIPlayer(std::string name, char symbol);
	// Selects the optimal move for the AI player
	std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI for player setup and human input
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
	// Sets cell display width for console printing
	MisereConsoleUI();
	// Prompts names and types for both players
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	// Reads row and column coordinates from a human player
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

