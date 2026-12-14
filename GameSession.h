// GameSession.h
// Qt-free bridge between the GUI and the (untouched) bgf:: board-game framework.
// The GUI only ever talks to IGameSession; everything game-specific (Move formats,
// symbols, AI classes, board shapes, char-vs-int engines) lives in GameSession.cpp.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gui {

enum class GameId {
    XO = 0,
    SUS,
    FourInARow,
    FiveByFive,
    Word,
    Misere,
    Diamond,
    FourByFour,
    Pyramid,
    Numerical,
    Infinity,
    Memory
};

enum class PlayerKind { Human, Random, Smart };

struct GameInfo {
    GameId id;
    const char* title;
    const char* rules;       // one-paragraph rules summary shown on the menu
    const char* smartLabel;  // nullptr => the game has no Smart AI class
    const char* seat1;       // label for seat 1 (e.g. "Player 1 (X)")
    const char* seat2;
};

// All 12 games in menu order.
const std::vector<GameInfo>& allGames();
const GameInfo& gameInfo(GameId id);

enum class CellType {
    Hidden,  // not part of the board shape (Diamond / Pyramid corners)
    Empty,
    Mark     // something is displayed here (text)
};

struct CellView {
    CellType type = CellType::Empty;
    std::string text;
};

struct PromptSpec {
    std::string title;
    std::string label;
    std::vector<std::string> choices;  // non-empty => pick from list
    bool freeText = false;             // true => single letter A-Z
};

struct ClickResult {
    bool accepted = false;  // true if the click changed game state (move or selection)
    std::string message;    // optional hint / error for the status line
};

class IGameSession {
public:
    virtual ~IGameSession() = default;

    // ---- board view (always built from board->get_display_matrix()) ----
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual CellView cell(int r, int c) const = 0;
    virtual bool isSelected(int r, int c) const { (void)r; (void)c; return false; }
    virtual bool isHint(int r, int c) const { (void)r; (void)c; return false; }

    // ---- turn / status ----
    virtual bool isOver() const = 0;
    virtual std::string statusMessage() const = 0;  // final result text once over
    virtual std::string currentPlayerName() const = 0;
    virtual std::string currentPlayerTag() const = 0;  // "X", "Player 2 (even)" ...
    virtual int currentPlayerIndex() const = 0;        // 0 or 1
    virtual bool currentIsHuman() const = 0;
    virtual std::string infoLine() const { return {}; }  // scores / remaining numbers

    // ---- input ----
    // SUS: letters the human picks between (shown as an in-screen toggle). Empty otherwise.
    virtual std::vector<std::string> letterChoices() const { return {}; }
    // Word / Numerical: dialog to show before humanClick (nullopt => no dialog needed).
    virtual std::optional<PromptSpec> promptFor(int r, int c) const = 0;
    virtual ClickResult humanClick(int r, int c, const std::string& choice) = 0;

    // Drives engine.step_ai() for the active computer player.
    virtual bool stepAI() = 0;
};

// Creates the board, both players, and a bgf::GameEngine for the chosen game.
std::unique_ptr<IGameSession> createSession(GameId id,
                                            const std::string& name1, PlayerKind kind1,
                                            const std::string& name2, PlayerKind kind2);

}  // namespace gui
