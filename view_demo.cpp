// ============================================================
//  view_demo.cpp - View self-test / preview entry (Member B only)
//  Deliberately not named main.cpp, so it never clashes with C's main.cpp.
//
//  Build (console backend, zero third-party libs, only A's 4 headers needed):
//      g++ -std=c++11 view_demo.cpp Renderer.cpp -o view_demo
//      ./view_demo
//
//  Once A delivers the .cpp implementations, link them and enable the model:
//      g++ -std=c++11 -DVIEW_DEMO_WITH_MODEL view_demo.cpp Renderer.cpp ^
//          piece.cpp board.cpp game.cpp -o view_demo
//
//  Full demo (Raylib GUI + textures):
//      Add -DRENDERER_USE_RAYLIB and link -lraylib
//      [IMPORTANT] Put the whole assets/ folder next to the exe, otherwise
//      missing textures silently fall back to flat fill (no crash, less pretty).
//      The console backend needs no assets/.
//      assets/win.wav (victory music) and the six assets/sfx/*.wav move
//      sounds also live in assets/; missing audio only means silence.
//      assets/xmas/{snow,ice,hat}.png are optional Christmas skin textures;
//      missing ones simply keep the normal look (no crash).
//      The in-game victory confetti is drawn procedurally by the View, it
//      needs no character sprites or frame extraction.
//      If your raylib lacks the audio module, add -DRENDERER_NO_AUDIO.
//
// ------------------------------------------------------------
//  Controller checklist (what C must do to make the panel real)
//   1) Step count: renderer.render(game, stepCount); without it shows "-"
//   2) Step log: push one English text line per move, then call
//        renderer.setMoveLog(logLines);
//      e.g. "3 R-E8 (1,7)->(1,6) x B-M1"; the View shows the last 6 lines,
//      does not parse them and never changes the Model. English ASCII only:
//      the raylib default font has no CJK glyphs.
//   3) Select / clear: setSelection(x, y, targets) / clearSelection()
//      Pass the coordinates among targets that hold an enemy piece again:
//        renderer.setCaptureTargets(capTargets);
//      Those are drawn as clay-orange double rings, the rest as sage "move" frames.
//   4) RESTART (v9): on a click, test
//        Renderer::hitRestartButton(mx, my)
//      and then RESET THE MODEL YOURSELF (e.g. g = Game(); renderer.clearSelection();
//      renderer.setMoveLog(emptyLog)). The View only reports the hit, it never
//      restarts anything. setMousePos(px, py) enables the button hover highlight.
//   5) setMousePos is recommended for the RESTART hover feedback.
//   6) Christmas shop: the Controller owns points / unlock / equipped state
//      and calls setshopinfo(points, unlocked, equipped) once per frame.
//      The View draws REDEEM / SKIN and reports hits; redemption and saving
//      belong to the Controller. View assets only draw snow / ice / hats.
//   7) SAVE / LOAD / UNDO / AI / RESTART are real View hit zones. The
//      Controller executes them, using saveload::save/load and its undo stack.
//   8) Main menu: call renderMenu(MENU_TITLE / MENU_MODE) instead of render().
//      The View draws the menu and reports button hits; the Controller owns
//      the page flow, PVP/PVE selection and skin selection.
//  Already implemented on the View side (read-only Model, no data writes):
//      TURN=getcurrentside(), STATE=getstate(), STEP=stepCount passed to render(),
//      SELECTED / LAST MOVE / MOVE LOG step status, victory entrance animation +
//      confetti-only celebration (red/blue colour split) + victory music once,
//      lifted selection, interpolated move animation, breathing highlight,
//      two kinds of target hints (move / capture), texture fallback,
//      RESTART button, six move sound effects (STEP / SWIM / RIVER / TRAP /
//      CAPTURE / DEN) classified from the read-only board, pixel throne on
//      the den cell and an ascending coronation sound when entering it,
//      optional Christmas skin via setChristmasSkin() (snow / ice / Santa hats).
//      Old public signatures unchanged; only optional display setters added.
// ------------------------------------------------------------
// ============================================================
#include "Renderer.h"

#include <iostream>
#include <vector>
#include <utility>

int main() {
    // ---------- Test 1: pixel <-> cell (used by Controller.handleClick) ----------
    std::cout << "[TEST] pixel <-> cell\n";
    for (int y = 0; y < Renderer::ROWS; ++y) {
        for (int x = 0; x < Renderer::COLS; ++x) {
            int px, py;
            Renderer::cellToPixel(x, y, px, py);
            int rx, ry;
            if (!Renderer::pixelToCell(px + Renderer::CELL / 2,
                                      py + Renderer::CELL / 2, rx, ry) ||
                rx != x || ry != y) {
                std::cout << "[FAIL] (" << x << "," << y << ") round trip\n";
                return 1;
            }
        }
    }
    int dummyX, dummyY;
    if (Renderer::pixelToCell(0, 0, dummyX, dummyY) ||
        Renderer::pixelToCell(9999, 9999, dummyX, dummyY)) {
        std::cout << "[FAIL] out-of-range should return false\n";
        return 1;
    }
    std::cout << "[ OK ] 7x9 cells + out-of-range guard\n";

    // ---------- Test 2: display setters + RESTART hit zone ----------
    std::vector<std::pair<int, int> > caps;
    caps.push_back(std::make_pair(2, 3));
    std::vector<std::string> log;
    log.push_back("3 R-E8 (1,7)->(1,6) x B-M1");
    Renderer r0;                       // Display setters only, no window
    r0.setMousePos(750, 680);
    r0.setSelection(2, 2, caps);
    r0.setCaptureTargets(caps);
    r0.setMoveLog(log);
    r0.clearSelection();
    if (!Renderer::hitRestartButton(750, 680)) {
        std::cout << "[FAIL] RESTART button should be hittable\n";
        return 1;
    }
    if (Renderer::hitRestartButton(60, 60) ||
        Renderer::hitSaveButton(650, 410) || Renderer::hitLoadButton(650, 480)) {
        std::cout << "[FAIL] board / removed SAVE/LOAD should not be hittable\n";
        return 1;
    }
    std::cout << "[ OK ] selection / log setters; RESTART button hit test\n";
    if (!Renderer::hitMenuStart(500, 590) || !Renderer::hitMenuPvp(500, 550) ||
        !Renderer::hitMenuPve(500, 680) || !Renderer::hitMenuBack(500, 820)) {
        std::cout << "[FAIL] main menu / mode button hit zones\n";
        return 1;
    }
    std::cout << "[ OK ] main menu and mode-select button hit tests\n";

#ifdef VIEW_DEMO_WITH_MODEL
    // ---------- With A's Model: render one real opening frame ----------
    Game g;                       // A's game: board_.init(), RED moves first
    Renderer renderer;
    renderer.init();

    // How the Controller feeds selection to the View (coordinates below are
    // display samples only; real legal moves must come from game.islegalmove)
    std::vector<std::pair<int, int> > targets;
    targets.push_back(std::make_pair(2, 3));
    targets.push_back(std::make_pair(3, 2));
    renderer.setSelection(2, 2, targets);
    renderer.setCaptureTargets(targets);          // Demo: mark these as captures
    std::vector<std::string> modelLog;
    modelLog.push_back("12 R-E8 (1,7)->(1,6)");
    renderer.setMoveLog(modelLog);                // Demo: step status log

    while (!renderer.shouldClose()) {
        renderer.render(g);       // View is read-only, g is never modified
    }
    renderer.clearSelection();
    renderer.shutdown();
    std::cout << "[ OK ] rendered frame from Model (read-only)\n";
#else
    std::cout << "\n[INFO] VIEW_DEMO_WITH_MODEL not defined, View self-test only.\n"
              << "[INFO] Add -DVIEW_DEMO_WITH_MODEL and link A's .cpp for a real frame.\n";
#endif

    return 0;
}
