#include "FourInARow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    // التحقق من صحة رقم العمود (0 إلى 6)
    if (col < 0 || col >= columns) {
        return false;
    }

    // البحث عن أدنى صف فارغ في هذا العمود (من الصف 5 إلى الصف 0)
    int target_row = -1;
    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) {
            target_row = r;
            break;
        }
    }

    // العمود ممتلئ بالكامل
    if (target_row == -1) {
        return false;
    }

    board[target_row][col] = sym;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns || n_moves == 0) {
        return false;
    }

    // إزالة أعلى قطعة موجودة في هذا العمود (من الصف 0 إلى الصف 5)
    for (int r = 0; r < rows; ++r) {
        if (board[r][col] != BLANK) {
            board[r][col] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

bool FourInARowBoard::check_four(char s) const {
    // 1. فحص أفقي
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) {
                return true;
            }
        }
    }

    // 2. فحص رأسي
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) {
                return true;
            }
        }
    }

    // 3. فحص قطري (من أعلى اليسار إلى أسفل اليمين)
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                return true;
            }
        }
    }

    // 4. فحص قطري عكسي (من أسفل اليسار إلى أعلى اليمين)
    for (int r = 3; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r - 1][c + 1] == s &&
                board[r - 2][c + 2] == s && board[r - 3][c + 3] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    return check_four(player.get_symbol());
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == rows * columns) && !is_win(player);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    // ترتيب الأعمدة من المنتصف للأطراف (3, 2, 4, 1, 5, 0, 6) لتحسين كفاءة Alpha-Beta Pruning
    static constexpr std::array<int, 7> col_order = { 3, 2, 4, 1, 5, 0, 6 };

    for (int c : col_order) {
        if (board[0][c] == BLANK) {
            // نمرر الصف 0 كقيمة شكلية لأن update_board تحسب أدنى صف فارغ تلقائياً
            moves.emplace_back(0, c, symbol);
        }
    }
    return moves;
}

int FourInARowBoard::score_window(char c1, char c2, char c3, char c4, char ai_sym, char opp_sym) const {
    int ai_count = 0, opp_count = 0, empty_count = 0;
    for (char ch : {c1, c2, c3, c4}) {
        if (ch == ai_sym) ++ai_count;
        else if (ch == opp_sym) ++opp_count;
        else ++empty_count;
    }

    if (ai_count == 4) return 10000;
    if (opp_count == 4) return -10000;

    int score = 0;
    if (ai_count == 3 && empty_count == 1) score += 10;
    else if (ai_count == 2 && empty_count == 2) score += 3;

    if (opp_count == 3 && empty_count == 1) score -= 12; // أولوية لمنع فوز الخصم
    return score;
}

int FourInARowBoard::evaluate_board(char ai_sym, char opp_sym) const {
    int score = 0;

    // مكافأة السيطرة على العمود الأوسط (العمود 3)
    for (int r = 0; r < rows; ++r) {
        if (board[r][3] == ai_sym) score += 4;
        else if (board[r][3] == opp_sym) score -= 4;
    }

    // تقييم كل النوافذ الرباعية (أفقي، رأسي، قطري)
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            score += score_window(board[r][c], board[r][c + 1], board[r][c + 2], board[r][c + 3], ai_sym, opp_sym);
        }
    }
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            score += score_window(board[r][c], board[r + 1][c], board[r + 2][c], board[r + 3][c], ai_sym, opp_sym);
        }
    }
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            score += score_window(board[r][c], board[r + 1][c + 1], board[r + 2][c + 2], board[r + 3][c + 3], ai_sym, opp_sym);
        }
    }
    for (int r = 3; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            score += score_window(board[r][c], board[r - 1][c + 1], board[r - 2][c + 2], board[r - 3][c + 3], ai_sym, opp_sym);
        }
    }

    return score;
}

// ==================== FourInARowAIPlayer ====================

FourInARowAIPlayer::FourInARowAIPlayer(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
    max_depth(depth),
    opp_symbol(symbol == 'X' ? 'O' : 'X') {
}

int FourInARowAIPlayer::minimax(FourInARowBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) {
    bgf::Player<char> ai_dummy("AI", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("OPP", opp_symbol, bgf::PlayerType::HUMAN);

    // حالات التوقف الفوري (فوز، خسارة، تعادل، أو الوصول لأقصى عمق بحث)
    if (sim_board.is_win(ai_dummy)) return 100000 + depth; // تفضيل الفوز الأسرع
    if (sim_board.is_win(opp_dummy)) return -100000 - depth; // تأخير الخسارة قدر الإمكان
    if (sim_board.get_n_moves() == 42) return 0;
    if (depth == 0) {
        return sim_board.evaluate_board(this->symbol, opp_symbol);
    }

    char active_sym = is_maximizing ? this->symbol : opp_symbol;
    auto moves = sim_board.get_valid_moves(active_sym);

    if (is_maximizing) {
        int best_eval = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(move);

            best_eval = std::max(best_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return best_eval;
    }
    else {
        int best_eval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(move);

            best_eval = std::min(best_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return best_eval;
    }
}

std::optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
    const bgf::Board<char>* base_board = this->get_board_ptr();
    if (!base_board) return std::nullopt;

    auto cloned_ptr = base_board->clone();
    auto* sim_board = dynamic_cast<FourInARowBoard*>(cloned_ptr.get());
    if (!sim_board) return std::nullopt;

    auto moves = sim_board->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves[0];
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, max_depth - 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<FourInARowAIPlayer>(name, symbol, 6);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column number between 0 and 6: ";
    }

    // الصف 0 قيمة شكلية لأن update_board تُنزل العلامة في أدنى صف متاح تلقائياً
    return bgf::Move<char>(0, col, player.get_symbol());
}