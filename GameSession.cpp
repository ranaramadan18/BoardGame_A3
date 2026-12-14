// GameSession.cpp
// Adapts every bgf:: game (untouched) to the GUI-friendly IGameSession interface.
// No Qt, no <iostream> use, no console UI classes: all turns go through
// bgf::GameEngine<T>::submit_move() / step_ai().
#include "GameSession.h"

#include "BoardGame_Framework.h"

// Existing game headers (must stay untouched)
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "5x5_Tic.h"
#include "word_Tic_Tac_Toe.h"
#include "Misere.h"
#include "Diamond.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <array>
#include <cctype>
#include <cstdlib>
#include <functional>
#include <set>
#include <type_traits>
#include <utility>

namespace gui {

// ---------------------------------------------------------------------------
// Game catalogue
// ---------------------------------------------------------------------------
const std::vector<GameInfo>& allGames() {
    static const std::vector<GameInfo> games = {
        { GameId::XO, "Classic X-O",
          "Get three of your marks in a row (horizontal, vertical or diagonal) on a 3x3 grid.",
          "Smart AI (Minimax)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::SUS, "SUS",
          "Each turn place an S or a U (pick it with the toggle above the board). Every S-U-S line you complete "
          "scores a point. When all 9 cells are filled the higher score wins.",
          "Smart AI (Minimax)", "Player 1", "Player 2" },
        { GameId::FourInARow, "Four-in-a-Row",
          "6x7 grid. Click a column to drop your piece into its lowest free row. First to connect four wins.",
          "Smart AI (Minimax, depth 6)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::FiveByFive, "5x5 Tic-Tac-Toe",
          "Play until 24 of the 25 cells are filled. Every three-in-a-row you form counts; "
          "the player with more groups wins.",
          nullptr, "Player 1 (X)", "Player 2 (O)" },
        { GameId::Word, "Word Tic-Tac-Toe",
          "Click an empty cell and type any letter A-Z. Whoever leaves a valid 3-letter word (from dic.txt) "
          "in a row, column or diagonal wins.",
          nullptr, "Player 1", "Player 2" },
        { GameId::Misere, "Misere Tic-Tac-Toe",
          "Reverse tic-tac-toe: if you complete three in a row, you LOSE.",
          "Smart AI (Minimax)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::Diamond, "Diamond Tic-Tac-Toe",
          "Diamond-shaped board with 25 playable cells. Win by forming a line of 3 and a line of 4 of your "
          "marks in different directions that share at most one cell.",
          "Smart AI (Alpha-Beta)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::FourByFour, "4x4 Tic-Tac-Toe",
          "Each side starts with four pieces. Click one of your pieces, then click an empty cell directly "
          "next to it to slide there. First to line up three wins.",
          "AI (first legal move)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::Pyramid, "Pyramid Tic-Tac-Toe",
          "Pyramid-shaped board (1 + 3 + 5 cells). Form three in a row along a pyramid line to win.",
          "AI (first legal move)", "Player 1 (X)", "Player 2 (O)" },
        { GameId::Numerical, "Numerical Tic-Tac-Toe",
          "Player 1 plays odd numbers (1,3,5,7,9), Player 2 plays even numbers (2,4,6,8). Each number is used "
          "once. First to complete a line that adds up to 15 wins.",
          nullptr, "Player 1 (odd)", "Player 2 (even)" },
        { GameId::Infinity, "Infinity Tic-Tac-Toe",
          "Only the six most recent marks stay on the board - the oldest one disappears. Get three in a row.",
          nullptr, "Player 1 (X)", "Player 2 (O)" },
        { GameId::Memory, "Memory Tic-Tac-Toe",
          "Placed marks are hidden and shown as '?'. Remember who played where and get three in a row.",
          nullptr, "Player 1 (X)", "Player 2 (O)" },
    };
    return games;
}

const GameInfo& gameInfo(GameId id) {
    return allGames().at(static_cast<std::size_t>(id));
}

namespace {

// ---------------------------------------------------------------------------
// Display helpers (char boards use ' ', '.', '#' as blank/blocked; int board uses 0)
// ---------------------------------------------------------------------------
CellView cellFromValue(char v) {
    if (v == ' ' || v == '.') return { CellType::Empty, {} };
    if (v == '#') return { CellType::Hidden, {} };
    return { CellType::Mark, std::string(1, v) };
}

CellView cellFromValue(int v) {
    if (v == 0) return { CellType::Empty, {} };
    return { CellType::Mark, std::to_string(v) };
}

// ---------------------------------------------------------------------------
// Generic session: drives one bgf::GameEngine<T> (T = char for 11 games, int for Numerical)
// ---------------------------------------------------------------------------
template <typename T>
class SessionImpl final : public IGameSession {
public:
    using BoardT = bgf::Board<T>;
    using PlayerT = bgf::Player<T>;
    using ShapeFn = std::function<bool(int, int)>;

    SessionImpl(GameId id,
                std::shared_ptr<BoardT> board,
                std::array<std::shared_ptr<PlayerT>, 2> players,
                ShapeFn shape,
                std::array<std::string, 2> tags)
        : id_(id),
          board_(std::move(board)),
          players_(std::move(players)),
          shape_(std::move(shape)),
          tags_(std::move(tags)),
          engine_(board_, players_) {
        refresh();
    }

    // ---- board view ----
    int rows() const override { return board_->get_rows(); }
    int cols() const override { return board_->get_columns(); }

    CellView cell(int r, int c) const override {
        if (r < 0 || c < 0 || r >= rows() || c >= cols() || !shape_(r, c))
            return { CellType::Hidden, {} };
        return cellFromValue(display_[r][c]);
    }

    bool isSelected(int r, int c) const override {
        return origin_ && origin_->first == r && origin_->second == c;
    }

    bool isHint(int r, int c) const override {
        if (!origin_ || id_ != GameId::FourByFour) return false;
        if (cell(r, c).type != CellType::Empty) return false;
        return std::abs(r - origin_->first) + std::abs(c - origin_->second) == 1;
    }

    // ---- status ----
    bool isOver() const override {
        return stalemate_ || engine_.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::string statusMessage() const override {
        if (engine_.get_status() != bgf::GameStatus::IN_PROGRESS)
            return engine_.get_status_message();
        if (stalemate_)
            return stalemateReason_;
        return {};
    }

    std::string currentPlayerName() const override { return engine_.get_current_player().get_name(); }
    int currentPlayerIndex() const override {
        return (&engine_.get_current_player() == players_[0].get()) ? 0 : 1;
    }
    std::string currentPlayerTag() const override { return tags_[currentPlayerIndex()]; }
    bool currentIsHuman() const override {
        return engine_.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    std::string infoLine() const override {
        if constexpr (std::is_same_v<T, char>) {
            if (id_ == GameId::SUS) {
                if (const auto* sus = dynamic_cast<const SUSBoard*>(board_.get())) {
                    return "Score  |  " + players_[0]->get_name() + ": " + std::to_string(sus->get_score(0)) +
                           "   -   " + players_[1]->get_name() + ": " + std::to_string(sus->get_score(1));
                }
            }
        } else {
            if (id_ == GameId::Numerical) {
                std::string odd, even;
                for (int n : remainingNumbers(true))  odd  += std::to_string(n) + " ";
                for (int n : remainingNumbers(false)) even += std::to_string(n) + " ";
                return "Odd left: " + odd + "  |  Even left: " + even;
            }
        }
        return {};
    }

    std::vector<std::string> letterChoices() const override {
        if (id_ == GameId::SUS) return { "S", "U" };
        return {};
    }

    // ---- input ----
    std::optional<PromptSpec> promptFor(int r, int c) const override {
        if (isOver() || !currentIsHuman()) return std::nullopt;
        if (cell(r, c).type != CellType::Empty) return std::nullopt;

        if (id_ == GameId::Word) {
            PromptSpec s;
            s.title = "Word Tic-Tac-Toe";
            s.label = "Enter a letter (A-Z) for this cell:";
            s.freeText = true;
            return s;
        }
        if constexpr (std::is_same_v<T, int>) {
            if (id_ == GameId::Numerical) {
                PromptSpec s;
                const bool odd = (board_->get_n_moves() % 2 == 0);
                s.title = "Numerical Tic-Tac-Toe";
                s.label = odd ? "Pick one of your numbers (odd):" : "Pick one of your numbers (even):";
                for (int n : remainingNumbers(odd)) s.choices.push_back(std::to_string(n));
                if (s.choices.empty()) return std::nullopt;
                return s;
            }
        }
        return std::nullopt;
    }

    ClickResult humanClick(int r, int c, const std::string& choice) override {
        if (isOver()) return { false, "The game is over." };
        if (!currentIsHuman()) return { false, "Please wait for the computer to move." };
        if (cell(r, c).type == CellType::Hidden) return { false, "That cell is not part of the board." };

        const T sym = engine_.get_current_player().get_symbol();

        if constexpr (std::is_same_v<T, char>) {
            switch (id_) {
            case GameId::FourByFour:
                return fourByFourClick(r, c, sym);

            case GameId::FourInARow:
                // Row is ignored by FourInARowBoard::update_board: the piece drops to the lowest free row.
                return submit(bgf::Move<char>(0, c, sym), "That column is full.");

            case GameId::SUS: {
                const char letter = choice.empty() ? '\0'
                    : static_cast<char>(std::toupper(static_cast<unsigned char>(choice[0])));
                if (letter != 'S' && letter != 'U') return { false, "Pick S or U first." };
                return submit(bgf::Move<char>(r, c, letter), "That cell is already taken.");
            }

            case GameId::Word: {
                const char letter = choice.empty() ? '\0'
                    : static_cast<char>(std::toupper(static_cast<unsigned char>(choice[0])));
                if (choice.size() != 1 || letter < 'A' || letter > 'Z')
                    return { false, "Please enter exactly one letter from A to Z." };
                return submit(bgf::Move<char>(r, c, letter), "That cell is already taken.");
            }

            default:
                return submit(bgf::Move<char>(r, c, sym), "That cell is already taken.");
            }
        } else {
            // Numerical Tic-Tac-Toe: the "symbol" of a Move is the chosen number.
            int num = 0;
            try { num = std::stoi(choice); } catch (...) { num = 0; }
            if (num < 1 || num > 9) return { false, "Pick one of your numbers first." };
            return submit(bgf::Move<int>(r, c, num), "Illegal move (cell taken or number not allowed).");
        }
    }

    bool stepAI() override {
        if (isOver() || currentIsHuman()) return false;
        origin_.reset();
        const bool ok = engine_.step_ai();
        if (ok) {
            refresh();
        } else if (!isOver()) {
            // The computer player produced no legal move: stop instead of looping forever.
            stalemate_ = true;
            stalemateReason_ = "The computer has no legal move - the game ends in a draw.";
        }
        return ok;
    }

private:
    ClickResult submit(const bgf::Move<T>& move, const char* errorText) {
        if (!engine_.submit_move(move)) return { false, errorText };
        origin_.reset();
        refresh();
        return { true, {} };
    }

    // 4x4: first click selects an own piece, second click picks the adjacent destination.
    ClickResult fourByFourClick(int r, int c, char sym) {
        if constexpr (std::is_same_v<T, char>) {
            const char v = display_[r][c];

            if (!origin_) {
                if (v == sym) {
                    origin_ = std::make_pair(r, c);
                    return { true, "Now click an empty cell next to the selected piece." };
                }
                return { false, "Select one of your own pieces first." };
            }
            if (origin_->first == r && origin_->second == c) {
                origin_.reset();
                return { true, "Selection cleared." };
            }
            if (v == sym) {
                origin_ = std::make_pair(r, c);
                return { true, "Piece re-selected." };
            }

            const bgf::Move<char> move(r, c, sym, origin_);  // optional-origin constructor
            if (!engine_.submit_move(move))
                return { false, "Illegal move: choose an empty cell directly next to the selected piece." };

            origin_.reset();
            refresh();
            return { true, {} };
        } else {
            (void)r; (void)c; (void)sym;
            return { false, {} };
        }
    }

    // Numbers 1..9 not yet on the board, filtered by parity (odd = Player 1, even = Player 2).
    std::vector<int> remainingNumbers(bool odd) const {
        std::array<bool, 10> used{};
        for (const auto& row : board_->get_board_matrix())
            for (const T& v : row) {
                const int n = static_cast<int>(v);
                if (n >= 1 && n <= 9) used[n] = true;
            }
        std::vector<int> out;
        for (int n = 1; n <= 9; ++n)
            if (!used[n] && ((n % 2 != 0) == odd)) out.push_back(n);
        return out;
    }

    void refresh() {
        // Memory / Infinity / etc. all render from the board's own display matrix.
        display_ = board_->get_display_matrix();

        // Safety net (e.g. a 4x4 player that is completely blocked): the engine has no "pass".
        if (!stalemate_ && engine_.get_status() == bgf::GameStatus::IN_PROGRESS) {
            const T sym = engine_.get_current_player().get_symbol();
            if (board_->get_valid_moves(sym).empty()) {
                stalemate_ = true;
                stalemateReason_ = engine_.get_current_player().get_name() +
                                   " has no legal move - the game ends in a draw.";
            }
        }
    }

    GameId id_;
    std::shared_ptr<BoardT> board_;
    std::array<std::shared_ptr<PlayerT>, 2> players_;
    ShapeFn shape_;
    std::array<std::string, 2> tags_;
    bgf::GameEngine<T> engine_;  // declared after board_/players_ (initialised from them)

    std::vector<std::vector<T>> display_;
    std::optional<std::pair<int, int>> origin_;
    bool stalemate_ = false;
    std::string stalemateReason_;
};

// ---------------------------------------------------------------------------
// Player factories (Human / bgf::RandomPlayer / the game's own Smart AI class)
// ---------------------------------------------------------------------------
using CharPlayer = std::shared_ptr<bgf::Player<char>>;
using IntPlayer = std::shared_ptr<bgf::Player<int>>;

CharPlayer makeCharPlayer(GameId id, const std::string& name, char sym, PlayerKind kind) {
    if (kind == PlayerKind::Human)
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);

    if (kind == PlayerKind::Smart) {
        switch (id) {
        case GameId::XO:         return std::make_shared<XOMinimaxPlayer>(name, sym);
        case GameId::SUS:        return std::make_shared<SUSMinimaxPlayer>(name, sym);
        case GameId::FourInARow: return std::make_shared<FourInARowAIPlayer>(name, sym, 6);
        case GameId::Misere:     return std::make_shared<MisereAIPlayer>(name, sym);
        case GameId::Diamond:    return std::make_shared<DiamondAIPlayer>(name, sym);
        case GameId::FourByFour: return std::make_shared<FourByFourAIPlayer>(name, sym);
        case GameId::Pyramid:    return std::make_shared<PyramidAIPlayer>(name, sym);
        default: break;  // no Smart AI class exists for this game -> fall back to Random
        }
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
}

IntPlayer makeIntPlayer(const std::string& name, int sym, PlayerKind kind) {
    if (kind == PlayerKind::Human)
        return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
    return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
}

template <typename BoardType>
std::unique_ptr<IGameSession> makeCharSession(GameId id,
                                              const std::string& n1, PlayerKind k1,
                                              const std::string& n2, PlayerKind k2,
                                              char s1, char s2,
                                              std::array<std::string, 2> tags,
                                              std::function<bool(int, int)> shape = {}) {
    auto board = std::make_shared<BoardType>();
    std::array<CharPlayer, 2> players{ makeCharPlayer(id, n1, s1, k1), makeCharPlayer(id, n2, s2, k2) };
    if (!shape) shape = [](int, int) { return true; };
    return std::make_unique<SessionImpl<char>>(id, board, players, std::move(shape), std::move(tags));
}

}  // namespace

// ---------------------------------------------------------------------------
// Factory
// ---------------------------------------------------------------------------
std::unique_ptr<IGameSession> createSession(GameId id,
                                            const std::string& n1, PlayerKind k1,
                                            const std::string& n2, PlayerKind k2) {
    const std::array<std::string, 2> xo{ "X", "O" };
    const std::array<std::string, 2> numbered{ "Player 1", "Player 2" };

    switch (id) {
    case GameId::XO:
        return makeCharSession<XOBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::SUS:   // player ids are '1' / '2' (SUSMinimaxPlayer relies on that)
        return makeCharSession<SUSBoard>(id, n1, k1, n2, k2, '1', '2', numbered);
    case GameId::FourInARow:
        return makeCharSession<FourInARowBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::FiveByFive:
        return makeCharSession<FiveByFiveBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::Word:
        return makeCharSession<WordBoard>(id, n1, k1, n2, k2, '1', '2', numbered);
    case GameId::Misere:
        return makeCharSession<MisereBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::Diamond:
        return makeCharSession<DiamondBoard>(id, n1, k1, n2, k2, 'X', 'O', xo,
            [](int r, int c) { return DiamondBoard::is_valid_cell(r, c); });
    case GameId::FourByFour:
        return makeCharSession<FourByFourBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::Pyramid: {
        // PyramidBoard exposes no "is valid cell" helper: a fresh board's playable cells are exactly
        // the cells that appear in its initial get_valid_moves().
        std::set<std::pair<int, int>> playable;
        PyramidBoard probe;
        for (const auto& m : probe.get_valid_moves('X')) playable.insert({ m.get_x(), m.get_y() });
        return makeCharSession<PyramidBoard>(id, n1, k1, n2, k2, 'X', 'O', xo,
            [playable](int r, int c) { return playable.count({ r, c }) > 0; });
    }
    case GameId::Infinity:
        return makeCharSession<InfinityBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);
    case GameId::Memory:
        return makeCharSession<MemoryBoard>(id, n1, k1, n2, k2, 'X', 'O', xo);

    case GameId::Numerical: {
        auto board = std::make_shared<NumericalBoard>();
        std::array<IntPlayer, 2> players{ makeIntPlayer(n1, 1, k1), makeIntPlayer(n2, 2, k2) };
        std::array<std::string, 2> tags{ "Player 1 (odd)", "Player 2 (even)" };
        return std::make_unique<SessionImpl<int>>(
            id, board, players, [](int, int) { return true; }, tags);
    }
    }
    return nullptr;
}

}  // namespace gui
