#include "5x5_Tic.h"
#include <iostream>
#include <limits>

// ============ FiveByFiveBoard ===========

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}
// بنعمل 5 صفوف في 5 عواميد ونملاهم كلهم بمسافات فاضية
int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    int count = 0;
    
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j <= 2; ++j) {
            if (board[i][j] == symbol && board[i][j + 1] == symbol && board[i][j + 2] == symbol) {
                ++count;
            }
        }
    }
	//نلف على كل صفوف البوردة و نعد كام مره اتجمع اكس او بشكل افقى

    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == symbol && board[i + 1][j] == symbol && board[i + 2][j] == symbol) {
                ++count;
            }
        }
    }
	//نلف على كل عواميد البوردة و نعد كام مره اتجمع اكس او بشكل راسى
  
    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j <= 2; ++j) {
            if (board[i][j] == symbol && board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol) {
                ++count;
            }
        }
    }
	//نلف على كل المربعات و نعد كام مره اتجمع اكس او بشكل قطرى من فوق شمال لتحت يمين
 
    for (int i = 0; i <= 2; ++i) {
        for (int j = 2; j < 5; ++j) {
            if (board[i][j] == symbol && board[i + 1][j - 1] == symbol && board[i + 2][j - 2] == symbol) {
                ++count;
            }
        }
    }
	//نلف على كل المربعات و نعد كام مره اتجمع اكس او بشكل قطرى من فوق يمين لتحت شمال
    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
   
    int x = move.get_x();
    
    int y = move.get_y();
    
    char sym = move.get_symbol();
	
    // هنا بناخد الاحداثى الى اللاعب عايز يلعب فيه و الحرف الى عايز يحطه
    
    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) {
    
        return false;
   
    }
	// بيتأكد الأول هل المربع ده بره البوردة أو حد لعب فيه قبل كده لو آه بيرفض النقلة
    board[x][y] = sym;
   
    ++n_moves;
   
    return true;
}
//

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
  
    
    if (n_moves < 24) return false;

    char sym = player.get_symbol();
   
    char opp = (sym == 'X') ? 'O' : 'X';

    return count_three_in_a_row(sym) > count_three_in_a_row(opp);
}

// هنا بتعد الجروبات و تشوف مين اكتر

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    
    char sym = player.get_symbol();
   
    
    char opp = (sym == 'X') ? 'O' : 'X';

   
    return count_three_in_a_row(sym) < count_three_in_a_row(opp);

}
// هنا بتعد الجروبات و تشوف مين اقل



bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    
    if (n_moves < 24) return false;

    char sym = player.get_symbol();
   
    char opp = (sym == 'X') ? 'O' : 'X';

   
    return count_three_in_a_row(sym) == count_three_in_a_row(opp);

}
// هنا بتعد الجروبات و تشوف لو الاتنين متساويين يبقى تعادل

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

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
// دي اللي بتعرف الكمبيوتر إيه الأماكن اللي لسه فاضية.
// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
   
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
// هنا بنعمل اختيار نوع اللاعب هل هيكون انسان ولا كمبيوتر عشوائي
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
   
    int x, y;
  
    
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
    
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
   
        std::cin.clear();
      
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
     
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }


  
    return bgf::Move<char>(x, y, player.get_symbol());

}
// هنا بناخد الاحداثى الى اللاعب عايز يلعب فيه و الحرف الى عايز يحطه