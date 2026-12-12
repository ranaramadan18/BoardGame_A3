#include "Diamond.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <optional>

// ==================== DiamondBoard ====================

// Initializes 7x7 grid with BLANK inside the diamond and BLOCKED outside
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLOCKED) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (is_valid_cell(i, j)) {
                board[i][j] = BLANK;
            }
        }
    }
}
// Returns true if (x, y) satisfies the Manhattan distance <= 3 from center (3, 3)
bool DiamondBoard::is_valid_cell(int x, int y) {
    return std::abs(x - 3) + std::abs(y - 3) <= 3;
}
// Validates and applies a move onto the board
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || !is_valid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }
    else {
        board[x][y] = sym;
        ++n_moves;
        return true;
    }
}
// Undoes a previously played move
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || !is_valid_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }
    else {
        board[x][y] = BLANK;
        --n_moves;
        return true;
    }
}
// Checks if all 25 playable cells are occupied without a win
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}
// Returns a polymorphic clone of the current board state
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}
// Generates all empty playable cells as candidate moves
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
// Finds all 3-mark and 4-mark lines and verifies two non-parallel lines share <= 1 cell
bool DiamondBoard::has_win_lines(char sym) const {
    const int dirs[4][2] = { { 0, 1 },{ 1, 0 },{ 1, 1 },{ 1, -1 } };
    struct Line {
        int dir;
        std::vector<std::pair<int, int>> cells;
    };
    std::vector<Line> lines3;
    std::vector<Line> lines4;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != sym) {
                continue;
            }
            for (int d = 0; d < 4; ++d) {
                int dr = dirs[d][0];
                int dc = dirs[d][1];
                std::vector<std::pair<int, int>> current;
                for (int step = 0; step < 4; ++step) {
                    int nr = r + step * dr;
                    int nc = c + step * dc;
                    if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
                        break;
                    }
                    current.emplace_back(nr, nc);
                    if (step == 2) {
                        lines3.push_back({ d, current });
                    }
                    else if (step == 3) {
                        lines4.push_back({ d, current });
                    }
                }
            }
        }
    }
    for (const auto& l3 : lines3) {
        for (const auto& l4 : lines4) {
            if (l3.dir == l4.dir) {
                continue;
            }
            int shared = 0;
            for (const auto& cell3 : l3.cells) {
                for (const auto& cell4 : l4.cells) {
                    if (cell3 == cell4) {
                        ++shared;
                    }
                }
            }
            if (shared <= 1) {
                return true;
            }
        }
    }
    return false;
}
// Checks if the given player has won
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return has_win_lines(player.get_symbol());
}

// ==================== DiamondMinimaxPlayer ====================


// Initializes AI player attributes
DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}
// Returns the opposing player's mark
char DiamondAIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}
// Evaluates board position using win states, center proximity, and line lengths
int DiamondAIPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    char opp_sym = opponent_symbol();
    bgf::Player<char> opp("opp", opp_sym, bgf::PlayerType::AI);
    if (sim_board.is_win(*this)) {
        return 10000;
    }
    if (sim_board.is_win(opp)) {
        return -10000;
    }
    auto grid = sim_board.get_display_matrix();
    int score = 0;
    const int dirs[4][2] = { { 0, 1 },{ 1, 0 },{ 1, 1 },{ 1, -1 } };
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            char cell = grid[r][c];
            if (cell != symbol && cell != opp_sym) {
                continue;
            }
            int sign = (cell == symbol) ? 1 : -1;
            int center_bonus = 4 - (std::abs(r - 3) + std::abs(c - 3));
            score += sign * center_bonus * 3;
            for (int d = 0; d < 4; ++d) {
                int len = 1;
                for (int step = 1; step < 4; ++step) {
                    int nr = r + step * dirs[d][0];
                    int nc = c + step * dirs[d][1];
                    if (nr < 0 || nr >= 7 || nc < 0 || nc >= 7 || grid[nr][nc] != cell) {
                        break;
                    }
                    ++len;
                }
                if (len == 2) {
                    score += sign * 10;
                }
                else if (len == 3) {
                    score += sign * 60;
                }
                else if (len >= 4) {
                    score += sign * 180;
                }
            }
        }
    }
    return score;
}
// Searches game tree to given depth using Minimax with Alpha-Beta pruning
int DiamondAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    char opp_sym = opponent_symbol();
    bgf::Player<char> opp("opp", opp_sym, bgf::PlayerType::AI);
    if (sim_board.is_win(*this)) {
        return 10000 + depth;
    }
    if (sim_board.is_win(opp)) {
        return -10000 - depth;
    }
    if (depth == 0 || sim_board.is_draw(*this)) {
        return evaluate(sim_board);
    }
    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& mv : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(mv);
            int val = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(mv);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& mv : sim_board.get_valid_moves(opp_sym)) {
            sim_board.update_board(mv);
            int val = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(mv);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
}
// Orders moves by distance to center and picks the highest-scoring move
std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    if (!boardPtr) {
        return std::nullopt;
    }
    auto valid_moves = boardPtr->get_valid_moves(symbol);
    if (valid_moves.empty()) {
        return std::nullopt;
    }
    std::sort(valid_moves.begin(), valid_moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        int dist_a = std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3);
        int dist_b = std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
        return dist_a < dist_b;
        });
    auto sim_board = boardPtr->clone();
    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = valid_moves.front();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    for (const auto& mv : valid_moves) {
        sim_board->update_board(mv);
        int score = minimax(*sim_board, 2, alpha, beta, false);
        sim_board->undo_move(mv);
        if (score > best_score) {
            best_score = score;
            best_move = mv;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

// ==================== DiamondConsoleUI ====================

// Initializes ConsoleUI with cell width 3
DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {}
// Creates Player 1 (X) and Player 2 (O) based on user input
std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };
    const std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };
    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);
        if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<DiamondAIPlayer>(name, symbols[i]);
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
std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-6): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}


