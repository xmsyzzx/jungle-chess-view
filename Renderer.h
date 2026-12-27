// ============================================================
//  Renderer.h - Member B (View layer): renderer
//  Rule: the View only decides "how it looks". It reads the Model as
//        const& and never modifies Game / Board.
//  Files: Renderer.h (declaration) + Renderer.cpp (implementation)
//
//  v2  Textured build. Terrain and pieces use PNGs from assets/,
//      with procedural water ripples / grass detail / badge shading on top.
//      A missing texture falls back to flat colours; nothing crashes.
//  v3  Brighter soft palette + presentation animations.
//      Selected piece "lifts up"; moves use interpolated glide + parabolic
//      arc, so nothing teleports. Animation state is private to the View,
//      detected from read-only snapshots; the Controller needs no changes.
//  v4  Win celebration: low-saturation confetti only (thin ribbons + small
//      paper bits slowly falling and spinning, no characters, no new deps),
//      plus card shadow / outline, corner stars, thin text rules, concentric
//      halos, soft light dots and twinkling sparkles; plays assets/win.wav,
//      an original cute 8-bit tune, once, through the raylib audio module.
//  v8  Status panel becomes a step-by-step status display: SAVE / LOAD
//      buttons removed, SELECTED / LAST MOVE / MOVE LOG added. All text is
//      fed by the Controller, the View computes no rules and reads no saves.
//      Move targets distinguish "can move" (soft green frame) from
//      "can capture" (clay-orange double ring + threat ring on the victim).
//      Two optional display setters: setCaptureTargets / setMoveLog.
//  v9  Status panel gets a RESTART button (English only, hit test for C),
//      and six move sound effects classified from the read-only board:
//      STEP / SWIM / RIVER / TRAP / CAPTURE / DEN. Portrait is centred in badge.
//      Every user-facing string in the View is English.
//  v12  The den cell shows a pixel throne (assets/throne.png); entering it
//       plays an ascending "deng deng deng deng" coronation sound. Terrain
//       still comes from board.isden, never hardcoded coordinates.
//  v14  Optional Christmas skin: Controller calls setChristmasSkin(true)
//       after a shop redemption. The View only swaps textures (snow / ice /
//       Santa hat) and never stores points or unlock state.
//  v16  Window enlarged to 1000x900; a bottom CHRISTMAS SHOP strip shows
//       POINTS / 3, unlock state and REDEEM + SKIN buttons. setshopinfo()
//       receives Controller-owned shop state; display only.
//  v15  SAVE / LOAD / UNDO / AI buttons restored alongside RESTART (five
//       English buttons in one aligned row group). hit*Button() are real hit
//       tests now; UNDO dims when no snapshot, AI lights up in AI mode.
//  v17  Front-end main menu, drawn entirely by the View (presentation only):
//       big JUNGLE CHESS title card with pixel animal portraits, START GAME,
//       a SKIN picker (NORMAL / CHRISTMAS, locked until redeemed) and QUIT.
//       START opens a mode picker: TWO PLAYERS (hot-seat) or VS COMPUTER.
//       The Controller owns the menu page, mode and skin; the View only draws
//       and reports which menu button was hit. ESC in-game returns to the menu.
//  v18  Menu restyle: warm orange pixel-art look. The original animal head
//       textures sit above the centred JUNGLE CHESS title; every button moves
//       to the bottom of the window. Text is drawn as chunky pixel glyphs
//       (no font dependency) and buttons are hard-edged pixel panels.
// ============================================================
#ifndef RENDERER_H
#define RENDERER_H

// ------------------------------------------------------------
// [Backend switch]
//  - Commented out: pure console ASCII backend, zero third-party deps,
//    compiled directly with g++.
//  - Enable (or compile with -DRENDERER_USE_RAYLIB): Raylib GUI + textures.
// ------------------------------------------------------------
// #define RENDERER_USE_RAYLIB

#include "piece.h"      // From A: rank / side / piece and 8 derived classes
#include "board.h"      // From A: celltype / cell / board
#include "game.h"       // From A: gamestate / game

#include <string>
#include <utility>
#include <vector>

#ifdef RENDERER_USE_RAYLIB
#include "raylib.h"     // Only the graphical backend depends on Raylib
// raylib.h defines RED / BLUE as colour macros and PI as a numeric macro.
// A's Model uses RED / BLUE as enum values of `side`, and the View declares
// its own PI constant, so those three convenience macros must be dropped
// right here; otherwise `s == RED` and `const float PI = ...` fail to compile
// (MSVC C2676 / C2059). The View uses its own C_* palette, never raylib's
// colour macros, so nothing else in this file depends on them.
#undef RED
#undef BLUE
#undef PI
#endif

// ------------------------------------------------------------
// [Audio switch]
//  Graphical backend enables audio by default: assets/win.wav on victory
//  and assets/sfx/*.wav on each move.
//  If your raylib was built without the audio module (SUPPORT_MODULE_RAUDIO),
//  compile with -DRENDERER_NO_AUDIO; no audio code, no compile errors.
// ------------------------------------------------------------
#if defined(RENDERER_USE_RAYLIB) && !defined(RENDERER_NO_AUDIO) && !defined(RENDERER_AUDIO_ON)
#define RENDERER_AUDIO_ON
#endif

// ------------------------------------------------------------
// [Name adapter]
//  The division doc says Piece/Board/Game/Cell, A's v3 headers are all
//  lowercase. Type aliases only - nothing redefined, A's files untouched.
//  If A switches back to CamelCase, just delete these 4 lines.
// ------------------------------------------------------------
using Piece = piece;
using Board = board;
using Game  = game;
using Cell  = cell;

// ============================================================
//  class renderer (lowercase, matching the group's piece/board/game style;
//  the Controller forward-declares `class renderer` and main.cpp uses `renderer view`)
//  Members hold only render resources / temporary presentation state,
//  never game data. Every Model parameter is const& (low coupling).
// ============================================================
class renderer {
public:
    renderer();
    ~renderer();

    // ---- Window / resource lifecycle (Raylib init lives only here) ----
    void init();
    void shutdown();
    bool shouldClose() const;

    // ---- Core functions required by the division doc ----
    void drawBoard(const Board& board);   // 9 rows x 7 cols + river + traps + dens
    void drawPieces(const Board& board);  // living pieces only, red/blue distinct
    void drawSelection(const Board& board, int x, int y);
    void drawSelection(const Board& board, int x, int y,
                       const std::vector<std::pair<int, int> >& legalTargets);
    void drawSelection(const Cell& cell); // Compatibility overload from the PDF
    void drawUI(const Game& game, int stepCount = -1);
    void render(const Game& game, int stepCount = -1);  // Main entry point

    // ---- v17 Main menu (presentation only; Controller owns the flow) ----
    // MenuPage mirrors the Controller's screen enum: 0 = title, 1 = mode picker.
    // renderMenu() takes over BeginDrawing/EndDrawing, so the Controller calls
    // it INSTEAD of render() while a menu page is active (no Model is touched).
    enum MenuPage { MENU_TITLE = 0, MENU_MODE = 1 };
    void renderMenu(int page);
    // Hit tests for every menu button (static rectangles, English labels).
    // Title: START GAME / SKIN NORMAL / SKIN CHRISTMAS / QUIT
    // Mode picker: TWO PLAYERS / VS COMPUTER / BACK
    static bool hitMenuStart(int px, int py);
    static bool hitMenuSkinNormal(int px, int py);
    static bool hitMenuSkinXmas(int px, int py);
    static bool hitMenuQuit(int px, int py);
    static bool hitMenuPvp(int px, int py);
    static bool hitMenuPve(int px, int py);
    static bool hitMenuBack(int px, int py);

    // ---- Read-only tools for the Controller (pure math, no side effects) ----
    static bool pixelToCell(int px, int py, int& x, int& y);
    static void cellToPixel(int x, int y, int& px, int& py);
    // v15: five status-panel buttons, all English, drawn by the View.
    // The View only draws them and reports hits; every action (save / load /
    // restart / undo / AI toggle) belongs to the Controller. Keep these
    // rectangles in sync with GameController::BUTTONS:
    //   SAVE    (620,612, 68,40)   LOAD  (696,612, 68,40)
    //   UNDO    (772,612, 68,40)   AI    (620,660, 68,40)
    //   RESTART (696,660,144,40)
    static bool hitRestartButton(int px, int py);
    static bool hitSaveButton(int px, int py);
    static bool hitLoadButton(int px, int py);
    static bool hitUndoButton(int px, int py);
    static bool hitAiButton(int px, int py);
    // v16: Christmas shop strip at the bottom of the window.
    //   REDEEM (700,740,130,44)   SKIN (846,740,94,44)
    // The View only draws and reports hits; points / unlock / redemption
    // are owned by the Controller (same rule as the five status buttons).
    static bool hitRedeemButton(int px, int py);
    static bool hitSkinButton(int px, int py);

    // ---- Presentation state fed by the Controller (never written to Model) ----
    void setSelection(int x, int y,
                      const std::vector<std::pair<int, int> >& legalTargets);
    void clearSelection();
    void setMousePos(int px, int py);     // Used for RESTART hover feedback
    // [Compat] Controller v3 pushes its own UI state once per frame.
    // Maps onto the View's selection state and two small status flags;
    // the View still computes no rules and never writes to the Model.
    void setctrlinfo(bool hasSel, int x, int y, bool aiMode, bool canUndo);
    // [Optional] Christmas skin: pure presentation switch. The Controller owns
    // points / shop / unlock; the View only swaps terrain and hat textures.
    void setChristmasSkin(bool on);
    // v16: Controller pushes shop state once per frame (display only):
    // points = completed games / accumulated points, unlocked = redeemed,
    // equipped = Christmas skin currently on. Also drives setChristmasSkin.
    void setshopinfo(int points, bool unlocked, bool equipped);

    // [Optional] Capturable targets: coordinates among legalTargets that hold
    // an enemy piece. The View only changes colours, never judges rules.
    // Without it everything is drawn as a soft green "can move" target.
    void setCaptureTargets(const std::vector<std::pair<int, int> >& capTargets);
    // [Optional] Step-by-step status lines: the Controller pushes one line per
    // move (e.g. "3 R-E8 (1,7)->(1,6) x B-M1"), English / ASCII only.
    // The View shows the most recent lines in MOVE LOG, does not parse them.
    void setMoveLog(const std::vector<std::string>& lines);

    // ---- Layout constants (public so C can align its coordinate maths) ----
    static const int COLS = 7;
    static const int ROWS = 9;
    static const int CELL = 72;
    static const int BOARD_X = 60;
    static const int BOARD_Y = 60;
    // v16: taller / wider window - the bottom strip is the Christmas shop.
    static const int WINDOW_W = 1000;
    static const int WINDOW_H = 900;
    static const int SHOP_X = 40;
    static const int SHOP_Y = 724;
    static const int SHOP_W = 920;
    static const int SHOP_H = 150;

private:
    bool inited_;
    bool xmasOn_;                    // Christmas skin switch (Controller owns it)
    int  shopPoints_;                // v16: display copy of Controller points
    bool shopUnlocked_;              // v16: has the skin been redeemed
    bool shopSkinOn_;                // v16: is the skin equipped right now
    bool aiMode_, canUndo_;          // Controller UI flags (setctrlinfo)
    bool hasSelection_;
    int  selX_, selY_;
    int  mouseX_, mouseY_;
    std::vector<std::pair<int, int> > targets_;   // Display-only copy of targets
    std::vector<std::pair<int, int> > capTargets_; // "Can capture" subset (from C)
    std::vector<std::string> moveLog_;            // Step status lines (from C)

#ifdef RENDERER_USE_RAYLIB
    // Textures: 3 terrain + 3 Christmas terrain/hat + 8 portraits + 1 throne
    Texture2D texGrass_, texWater_, texWood_;
    Texture2D texSnow_, texIce_, texHat_;
    Texture2D texThrone_;
    Texture2D texPiece_[8];
    bool grassOK_, waterOK_, woodOK_, throneOK_, pieceOK_[8];
    bool snowOK_, iceOK_, hatOK_;

    void loadTextures();
    void unloadTextures();
    void drawTerrainCell(const Board& board, int x, int y);  // One terrain cell
    void drawPieceBadge(int cx, int cy, ::rank r, side s, float scale = 1.0f);
    void drawFallbackTerrain(int px, int py, int kind);       // Missing texture fallback
    void drawStatusButtons();                                // Status-panel buttons
    void drawShopBar();                                      // Bottom Christmas shop strip
    void drawMenuPage(int page);                             // v17 title / mode picker
    void drawMenuPortrait(int cx, int cy, ::rank r, side s, int size);
    void menuTitle();
    // ---- Pure presentation animation (private cache, never touches Model) ----
    struct PieceSnap { int x, y; ::rank r; side s; };
    struct MoveAnim  { int fx, fy, tx, ty; ::rank r; side s; double t0; };
    std::vector<PieceSnap> prevSnap_;   // Read-only snapshot of previous frame
    std::vector<MoveAnim>  anims_;      // Move animations in flight
    bool snapReady_;
    double overT0_;                     // Time the game entered a final state
    bool   wasOver_;

    void collectSnapshot(const Board& board, std::vector<PieceSnap>& out);
    void detectMoves(const Board& board, const std::vector<PieceSnap>& cur);
    void drawAnimations();
    void drawWinOverlay(const Game& game);   // Victory entrance animation
    void drawConfetti(float t, float appear);  // Confetti only, procedural
    bool isAnimatingTo(int x, int y) const;
    float liftOffset() const;          // Selected lift-offset (breathing)

#ifdef RENDERER_AUDIO_ON
    Sound winSfx_;                      // Victory music
    Sound moveSfx_[6];                  // STEP / SWIM / RIVER / TRAP / CAPTURE / DEN
    bool  audioOK_, sfxOK_, moveSfxOK_[6];
    void  playMoveSfx(int idx);          // Play one short move sound
    int   classifyMove(const Board& board, const MoveAnim& an, bool captured);
#endif
#else
    std::vector<std::vector<std::string> > consoleGrid_;
    std::vector<std::string> consoleUI_;
    int consoleFrames_;
    void ensureConsoleGrid();
#endif

    static std::string pieceLabel(::rank r);   // English letter for the animal
    static std::string rankNumber(::rank r);   // Strength number 1..8
};

// Backwards-compatible CamelCase alias for older docs / callers.
using Renderer = renderer;

#endif  // RENDERER_H
