#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '?'; 
    //هنا طبقنا مبدا الكبسله الخانه الفاضيه بتتساب زى مهيا و الى بكتب فيها بحط علامه ؟
public:
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    // بيرجع هنا ترو لو الحركه اتنفذت صح و غلت لو الحركه مش مسموحه
    bool is_win(const bgf::Player<char>& player) const override;
    // بيراجع بعد كل لعبه حد كسب او لا
    bool is_draw(const bgf::Player<char>& player) const override;
    // هنا حاطيين كونيست قبل اوفر ريد عشان يبقى للقرايه فقط ميعدلش 

    std::vector<std::vector<char>> get_display_matrix() const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};