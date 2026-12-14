// MainWindow.cpp
#include "MainWindow.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStringList>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int kAiDelayMs = 250;

// ---------------------------------------------------------------------------
// Dark "slate + indigo" theme. Cell colours are driven by dynamic properties:
//   cell = empty | X | O | S | U | hidden | odd | even | letter
//   sel  = 1  -> currently selected piece (4x4)
//   hint = 1  -> legal destination (4x4)
//   placeholder = 1 -> non-playable cell (Diamond / Pyramid corners)
// ---------------------------------------------------------------------------
const char* const kStyleSheet = R"QSS(
QWidget { color: #e2e8f0; font-size: 14px; }
QMainWindow, QDialog, QMessageBox { background: #0f172a; }
QWidget#page { background: #0f172a; }

QLabel#title    { font-size: 36px; font-weight: 800; color: #f8fafc; }
QLabel#subtitle { color: #94a3b8; font-size: 14px; }
QFrame#card     { background: #1e293b; border: 1px solid #334155; border-radius: 16px; }
QLabel#fieldLabel { color: #94a3b8; font-weight: 600; }
QLabel#rules {
    color: #cbd5e1; background: #0f172a; border: 1px solid #334155;
    border-radius: 10px; padding: 10px;
}

QLineEdit, QComboBox {
    background: #0f172a; border: 1px solid #334155; border-radius: 10px;
    padding: 8px 10px; min-height: 22px; selection-background-color: #6366f1;
}
QLineEdit:focus, QComboBox:focus { border: 1px solid #818cf8; }
QComboBox::drop-down { border: none; width: 28px; }
QComboBox QAbstractItemView {
    background: #1e293b; border: 1px solid #334155; outline: 0;
    selection-background-color: #6366f1; selection-color: #ffffff;
}

QPushButton {
    background: #334155; border: none; border-radius: 10px;
    padding: 10px 18px; font-weight: 600;
}
QPushButton:hover   { background: #475569; }
QPushButton:pressed { background: #1e293b; }
QPushButton#primary { background: #6366f1; color: #ffffff; font-size: 16px; padding: 13px 24px; }
QPushButton#primary:hover { background: #818cf8; }

QLabel#banner {
    font-size: 20px; font-weight: 700; padding: 12px 16px;
    background: #1e293b; border: 2px solid #334155; border-radius: 12px;
}
QLabel#banner[state="turn"] { border-color: #6366f1; }
QLabel#banner[state="ai"]   { border-color: #f59e0b; color: #fcd34d; }
QLabel#banner[state="over"] { border-color: #22c55e; color: #86efac; }
QLabel#info { color: #cbd5e1; font-size: 14px; font-weight: 600; }
QLabel#hint { color: #fbbf24; font-size: 13px; }

QPushButton#letterBtn { min-width: 56px; font-size: 22px; font-weight: 800; padding: 6px 18px; }
QPushButton#letterBtn:checked { background: #6366f1; color: #ffffff; }

QWidget#boardHolder { background: transparent; }
QPushButton#cell {
    background: #1e293b; border: 2px solid #334155; border-radius: 14px;
    padding: 0px; font-weight: 800; color: #e2e8f0;
}
QPushButton#cell:hover { background: #273449; border-color: #818cf8; }
QPushButton#cell[cell="X"]      { color: #f87171; }
QPushButton#cell[cell="O"]      { color: #60a5fa; }
QPushButton#cell[cell="S"]      { color: #34d399; }
QPushButton#cell[cell="U"]      { color: #fbbf24; }
QPushButton#cell[cell="odd"]    { color: #f472b6; }
QPushButton#cell[cell="even"]   { color: #22d3ee; }
QPushButton#cell[cell="hidden"] { color: #c084fc; background: #2a2145; }
QPushButton#cell[cell="letter"] { color: #f1f5f9; }
QPushButton#cell[hint="1"] { border: 2px dashed #34d399; background: #14302a; }
QPushButton#cell[sel="1"]  { border: 3px solid #fbbf24; background: #3b3320; }
QPushButton#cell[placeholder="1"] { background: transparent; border: none; }
)QSS";

int cellPixelSize(int maxDim) {
    if (maxDim <= 3) return 112;
    if (maxDim == 4) return 100;
    if (maxDim == 5) return 88;
    return 66;  // 6x7 (Four-in-a-Row) and 7x7 (Diamond)
}

QString cellKind(const std::string& text) {
    if (text == "X") return QStringLiteral("X");
    if (text == "O") return QStringLiteral("O");
    if (text == "S") return QStringLiteral("S");
    if (text == "U") return QStringLiteral("U");
    if (text == "?") return QStringLiteral("hidden");
    if (!text.empty() && std::all_of(text.begin(), text.end(),
                                     [](char ch) { return ch >= '0' && ch <= '9'; })) {
        return (std::stoi(text) % 2 != 0) ? QStringLiteral("odd") : QStringLiteral("even");
    }
    return QStringLiteral("letter");
}

void repolish(QWidget* w) {
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

// Sets a dynamic property and re-applies the stylesheet only when the value really changed.
void setStyleProp(QWidget* w, const char* name, const QString& value) {
    if (w->property(name).toString() == value) return;
    w->setProperty(name, value);
    repolish(w);
}

}  // namespace

// ===========================================================================
// Construction
// ===========================================================================
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Board Game Suite"));
    setMinimumSize(640, 720);
    resize(800, 900);

    stack_ = new QStackedWidget(this);
    setCentralWidget(stack_);
    stack_->addWidget(createMenuPage());  // page 0: main menu
    stack_->addWidget(createGamePage());  // page 1: game screen
    stack_->setCurrentIndex(0);

    setStyleSheet(QString::fromUtf8(kStyleSheet));  // cascades to child dialogs too
    onGameSelectionChanged(gameCombo_->currentIndex());
}

MainWindow::~MainWindow() = default;  // widgets: Qt parent-child; session_: unique_ptr

QWidget* MainWindow::createMenuPage() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("page"));
    auto* outer = new QVBoxLayout(page);
    outer->setContentsMargins(32, 32, 32, 32);
    outer->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("Board Game Suite"));
    title->setObjectName(QStringLiteral("title"));
    title->setAlignment(Qt::AlignCenter);
    auto* subtitle = new QLabel(QStringLiteral("12 classic and twisted tic-tac-toe style games"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);

    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("card"));
    card->setFixedWidth(560);
    auto* grid = new QGridLayout(card);
    grid->setContentsMargins(24, 24, 24, 24);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(14);
    grid->setColumnStretch(1, 1);

    auto makeFieldLabel = [](const QString& text) {
        auto* l = new QLabel(text);
        l->setObjectName(QStringLiteral("fieldLabel"));
        l->setMinimumWidth(120);
        return l;
    };

    // Game selector (all 12 games)
    gameCombo_ = new QComboBox;
    for (const auto& g : gui::allGames())
        gameCombo_->addItem(QString::fromUtf8(g.title), static_cast<int>(g.id));

    rulesLabel_ = new QLabel;
    rulesLabel_->setObjectName(QStringLiteral("rules"));
    rulesLabel_->setWordWrap(true);
    rulesLabel_->setMinimumHeight(96);
    rulesLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    seat1Label_ = makeFieldLabel(QStringLiteral("Player 1"));
    seat2Label_ = makeFieldLabel(QStringLiteral("Player 2"));

    name1Edit_ = new QLineEdit(QStringLiteral("Player 1"));
    name2Edit_ = new QLineEdit(QStringLiteral("Player 2"));
    name1Edit_->setPlaceholderText(QStringLiteral("Name"));
    name2Edit_->setPlaceholderText(QStringLiteral("Name"));
    name1Edit_->setMaxLength(24);
    name2Edit_->setMaxLength(24);

    type1Combo_ = new QComboBox;
    type2Combo_ = new QComboBox;

    auto* startBtn = new QPushButton(QStringLiteral("Start Game"));
    startBtn->setObjectName(QStringLiteral("primary"));
    startBtn->setCursor(Qt::PointingHandCursor);

    grid->addWidget(makeFieldLabel(QStringLiteral("Game")), 0, 0);
    grid->addWidget(gameCombo_, 0, 1, 1, 2);
    grid->addWidget(rulesLabel_, 1, 0, 1, 3);
    grid->addWidget(seat1Label_, 2, 0);
    grid->addWidget(name1Edit_, 2, 1);
    grid->addWidget(type1Combo_, 2, 2);
    grid->addWidget(seat2Label_, 3, 0);
    grid->addWidget(name2Edit_, 3, 1);
    grid->addWidget(type2Combo_, 3, 2);
    grid->addWidget(startBtn, 4, 0, 1, 3);

    outer->addStretch(1);
    outer->addWidget(title);
    outer->addWidget(subtitle);
    outer->addSpacing(8);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(gameCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int index) { onGameSelectionChanged(index); });
    connect(startBtn, &QPushButton::clicked, this, [this]() { onStartClicked(); });
    connect(name1Edit_, &QLineEdit::returnPressed, this, [this]() { onStartClicked(); });
    connect(name2Edit_, &QLineEdit::returnPressed, this, [this]() { onStartClicked(); });
    return page;
}

QWidget* MainWindow::createGamePage() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("page"));
    auto* outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 24, 28, 24);
    outer->setSpacing(12);

    bannerLabel_ = new QLabel;
    bannerLabel_->setObjectName(QStringLiteral("banner"));
    bannerLabel_->setAlignment(Qt::AlignCenter);
    bannerLabel_->setTextFormat(Qt::PlainText);  // player names are user input
    bannerLabel_->setWordWrap(true);
    bannerLabel_->setMinimumHeight(60);

    infoLabel_ = new QLabel;
    infoLabel_->setObjectName(QStringLiteral("info"));
    infoLabel_->setAlignment(Qt::AlignCenter);
    infoLabel_->setTextFormat(Qt::PlainText);
    infoLabel_->setMinimumHeight(22);

    hintLabel_ = new QLabel;
    hintLabel_->setObjectName(QStringLiteral("hint"));
    hintLabel_->setAlignment(Qt::AlignCenter);
    hintLabel_->setTextFormat(Qt::PlainText);
    hintLabel_->setWordWrap(true);
    hintLabel_->setMinimumHeight(22);

    // SUS: in-screen S / U toggle (hidden for every other game)
    letterRow_ = new QWidget;
    auto* letterLayout = new QHBoxLayout(letterRow_);
    letterLayout->setContentsMargins(0, 0, 0, 0);
    letterLayout->setSpacing(10);
    auto* letterCaption = new QLabel(QStringLiteral("Place letter:"));
    letterCaption->setObjectName(QStringLiteral("fieldLabel"));
    letterGroup_ = new QButtonGroup(this);  // exclusive by default
    letterLayout->addStretch(1);
    letterLayout->addWidget(letterCaption);
    for (const char* letter : { "S", "U" }) {
        auto* b = new QPushButton(QString::fromUtf8(letter));
        b->setObjectName(QStringLiteral("letterBtn"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        letterGroup_->addButton(b);
        letterLayout->addWidget(b);
    }
    letterLayout->addStretch(1);
    letterRow_->setVisible(false);

    // Board area: [stretch] [boardHolder_] [stretch] keeps the grid centred.
    auto* centerWidget = new QWidget;
    centerLayout_ = new QHBoxLayout(centerWidget);
    centerLayout_->setContentsMargins(0, 0, 0, 0);
    centerLayout_->addStretch(1);
    centerLayout_->addStretch(1);

    auto* restartBtn = new QPushButton(QStringLiteral("Restart"));
    auto* menuBtn = new QPushButton(QStringLiteral("Back to Menu"));
    restartBtn->setCursor(Qt::PointingHandCursor);
    menuBtn->setCursor(Qt::PointingHandCursor);
    auto* buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(12);
    buttonRow->addStretch(1);
    buttonRow->addWidget(restartBtn);
    buttonRow->addWidget(menuBtn);
    buttonRow->addStretch(1);

    outer->addWidget(bannerLabel_);
    outer->addWidget(infoLabel_);
    outer->addWidget(letterRow_);
    outer->addWidget(hintLabel_);
    outer->addWidget(centerWidget, 1);
    outer->addLayout(buttonRow);

    connect(restartBtn, &QPushButton::clicked, this, [this]() {
        if (session_) startGame(config_);
    });
    connect(menuBtn, &QPushButton::clicked, this, [this]() { backToMenu(); });
    return page;
}

// ===========================================================================
// Menu
// ===========================================================================
void MainWindow::onGameSelectionChanged(int index) {
    if (index < 0) return;
    const auto id = static_cast<gui::GameId>(gameCombo_->itemData(index).toInt());
    const gui::GameInfo& info = gui::gameInfo(id);

    rulesLabel_->setText(QString::fromUtf8(info.rules));
    seat1Label_->setText(QString::fromUtf8(info.seat1));
    seat2Label_->setText(QString::fromUtf8(info.seat2));
    populateTypeCombo(type1Combo_, info);
    populateTypeCombo(type2Combo_, info);
}

void MainWindow::populateTypeCombo(QComboBox* combo, const gui::GameInfo& info) {
    const int previous = combo->count() > 0 ? combo->currentData().toInt()
                                            : static_cast<int>(gui::PlayerKind::Human);
    combo->clear();
    combo->addItem(QStringLiteral("Human"), static_cast<int>(gui::PlayerKind::Human));
    combo->addItem(QStringLiteral("Random Computer"), static_cast<int>(gui::PlayerKind::Random));
    if (info.smartLabel)  // only games that ship a Smart AI class offer it
        combo->addItem(QString::fromUtf8(info.smartLabel), static_cast<int>(gui::PlayerKind::Smart));

    const int restore = combo->findData(previous);
    combo->setCurrentIndex(restore >= 0 ? restore : 0);
}

void MainWindow::onStartClicked() {
    GameConfig cfg;
    cfg.id = static_cast<gui::GameId>(gameCombo_->currentData().toInt());

    const QString n1 = name1Edit_->text().trimmed();
    const QString n2 = name2Edit_->text().trimmed();
    cfg.name1 = (n1.isEmpty() ? QStringLiteral("Player 1") : n1).toStdString();
    cfg.name2 = (n2.isEmpty() ? QStringLiteral("Player 2") : n2).toStdString();
    cfg.kind1 = static_cast<gui::PlayerKind>(type1Combo_->currentData().toInt());
    cfg.kind2 = static_cast<gui::PlayerKind>(type2Combo_->currentData().toInt());
    startGame(cfg);
}

// WordBoard loads "dic.txt" relative to the current working directory, so make sure that
// directory contains it (looks in the CWD, next to the executable, up its parents, then
// in the original repo folder the build was configured with).
bool MainWindow::ensureDictionary() {
    const QString fileName = QStringLiteral("dic.txt");

    QStringList dirs;
    dirs << QDir::currentPath();
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        dirs << dir.absolutePath();
        if (!dir.cdUp()) break;
    }
#ifdef BGF_SOURCE_DIR
    dirs << QString::fromUtf8(BGF_SOURCE_DIR);
#endif

    for (const QString& candidate : dirs) {
        if (!QFileInfo::exists(QDir(candidate).filePath(fileName))) continue;
        if (candidate == QDir::currentPath() || QDir::setCurrent(candidate)) return true;
    }

    QMessageBox::critical(
        this, QStringLiteral("dic.txt not found"),
        QStringLiteral("Word Tic-Tac-Toe needs the dictionary file \"dic.txt\".\n\n"
                       "Copy it next to the executable (or into the working directory) and try again."));
    return false;
}

// ===========================================================================
// Game flow
// ===========================================================================
void MainWindow::invalidatePendingAI() {
    ++generation_;      // any queued QTimer lambda from the old game becomes a no-op
    aiPending_ = false;
}

void MainWindow::startGame(const GameConfig& config) {
    if (config.id == gui::GameId::Word && !ensureDictionary()) return;

    invalidatePendingAI();
    config_ = config;
    session_ = gui::createSession(config.id, config.name1, config.kind1, config.name2, config.kind2);
    if (!session_) return;

    // SUS letter toggle
    const bool needsLetters = !session_->letterChoices().empty();
    letterRow_->setVisible(needsLetters);
    if (needsLetters && letterGroup_->buttons().size() > 0) {
        for (QAbstractButton* b : letterGroup_->buttons()) b->setChecked(b->text() == QLatin1String("S"));
    }

    rebuildBoardContainer();
    buildBoardButtons();
    refreshBoard();
    updateBanner();
    setHint(std::string());
    stack_->setCurrentIndex(1);

    scheduleAI();  // e.g. computer plays first
}

void MainWindow::backToMenu() {
    invalidatePendingAI();
    session_.reset();
    buttons_.clear();
    if (boardHolder_) {
        centerLayout_->removeWidget(boardHolder_);
        boardHolder_->hide();
        boardHolder_->deleteLater();
        boardHolder_ = nullptr;
        boardLayout_ = nullptr;
    }
    stack_->setCurrentIndex(0);
}

// Drives bgf::GameEngine::step_ai() through a short single-shot timer so the UI can repaint.
void MainWindow::scheduleAI() {
    if (!session_ || session_->isOver() || session_->currentIsHuman() || aiPending_) return;

    aiPending_ = true;
    const unsigned generation = generation_;
    QTimer::singleShot(kAiDelayMs, this, [this, generation]() {
        if (generation != generation_ || !session_) return;  // game restarted / abandoned meanwhile
        aiPending_ = false;
        session_->stepAI();
        refreshBoard();
        updateBanner();
        scheduleAI();  // next turn may be another computer player
    });
}

void MainWindow::onCellClicked(int row, int col) {
    if (!session_ || session_->isOver() || !session_->currentIsHuman()) return;

    std::string choice;
    if (!session_->letterChoices().empty()) {  // SUS: letter from the toggle
        const QAbstractButton* checked = letterGroup_->checkedButton();
        choice = checked ? checked->text().toStdString() : std::string("S");
    }

    if (const auto prompt = session_->promptFor(row, col)) {  // Word letter / Numerical number
        if (!askForInput(*prompt, choice)) return;             // dialog cancelled
    }

    const gui::ClickResult result = session_->humanClick(row, col, choice);
    refreshBoard();
    updateBanner();
    setHint(result.message);
    if (result.accepted) scheduleAI();
}

bool MainWindow::askForInput(const gui::PromptSpec& spec, std::string& choice) {
    const QString title = QString::fromStdString(spec.title);
    const QString label = QString::fromStdString(spec.label);
    bool ok = false;

    if (spec.freeText) {
        const QString text =
            QInputDialog::getText(this, title, label, QLineEdit::Normal, QString(), &ok);
        if (!ok) return false;
        choice = text.trimmed().toStdString();  // the session validates "one letter A-Z"
        return true;
    }

    QStringList items;
    for (const std::string& s : spec.choices) items << QString::fromStdString(s);
    const QString picked = QInputDialog::getItem(this, title, label, items, 0, false, &ok);
    if (!ok || picked.isEmpty()) return false;
    choice = picked.toStdString();
    return true;
}

// ===========================================================================
// Rendering
// ===========================================================================
void MainWindow::rebuildBoardContainer() {
    buttons_.clear();
    if (boardHolder_) {
        centerLayout_->removeWidget(boardHolder_);
        boardHolder_->hide();
        boardHolder_->deleteLater();  // buttons go with it (parent-child ownership)
    }
    boardHolder_ = new QWidget;
    boardHolder_->setObjectName(QStringLiteral("boardHolder"));
    boardLayout_ = new QGridLayout(boardHolder_);
    boardLayout_->setContentsMargins(0, 0, 0, 0);
    boardLayout_->setSpacing(8);
    centerLayout_->insertWidget(1, boardHolder_, 0, Qt::AlignCenter);  // between the two stretches
}

void MainWindow::buildBoardButtons() {
    const int rows = session_->rows();
    const int cols = session_->cols();
    const int px = cellPixelSize(std::max(rows, cols));

    buttons_.reserve(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto* b = new QPushButton(boardHolder_);
            b->setObjectName(QStringLiteral("cell"));
            b->setFixedSize(px, px);
            b->setFocusPolicy(Qt::NoFocus);

            QFont f = b->font();
            f.setPixelSize(static_cast<int>(px * 0.48));
            f.setBold(true);
            b->setFont(f);

            if (session_->cell(r, c).type == gui::CellType::Hidden) {
                // Corner cells of the Diamond / Pyramid: invisible, disabled, but keep their grid slot.
                b->setProperty("placeholder", QStringLiteral("1"));
                b->setEnabled(false);
                QSizePolicy policy = b->sizePolicy();
                policy.setRetainSizeWhenHidden(true);
                b->setSizePolicy(policy);
                b->hide();
            } else {
                connect(b, &QPushButton::clicked, this, [this, r, c]() { onCellClicked(r, c); });
            }

            boardLayout_->addWidget(b, r, c);
            buttons_.push_back(b);
        }
    }
}

void MainWindow::refreshBoard() {
    if (!session_) return;
    const int rows = session_->rows();
    const int cols = session_->cols();
    if (buttons_.size() != static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols)) return;

    const bool canInteract = !session_->isOver() && session_->currentIsHuman();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            QPushButton* b = buttons_[static_cast<std::size_t>(r) * static_cast<std::size_t>(cols) +
                                      static_cast<std::size_t>(c)];
            const gui::CellView cell = session_->cell(r, c);
            if (cell.type == gui::CellType::Hidden) continue;  // static shape, never shown

            b->setText(QString::fromStdString(cell.text));
            setStyleProp(b, "cell", cell.type == gui::CellType::Empty ? QStringLiteral("empty")
                                                                      : cellKind(cell.text));
            setStyleProp(b, "sel", session_->isSelected(r, c) ? QStringLiteral("1") : QStringLiteral("0"));
            setStyleProp(b, "hint", session_->isHint(r, c) ? QStringLiteral("1") : QStringLiteral("0"));
            b->setCursor(canInteract ? Qt::PointingHandCursor : Qt::ArrowCursor);
        }
    }
}

void MainWindow::updateBanner() {
    if (!session_) return;

    QString text;
    QString state;
    if (session_->isOver()) {
        text = QString::fromStdString(session_->statusMessage());
        state = QStringLiteral("over");
    } else {
        const QString who = QStringLiteral("%1 (%2)")
                                .arg(QString::fromStdString(session_->currentPlayerName()),
                                     QString::fromStdString(session_->currentPlayerTag()));
        if (session_->currentIsHuman()) {
            text = who + QStringLiteral(" - your turn");
            state = QStringLiteral("turn");
        } else {
            text = who + QStringLiteral(" is thinking...");
            state = QStringLiteral("ai");
        }
    }
    bannerLabel_->setText(text);
    setStyleProp(bannerLabel_, "state", state);
    infoLabel_->setText(QString::fromStdString(session_->infoLine()));
}

void MainWindow::setHint(const std::string& text) {
    hintLabel_->setText(QString::fromStdString(text));
}
