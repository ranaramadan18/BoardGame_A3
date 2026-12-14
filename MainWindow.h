// MainWindow.h
#pragma once

#include "GameSession.h"

#include <QMainWindow>
#include <QString>

#include <memory>
#include <string>
#include <vector>

class QButtonGroup;
class QComboBox;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    // What the menu collected; kept so "Restart" can recreate the same match.
    struct GameConfig {
        gui::GameId id = gui::GameId::XO;
        std::string name1;
        std::string name2;
        gui::PlayerKind kind1 = gui::PlayerKind::Human;
        gui::PlayerKind kind2 = gui::PlayerKind::Human;
    };

    // ---- page construction ----
    QWidget* createMenuPage();
    QWidget* createGamePage();

    // ---- menu ----
    void onGameSelectionChanged(int index);
    void populateTypeCombo(QComboBox* combo, const gui::GameInfo& info);
    void onStartClicked();

    // ---- game flow ----
    void startGame(const GameConfig& config);
    void backToMenu();
    bool ensureDictionary();
    void invalidatePendingAI();
    void scheduleAI();
    void onCellClicked(int row, int col);
    bool askForInput(const gui::PromptSpec& spec, std::string& choice);

    // ---- rendering (always from IGameSession::cell() == board->get_display_matrix()) ----
    void rebuildBoardContainer();
    void buildBoardButtons();
    void refreshBoard();
    void updateBanner();
    void setHint(const std::string& text);

    // ---- widgets (owned by Qt parent/child hierarchy) ----
    QStackedWidget* stack_ = nullptr;

    // menu page
    QComboBox* gameCombo_ = nullptr;
    QLabel* rulesLabel_ = nullptr;
    QLabel* seat1Label_ = nullptr;
    QLabel* seat2Label_ = nullptr;
    QLineEdit* name1Edit_ = nullptr;
    QLineEdit* name2Edit_ = nullptr;
    QComboBox* type1Combo_ = nullptr;
    QComboBox* type2Combo_ = nullptr;

    // game page
    QLabel* bannerLabel_ = nullptr;
    QLabel* infoLabel_ = nullptr;
    QLabel* hintLabel_ = nullptr;
    QWidget* letterRow_ = nullptr;
    QButtonGroup* letterGroup_ = nullptr;
    QHBoxLayout* centerLayout_ = nullptr;
    QWidget* boardHolder_ = nullptr;
    QGridLayout* boardLayout_ = nullptr;
    std::vector<QPushButton*> buttons_;  // non-owning (children of boardHolder_)

    // ---- game state ----
    std::unique_ptr<gui::IGameSession> session_;
    GameConfig config_;
    unsigned generation_ = 0;  // bumped whenever a game is replaced/abandoned -> stale AI timers do nothing
    bool aiPending_ = false;
};
