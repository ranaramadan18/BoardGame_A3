#include "Misere.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <optional>

// ==================== MisereBoard ====================

// Initializes 3x3 board filled with BLANK
MisereBoard::MisereBoard()
	: bgf::Board<char>(3, 3, BLANK) {
}
// Validates and places a move on the 3x3 grid
bool MisereBoard::update_board(const bgf::Move<char>& move) {
	int x = move.get_x();
	int y = move.get_y();
	char sym = move.get_symbol();
	if (!in_bounds(x, y) || board[x][y] != BLANK) {
		return false;
	}
	board[x][y] = sym;
	++n_moves;
	return true;
}
// Undoes a move on the 3x3 grid
bool MisereBoard::undo_move(const bgf::Move<char>& move) {
	int x = move.get_x();
	int y = move.get_y();
	if (!in_bounds(x, y) || board[x][y] == BLANK) {
		return false;
	}
	board[x][y] = BLANK;
	--n_moves;
	return true;
}
// Never triggers a direct win in Misere rules
bool MisereBoard::is_win(const bgf::Player<char>& player) const {
	(void)player;
	return false;
}
// Checks rows, columns, and diagonals for 3 identical marks (losing condition)
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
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
// Checks if all 9 cells are full without a loss
bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves == 9 && !is_lose(player);
}
// Returns a deep copy of the board
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
	return std::make_unique<MisereBoard>(*this);
}
// Collects all empty cells as candidate moves
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	moves.reserve(9 - n_moves);
	for (int i = 0; i < rows; ++i) {
		for (int j = 0; j < columns; ++j) {
			if (board[i][j] == BLANK) {
				moves.emplace_back(i, j, symbol);
			}
		}
	}
	return moves;
}


// ==================== MisereMinimaxPlayer ====================

// Initializes AI player attributes
MisereAIPlayer::MisereAIPlayer(std::string name, char symbol)
	: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}
// Returns the opposing player's mark
char MisereAIPlayer::opponent_symbol() const {
	return (symbol == 'X') ? 'O' : 'X';
}
// Evaluates full game tree: penalizes self-loss and rewards opponent-loss
int MisereAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
	bgf::Player<char> self_player("self", symbol, bgf::PlayerType::AI);
	bgf::Player<char> opp_player("opp", opponent_symbol(), bgf::PlayerType::HUMAN);
	if (sim_board.is_lose(self_player)) {
		return depth - 10;
	}
	if (sim_board.is_lose(opp_player)) {
		return 10 - depth;
	}
	if (sim_board.is_draw(self_player)) {
		return 0;
	}
	if (is_maximizing) {
		int best_score = std::numeric_limits<int>::min();
		for (const auto& move : sim_board.get_valid_moves(symbol)) {
			sim_board.update_board(move);
			int score = minimax(sim_board, depth + 1, false);
			sim_board.undo_move(move);
			best_score = std::max(best_score, score);
		}
		return best_score;
	}
	else {
		int best_score = std::numeric_limits<int>::max();
		for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
			sim_board.update_board(move);
			int score = minimax(sim_board, depth + 1, true);
			sim_board.undo_move(move);
			best_score = std::min(best_score, score);
		}
		return best_score;
	}
}
// Simulates all valid moves and picks the move with the highest Minimax score
std::optional<bgf::Move<char>> MisereAIPlayer::choose_move() {
	if (!boardPtr) {
		return std::nullopt;
	}
	auto sim_board = boardPtr->clone();
	auto valid_moves = sim_board->get_valid_moves(symbol);
	if (valid_moves.empty()) {
		return std::nullopt;
	}
	int best_score = std::numeric_limits<int>::min();
	bgf::Move<char> best_move = valid_moves.front();
	for (const auto& move : valid_moves) {
		sim_board->update_board(move);
		int score = minimax(*sim_board, 0, false);
		sim_board->undo_move(move);
		if (score > best_score) {
			best_score = score;
			best_move = move;
		}
	}
	return best_move;
}

// ==================== MisereConsoleUI ====================

// Initializes ConsoleUI with cell width 3
MisereConsoleUI::MisereConsoleUI()
	: bgf::ConsoleUI<char>(3) {}
// Creates Player 1 (X) and Player 2 (O) based on user input
std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
	std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
	const char symbols[2] = { 'X', 'O' };
	const std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };
	for (int i = 0; i < 2; ++i) {
		std::string name = prompt_player_name(labels[i]);
		bgf::PlayerType type = prompt_player_type(labels[i]);
		if (type == bgf::PlayerType::AI) {
			players[i] = std::make_shared<MisereAIPlayer>(name, symbols[i]);
		}
		else if (type == bgf::PlayerType::RANDOM) {
			players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
		}
		else {
			players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
		}
	}
	return players;
}
// Reads and validates numeric row/column input from the console
std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int x, y;
	std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-2): ";
	if (!(std::cin >> x >> y)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		return std::nullopt;
	}
	return bgf::Move<char>(x, y, player.get_symbol());
}






