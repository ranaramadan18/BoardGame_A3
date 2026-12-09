#include "Pyramid_Game.h"
#include <iostream>
#include <limits>

PyramidBoard::PyramidBoard()
	: bgf::Board<char>(3, 5, BLOCKED_CELL) {
	for (int row = 0; row < rows; ++row) {
		int first = row == 0 ? 2 : row == 1 ? 1 : 0;
		int last = row == 0 ? 2 : row == 1 ? 3 : 4;
		for (int col = first; col <= last; ++col) board[row][col] = EMPTY_CELL;
	}
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
	int row = move.get_x();
	int col = move.get_y();
	if (!in_bounds(row, col) || board[row][col] != EMPTY_CELL) return false;
	board[row][col] = move.get_symbol();
	++n_moves;
	return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
	int row = move.get_x();
	int col = move.get_y();
	if (!in_bounds(row, col) || board[row][col] != move.get_symbol()) return false;
	board[row][col] = EMPTY_CELL;
	if (n_moves > 0) --n_moves;
	return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
	char symbol = player.get_symbol();
	const int lines[][3][2] = {
		{{0, 2}, {1, 1}, {2, 0}}, {{0, 2}, {1, 2}, {2, 2}},
		{{0, 2}, {1, 3}, {2, 4}}, {{1, 1}, {1, 2}, {1, 3}},
		{{2, 0}, {2, 1}, {2, 2}}, {{2, 1}, {2, 2}, {2, 3}},
		{{2, 2}, {2, 3}, {2, 4}}
	};
	for (const auto& line : lines) {
		if (board[line[0][0]][line[0][1]] == symbol &&
			board[line[1][0]][line[1][1]] == symbol &&
			board[line[2][0]][line[2][1]] == symbol) return true;
	}
	return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves >= 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
	return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	for (int row = 0; row < rows; ++row) {
		for (int col = 0; col < columns; ++col) {
			if (board[row][col] == EMPTY_CELL) moves.emplace_back(row, col, symbol);
		}
	}
	return moves;
}

PyramidAIPlayer::PyramidAIPlayer(std::string name, char symbol)
	: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidAIPlayer::opponent_symbol() const {
	return this->symbol == 'X' ? 'O' : 'X';
}

int PyramidAIPlayer::minimax(bgf::Board<char>& board, int depth, bool is_maximizing) {
	(void)board;
	(void)is_maximizing;
	return depth;
}

std::optional<bgf::Move<char>> PyramidAIPlayer::choose_move() {
	const auto* board = this->get_board_ptr();
	if (!board) return std::nullopt;
	auto moves = board->get_valid_moves(this->symbol);
	return moves.empty() ? std::nullopt : std::optional<bgf::Move<char>>(moves.front());
}

PyramidConsoleUI::PyramidConsoleUI()
	: bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
	auto create_player = [this](const std::string& label, char symbol) {
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);
		if (type == bgf::PlayerType::AI) return std::shared_ptr<bgf::Player<char>>(std::make_shared<PyramidAIPlayer>(name, symbol));
		if (type == bgf::PlayerType::RANDOM) return std::shared_ptr<bgf::Player<char>>(std::make_shared<bgf::RandomPlayer<char>>(name, symbol));
		return std::shared_ptr<bgf::Player<char>>(std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN));
	};
	return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int row, col;
	std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and column: ";
	while (!(std::cin >> row >> col)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid input. Enter two numbers: ";
	}
	return bgf::Move<char>(row, col, player.get_symbol());
}