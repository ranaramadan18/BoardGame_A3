#include "FourByFour_Game.h"
#include <cmath>
#include <iostream>
#include <limits>

FourByFourBoard::FourByFourBoard()
	: bgf::Board<char>(4, 4, EMPTY_CELL) {
	board[0] = { 'O', 'X', 'O', 'X' };
	board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
	if (!move.has_origin()) return false;

	auto [ox, oy] = move.get_origin().value();
	int tx = move.get_x();
	int ty = move.get_y();
	char symbol = move.get_symbol();

	if (!in_bounds(ox, oy) || !in_bounds(tx, ty) ||
		board[ox][oy] != symbol || board[tx][ty] != EMPTY_CELL) {
		return false;
	}

	if (std::abs(tx - ox) + std::abs(ty - oy) != 1) return false;

	board[ox][oy] = EMPTY_CELL;
	board[tx][ty] = symbol;
	++n_moves;
	return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
	if (!move.has_origin()) return false;

	auto [ox, oy] = move.get_origin().value();
	int tx = move.get_x();
	int ty = move.get_y();
	char symbol = move.get_symbol();

	if (!in_bounds(ox, oy) || !in_bounds(tx, ty) ||
		board[tx][ty] != symbol || board[ox][oy] != EMPTY_CELL) {
		return false;
	}

	board[tx][ty] = EMPTY_CELL;
	board[ox][oy] = symbol;
	if (n_moves > 0) --n_moves;
	return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
	char symbol = player.get_symbol();

	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col <= 1; ++col) {
			if (board[row][col] == symbol && board[row][col + 1] == symbol &&
				board[row][col + 2] == symbol) return true;
		}
	}

	for (int col = 0; col < 4; ++col) {
		for (int row = 0; row <= 1; ++row) {
			if (board[row][col] == symbol && board[row + 1][col] == symbol &&
				board[row + 2][col] == symbol) return true;
		}
	}

	for (int row = 0; row <= 1; ++row) {
		for (int col = 0; col <= 1; ++col) {
			if (board[row][col] == symbol && board[row + 1][col + 1] == symbol &&
				board[row + 2][col + 2] == symbol) return true;
			if (board[row][col + 2] == symbol && board[row + 1][col + 1] == symbol &&
				board[row + 2][col] == symbol) return true;
		}
	}

	return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
	return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
	return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	const int row_delta[] = { -1, 1, 0, 0 };
	const int col_delta[] = { 0, 0, -1, 1 };

	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			if (board[row][col] != symbol) continue;
			for (int direction = 0; direction < 4; ++direction) {
				int target_row = row + row_delta[direction];
				int target_col = col + col_delta[direction];
				if (in_bounds(target_row, target_col) && board[target_row][target_col] == EMPTY_CELL) {
					moves.emplace_back(target_row, target_col, symbol, row, col);
				}
			}
		}
	}
	return moves;
}

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
	: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourAIPlayer::opponent_symbol() const {
	return this->symbol == 'X' ? 'O' : 'X';
}

int FourByFourAIPlayer::minimax(bgf::Board<char>& board, int depth, int alpha, int beta, bool is_maximizing) {
	(void)alpha;
	(void)beta;
	(void)is_maximizing;
	return depth;
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
	const bgf::Board<char>* current_board = this->get_board_ptr();
	if (!current_board) return std::nullopt;
	auto moves = current_board->get_valid_moves(this->symbol);
	if (moves.empty()) return std::nullopt;
	return moves.front();
}

FourByFourConsoleUI::FourByFourConsoleUI()
	: bgf::ConsoleUI<char>(4) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
	auto create_player = [this](const std::string& label, char symbol) {
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);
		if (type == bgf::PlayerType::AI) {
			return std::shared_ptr<bgf::Player<char>>(std::make_shared<FourByFourAIPlayer>(name, symbol));
		}
		if (type == bgf::PlayerType::RANDOM) {
			return std::shared_ptr<bgf::Player<char>>(std::make_shared<bgf::RandomPlayer<char>>(name, symbol));
		}
		return std::shared_ptr<bgf::Player<char>>(
			std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN));
	};

	return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int from_row, from_col, to_row, to_col;
	std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
		<< "), enter from row/column and to row/column (0-3): ";

	while (!(std::cin >> from_row >> from_col >> to_row >> to_col)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid input. Enter four numbers (0-3): ";
	}

	return bgf::Move<char>(to_row, to_col, player.get_symbol(), from_row, from_col);
}