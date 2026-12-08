#include "Numerical_Game.h"
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
    used_numbers.fill(false);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // التحقق من حدود اللوحة وأن الخانة فارغة
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    // التحقق من أن الرقم بين 1 و 9 ولم يُستخدم من قبل
    if (num < 1 || num > 9 || used_numbers[num]) {
        return false;
    }

    // اللاعب الأول (دور زوجي في العداد 2, 4...) يلعب بأرقام فردية فقط
    // اللاعب الثاني (دور فردي في العداد 1, 3, 5...) يلعب بأرقام زوجية فقط
    bool is_first_player_turn = (n_moves % 2 == 0);
    if (is_first_player_turn && (num % 2 == 0)) {
        return false;
    }
    if (!is_first_player_turn && (num % 2 != 0)) {
        return false;
    }

    board[x][y] = num;
    used_numbers[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    auto check_line = [](int a, int b, int c) {
        return (a != BLANK && b != BLANK && c != BLANK) && (a + b + c == 15);
        };

    // فحص الصفوف والأعمدة
    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2]) ||
            check_line(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    // فحص القطرين
    return check_line(board[0][0], board[1][1], board[2][2]) ||
        check_line(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    bool need_odd = (n_moves % 2 == 0);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num = 1; num <= 9; ++num) {
                    if (!used_numbers[num]) {
                        if ((need_odd && num % 2 != 0) || (!need_odd && num % 2 == 0)) {
                            moves.emplace_back(i, j, num);
                        }
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int id_symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
            << "1. Human\n"
            << "2. Random Computer\n> ";

        int choice = 1;
        while (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<int>>(name, id_symbol);
        }
        return std::make_shared<bgf::Player<int>>(name, id_symbol, bgf::PlayerType::HUMAN);
        };

    return {
        create_player("Player 1 (Odd numbers: 1, 3, 5, 7, 9)", 1),
        create_player("Player 2 (Even numbers: 2, 4, 6, 8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), column (0-2), and your number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, col, and number: ";
    }

    return bgf::Move<int>(x, y, num);
}
