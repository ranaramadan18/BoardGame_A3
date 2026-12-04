#include "Memory_Game.h"
#include <iostream>
#include <limits>

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}
//بنعمل3 صفوف في 3 عواميد، ونملاهم كلهم بمسافات فاضية


bool MemoryBoard::update_board(const bgf::Move<char>& move) {

    
    // نيسجل نقلة اللاعب
    
    int x = move.get_x();
    
    // نشوف اللاعب عايز يلعب في أنهي صف 
    
    int y = move.get_y();
    
    // نشوف اللاعب عايز يلعب في أنهي عمود 
    
    char sym = move.get_symbol();
    
    // نشوف اللاعب ده هيلعب اكس ولا او
    
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
    
        return false;
    
    }
    //بيتأكد الأول هل المربع ده بره البوردة أو حد لعب فيه قبل كده لو آه بيرفض النقلة 
    
    board[x][y] = sym;
    //لو المربع تمام وفاضي بيكتب جواه X أو O
    
    ++n_moves;
    // بيزوّد عداد النقلات واحد
    
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
  //بيشوف حد كسب ولا لأ
    
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
    
        //بيلف على الـ 3 صفوف والـ 3 عواميد واحد واحد
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            
            //بيشوف هل الصف ده كله مليان بنفس الحرف
            
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            //بيشوف هل العمود ده كله مليان بنفس الحرف
            
            return true;
        }
    }

    
    
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
       // بيشوف الخط المايلمن فوق شمال لتحت يمين لو كله نفس الحرف
         
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}
// بيشوف الخط المايلمن فوق يمين لتحت شمال لو كله نفس الحرف
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
  //  بيشوف اللعبة خلصت تعادل ولا لأ
    
    return n_moves == 9 && !is_win(player);
}
// هنا لو ال 9 مربعات اتملوا ومحدش كسب يبقى تعادل

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {

    // للعب الحقيقى
    std::vector<std::vector<char>> hidden_board(rows, std::vector<char>(columns, HIDDEN));

    //تملاها كلها بعلامات استفهام ? عشان تخبي اللعب الحقيقي
    return hidden_board;


}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {

    //دي اللي بتعرف الكمبيوتر إيه الأماكن اللي لسه فاضية.
    std::vector<bgf::Move<char>> moves;


    moves.reserve(9 - n_moves);


    for (int i = 0; i < rows; ++i) {

//بتلف على كل مربعات البوردة مربع مربع

        for (int j = 0; j < columns; ++j) {


            if (board[i][j] == BLANK) {

                //كل ما نلاقي مربع فاضي، تكتب مكانه في الورقة
                moves.emplace_back(i, j, symbol);


            }
        }
    }


    return moves;


}

// ==================== MemoryConsoleUI ====================


MemoryConsoleUI::MemoryConsoleUI()
   
    
    : bgf::ConsoleUI<char>(3) {


}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
  
    
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
   
        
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
          
            
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

       
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
       
        
        };


    return {
       
        
        create_player("Player X", 'X'),
       
        
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
   
    
    int x, y;
   
    
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
      
        
        << "), enter x and y (0 to 2): ";



   
    
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
       
        
        std::cin.clear();
       
        
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      
        
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
   
    
    }



    return bgf::Move<char>(x, y, player.get_symbol());


}