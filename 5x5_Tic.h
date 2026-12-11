#pragma once
#include "BoardGame_Framework.h"

class FiveByFiveBoard : public bgf::Board<char> {

private:
  
    static constexpr char BLANK = ' ';
    //كل المربع الفاضي في البورد

  
    int count_three_in_a_row(char symbol) const;
    //  بنلف على البورد و نعد كام مره اتجمع اكس او بشكل افقى او راسى او قطرى

public:
   
    FiveByFiveBoard();
    // بوردة مقاسها كلها فاضية مقاسها 5فى 5
  
    bool update_board(const bgf::Move<char>& move) override;
    // بناخد الاحداثى الى اللاعب عايز يلعب فيه
   
    bool is_win(const bgf::Player<char>& player) const override;
   // بتعد الجروبات و تشوف مين اكتر


    bool is_lose(const bgf::Player<char>& player) const override;
    // بتعد الجروبات و تشوف مين اقل

    bool is_draw(const bgf::Player<char>& player) const override;
   
	//  بتعد الجروبات و تشوف لو الاتنين متساويين يبقى تعادل
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
	// دي اللي بتعرف الكمبيوتر إيه الأماكن اللي لسه فاضية.
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {

public:
  
    
    FiveByFiveConsoleUI();

  
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
   
    
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;


};
// هنا بنعمل اختيار نوع اللاعب هل هيكون انسان ولا كمبيوتر عشوائي