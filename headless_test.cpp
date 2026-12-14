// Headless verification of GameSession against the untouched game sources.
#include "GameSession.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
using namespace gui;

static int failures = 0;
#define CHECK(cond, ...) do { if(!(cond)) { ++failures; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while(0)

static std::mt19937 rng(12345);

static int countType(const IGameSession& s, CellType t) {
    int n = 0;
    for (int r = 0; r < s.rows(); ++r) for (int c = 0; c < s.cols(); ++c) if (s.cell(r,c).type == t) ++n;
    return n;
}

// Plays a human click exactly like MainWindow does (prompt -> choice -> humanClick)
static bool humanRandomMove(IGameSession& s) {
    std::vector<std::pair<int,int>> cells;
    for (int r = 0; r < s.rows(); ++r) for (int c = 0; c < s.cols(); ++c)
        if (s.cell(r,c).type != CellType::Hidden) cells.push_back({r,c});
    std::shuffle(cells.begin(), cells.end(), rng);
    for (auto [r,c] : cells) {
        std::string choice;
        if (auto lc = s.letterChoices(); !lc.empty()) choice = lc[rng() % lc.size()];
        if (auto p = s.promptFor(r,c)) {
            if (p->freeText) choice = std::string(1, char('A' + rng() % 26));
            else choice = p->choices[rng() % p->choices.size()];
        }
        auto res = s.humanClick(r,c,choice);
        if (res.accepted && !s.isOver() ) {
            // 4x4 first click only selects: keep clicking until turn passes
            return true;
        }
        if (res.accepted) return true;
    }
    return false;
}

static const char* kindName(PlayerKind k){ return k==PlayerKind::Human?"Human":k==PlayerKind::Random?"Random":"Smart"; }

// Play a full game; players choose by kind. Humans click random legal cells.
static void playFull(GameId id, PlayerKind k1, PlayerKind k2) {
    auto s = createSession(id, "A", k1, "B", k2);
    const auto& gi = gameInfo(id);
    auto t0 = std::chrono::steady_clock::now();
    double maxAi = 0;
    int guard = 0;
    while (!s->isOver() && guard++ < 2000) {
        if (s->currentIsHuman()) {
            // 4x4 humans need select + move: loop until turn changes
            int before = s->currentPlayerIndex();
            int inner = 0;
            while (!s->isOver() && s->currentPlayerIndex()==before && inner++ < 50) {
                if (!humanRandomMove(*s)) break;
            }
            if (!s->isOver() && s->currentPlayerIndex()==before) { CHECK(false, "%s: human couldn't move", gi.title); return; }
        } else {
            auto a = std::chrono::steady_clock::now();
            bool ok = s->stepAI();
            double ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();
            if (ms > maxAi) maxAi = ms;
            if (!ok && !s->isOver()) { CHECK(false, "%s: AI failed without ending game", gi.title); return; }
        }
    }
    double tot = std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    CHECK(s->isOver(), "%s %s vs %s did not finish", gi.title, kindName(k1), kindName(k2));
    std::printf("  %-24s %-6s vs %-6s -> %-34s (max AI move %.0f ms, total %.2fs)\n",
        gi.title, kindName(k1), kindName(k2), s->statusMessage().c_str(), maxAi, tot);
}

int main() {
    std::printf("== shapes ==\n");
    for (const auto& g : allGames()) {
        auto s = createSession(g.id, "A", PlayerKind::Human, "B", PlayerKind::Human);
        std::printf("  %-24s %dx%d hidden=%d empty=%d\n", g.title, s->rows(), s->cols(),
            countType(*s, CellType::Hidden), countType(*s, CellType::Empty));
    }
    {
        auto d = createSession(GameId::Diamond,"A",PlayerKind::Human,"B",PlayerKind::Human);
        CHECK(d->rows()==7 && countType(*d,CellType::Empty)==25, "diamond should be 7x7 with 25 playable");
        auto p = createSession(GameId::Pyramid,"A",PlayerKind::Human,"B",PlayerKind::Human);
        CHECK(p->rows()==3&&p->cols()==5&&countType(*p,CellType::Empty)==9&&countType(*p,CellType::Hidden)==6, "pyramid shape");
        auto f = createSession(GameId::FourByFour,"A",PlayerKind::Human,"B",PlayerKind::Human);
        CHECK(countType(*f,CellType::Mark)==8, "4x4 starts with 8 pieces");
    }

    std::printf("== 4x4 two-click ==\n");
    {
        auto s = createSession(GameId::FourByFour,"A",PlayerKind::Human,"B",PlayerKind::Human);
        // Board: row0 = O X O X ; row3 = X O X O ; X moves first.
        auto r = s->humanClick(0,0,"");            // O piece, not X's
        CHECK(!r.accepted, "selecting opponent piece must be rejected");
        r = s->humanClick(0,1,"");                  // X at (0,1)
        CHECK(r.accepted && s->isSelected(0,1), "select own piece");
        CHECK(s->isHint(1,1) && !s->isHint(0,0), "hint on adjacent empty only");
        r = s->humanClick(3,3,"");                  // not adjacent / occupied
        CHECK(!r.accepted && s->isSelected(0,1), "illegal destination keeps selection");
        r = s->humanClick(1,1,"");                  // slide down
        CHECK(r.accepted && !s->isSelected(0,1), "move executed");
        CHECK(s->cell(0,1).type==CellType::Empty && s->cell(1,1).text=="X", "piece moved");
        CHECK(s->currentPlayerIndex()==1, "turn passed to O");
    }

    std::printf("== Four-in-a-row drop ==\n");
    {
        auto s = createSession(GameId::FourInARow,"A",PlayerKind::Human,"B",PlayerKind::Human);
        s->humanClick(0,3,""); // click top cell of column 3
        CHECK(s->cell(5,3).text=="X", "piece should land in bottom row");
        s->humanClick(2,3,"");
        CHECK(s->cell(4,3).text=="O", "next piece stacks");
        for (int i=0;i<4;++i) s->humanClick(0,3,""); // fill column (6 total)
        auto r = s->humanClick(0,3,"");
        CHECK(!r.accepted, "full column rejected");
    }

    std::printf("== SUS letters ==\n");
    {
        auto s = createSession(GameId::SUS,"A",PlayerKind::Human,"B",PlayerKind::Human);
        CHECK(s->letterChoices().size()==2, "SUS toggle");
        CHECK(!s->humanClick(0,0,"").accepted, "needs letter");
        CHECK(s->humanClick(0,0,"S").accepted, "S ok");
        CHECK(s->humanClick(0,1,"U").accepted && s->humanClick(0,2,"S").accepted, "SUS row");
        CHECK(s->infoLine().find("A: 1")!=std::string::npos, "A scored 1 (A played moves 0 and 2): %s", s->infoLine().c_str());
    }

    std::printf("== Word (dic.txt) ==\n");
    {
        auto s = createSession(GameId::Word,"A",PlayerKind::Human,"B",PlayerKind::Human);
        auto p = s->promptFor(0,0);
        CHECK(p && p->freeText, "word prompt");
        CHECK(!s->humanClick(0,0,"12").accepted, "bad letter rejected");
        s->humanClick(0,0,"a"); s->humanClick(1,0,"z"); s->humanClick(0,1,"n"); s->humanClick(1,1,"z"); s->humanClick(0,2,"t");
        CHECK(s->isOver(), "ANT should end the game");
        std::printf("  word result: %s\n", s->statusMessage().c_str());
    }

    std::printf("== Numerical ==\n");
    {
        auto s = createSession(GameId::Numerical,"A",PlayerKind::Human,"B",PlayerKind::Human);
        auto p = s->promptFor(0,0);
        CHECK(p && p->choices.size()==5 && p->choices[0]=="1", "P1 odd choices");
        CHECK(s->humanClick(1,1,"5").accepted, "5 in center");
        p = s->promptFor(0,0);
        CHECK(p && p->choices.size()==4 && p->choices[0]=="2", "P2 even choices");
        CHECK(!s->promptFor(1,1).has_value(), "no prompt on occupied cell");
        std::printf("  info: %s\n", s->infoLine().c_str());
        s->humanClick(0,0,"2"); s->humanClick(0,1,"3"); s->humanClick(0,2,"8"); // fillers
        s->humanClick(2,1,"7");  // 3+5+7 = 15 vertical col1 -> P1 wins
        CHECK(s->isOver(), "15-sum line ends game: %s", s->statusMessage().c_str());
        std::printf("  numerical result: %s\n", s->statusMessage().c_str());
    }

    std::printf("== Memory hidden display ==\n");
    {
        auto s = createSession(GameId::Memory,"A",PlayerKind::Human,"B",PlayerKind::Human);
        s->humanClick(1,1,""); s->humanClick(0,0,"");
        CHECK(s->cell(1,1).text=="?" && s->cell(0,0).text=="?", "memory shows ?");
    }

    std::printf("== Full games (every game, every available player combo) ==\n");
    for (const auto& g : allGames()) {
        std::vector<PlayerKind> kinds{PlayerKind::Human, PlayerKind::Random};
        if (g.smartLabel) kinds.push_back(PlayerKind::Smart);
        for (auto a : kinds) for (auto b : kinds) {
            if (a==PlayerKind::Human && b==PlayerKind::Human) continue; // covered by random human clicks below
            playFull(g.id, a, b);
        }
        playFull(g.id, PlayerKind::Human, PlayerKind::Human);
    }

    std::printf("\n%s (%d failures)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}
