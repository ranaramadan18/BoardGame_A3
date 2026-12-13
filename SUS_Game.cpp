#include "SUS_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_all_sus() const {
    int count = 0;

    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') ++count;
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') ++count;
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') ++count;
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (letter != 'S' && letter != 'U') return false;

    int current_player_idx = n_moves % 2;

    board[x][y] = letter;
    ++n_moves;

    int new_total = count_all_sus();
    int gained = new_total - total_sus_count;
    if (gained > 0) {
        scores[current_player_idx] += gained;
        total_sus_count = new_total;
    }

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || n_moves == 0) {
        return false;
    }

    // اللاعب الذي نفذ هذه النقلة هو صاحب الدور السابق
    int prev_player_idx = (n_moves - 1) % 2;

    board[x][y] = BLANK;
    --n_moves;

    // إعادة حساب إجمالي S-U-S وطرح النقاط التي كانت مكتسبة من هذه النقلة
    int new_total = count_all_sus();
    int lost_points = total_sus_count - new_total;
    if (lost_points > 0) {
        scores[prev_player_idx] -= lost_points;
        total_sus_count = new_total;
    }

    return true;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return (player.get_symbol() == '1') ? (scores[0] > scores[1]) : (scores[1] > scores[0]);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return (player.get_symbol() == '1') ? (scores[0] < scores[1]) : (scores[1] < scores[0]);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == 9) && (scores[0] == scores[1]);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 2);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, 'S');
                moves.emplace_back(i, j, 'U');
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
    ai_index(symbol == '1' ? 0 : 1) {
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, int alpha, int beta, bool is_maximizing) {
    // حالة التوقف: امتلاء اللوحة (9 نقلات)
    if (sim_board.get_n_moves() == 9) {
        int my_score = sim_board.get_score(ai_index);
        int opp_score = sim_board.get_score(1 - ai_index);
        return my_score - opp_score; // تعظيم فرق النقاط لصالح الذكاء الاصطناعي
    }

    auto moves = sim_board.get_valid_moves(this->symbol);

    if (is_maximizing) {
        int best_eval = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, alpha, beta, false);
            sim_board.undo_move(move);

            best_eval = std::max(best_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // Alpha-Beta Pruning
        }
        return best_eval;
    }
    else {
        int best_eval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, alpha, beta, true);
            sim_board.undo_move(move);

            best_eval = std::min(best_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break; // Alpha-Beta Pruning
        }
        return best_eval;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* base_board = this->get_board_ptr();
    if (!base_board) return std::nullopt;

    // إنشاء نسخة خاصة (Clone) لتجربة النقلات عليها بأمان
    auto cloned_ptr = base_board->clone();
    auto* sim_board = dynamic_cast<SUSBoard*>(cloned_ptr.get());
    if (!sim_board) return std::nullopt;

    auto moves = sim_board->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char id_symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label); // تدعم 1: Human, 2: Random, 3: Smart AI

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, id_symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<SUSMinimaxPlayer>(name, id_symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, id_symbol, bgf::PlayerType::HUMAN);
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    if (const auto* sus_board = dynamic_cast<const SUSBoard*>(player.get_board_ptr())) {
        std::cout << "Current Score -> Player 1: " << sus_board->get_score(0)
            << " | Player 2: " << sus_board->get_score(1) << "\n";
    }

    int x, y;
    char letter;
    std::cout << player.get_name() << ", enter row (0-2), column (0-2), and letter (S or U): ";

    while (!(std::cin >> x >> y >> letter)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, col, and letter (S/U): ";
    }

    return bgf::Move<char>(x, y, letter);
}