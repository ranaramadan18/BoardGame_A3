#include "word_Tic_Tac_Toe.h"
#include <iostream>
#include <fstream>
#include <limits>
#include <cctype>
#include <cstdlib>

// ==================== WordBoard ====================

WordBoard::WordBoard()
   
    : bgf::Board<char>(3, 3, BLANK) {
  
    
    load_dictionary("dic.txt");


}
// بنعمل 3 صفوف في 3 عواميد ونملاهم كلهم بمسافات فاضية و نجيب القاموس من ملف 
void WordBoard::load_dictionary(const std::string& filename) {
   
    std::ifstream file(filename);
   
    
    if (!file.is_open()) {
      
        
        std::cerr << "Warning: Could not open " << filename << "\n";
       
        
        return;
   
    
    }
	// بنقرا كل كلمة من القاموس و نضيفها لمجموعة الكلمات 
    while (file >> word) {
        
        
        if (word.length() == 3) {
          
            
            for (char& c : word) {
   
                
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      
            
            
            }
         
            
            dictionary.insert(word);
	
        
        }// بنخلي كل الحروف كبيرة عشان نقدر نقارنها مع الحروف اللي هيلعب بيها اللاعب

    
    }// بنقرا كل كلمة من القاموس و نضيفها لمجموعة الكلمات


}



bool WordBoard::is_valid_word(const std::string& word) const {
   
    
    return dictionary.find(word) != dictionary.end();
}// بنشوف لو الكلمة موجودة في القاموس ولا لأ

bool WordBoard::update_board(const bgf::Move<char>& move) {
   
    int x = move.get_x();
    
    int y = move.get_y();
    
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
	// هنا بناخد الاحداثى الى اللاعب عايز يلعب فيه و الحرف الى عايز يحطه
   
    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(letter))) {
    
        return false;
  

	}// بيتأكد الأول هل المربع ده بره البورد أو حد لعب فيه قبل كده لو آه بيرفض النقلة و كمان بيتأكد ان الحرف اللي هيلعب بيه اللاعب حرف فعلا

   
    board[x][y] = letter;
   
    ++n_moves;
   
    
    return true;

}   // لو المربع تمام وفاضي بيكتب جواه الحرف و بيزوّد عداد النقلات واحد

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    
    for (int i = 0; i < 3; ++i) {
      
        std::string row_word = { board[i][0], board[i][1], board[i][2] };
      
        
        std::string col_word = { board[0][i], board[1][i], board[2][i] };

       
        if (is_valid_word(row_word) || is_valid_word(col_word)) {
            return true;
       
   
		}// بنلف على كل صفوف و كل عواميد البوردة و نشوف لو فيه صف او عمود كله حروف و الكلمة دي موجودة في القاموس يبقى اللاعب كسب
    }

    
   
    std::string diag1 = { board[0][0], board[1][1], board[2][2] };
   
    
    std::string diag2 = { board[0][2], board[1][1], board[2][0] };

    return is_valid_word(diag1) || is_valid_word(diag2);
}// بنشوف الخط المايل من فوق شمال لتحت يمين و الخط المايل من فوق يمين لتحت شمال لو كله حروف و الكلمة دي موجودة في القاموس يبقى اللاعب كسب

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
   
    return n_moves == 9 && !is_win(player);

}// هنا لو ال 9 مربعات اتملوا ومحدش كسب يبقى تعادل

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
  
    
    std::vector<bgf::Move<char>> moves;
 
    
    moves.reserve(9 - n_moves);

    
    for (int i = 0; i < rows; ++i) {
        
        
        
        for (int j = 0; j < columns; ++j) {
            
            if (board[i][j] == BLANK) {
               
                char random_letter = static_cast<char>('A' + (std::rand() % 26));
               
                moves.emplace_back(i, j, random_letter);
            
            }
		}// بنلف على كل مربعات البوردة مربع مربع و لو المربع ده فاضي بنختارله حرف عشوائي  
    }
    return moves;
}
// دي اللي بتعرف الكمبيوتر إيه الأماكن اللي لسه فاضية و تحط مكانها حرف عشوائي
// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
   
    
    : bgf::ConsoleUI<char>(3) {


}
// هنا بنعمل اختيار نوع اللاعب هل هيكون انسان ولا كمبيوتر عشوائي

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
   
    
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
       
        create_player("Player 1", '1'),
      
        
        create_player("Player 2", '2')
    };
}


std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
   
    int x, y;
   
    char letter;

   
    std::cout << "\n" << player.get_name()
      
        << ", enter row (0-2), column (0-2), and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !std::isalpha(static_cast<unsigned char>(letter))) {
      
        std::cin.clear();
      
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      
        std::cout << "Invalid input. Enter x (0-2), y (0-2), and a letter (A-Z): ";
  
    }

   
    return bgf::Move<char>(x, y, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
}// هنا بناخد الاحداثى الى اللاعب عايز يلعب فيه و الحرف الى عايز يحطه