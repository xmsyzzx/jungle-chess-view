// ============================================================
//  Renderer.cpp - Member B (View layer) implementation
//                (textured build / bright soft palette)
//
//  MVC checklist (safe to quote in a presentation):
//   1. Every Model parameter is const&; no setpos/setalive/movepiece here
//   2. No new / delete on pieces; the Model owns their lifetime
//   3. River / trap / den come from board.iswater/istrap/isden, never hardcoded
//   4. Red vs blue comes from piece->getside(), no magic numbers
//   5. Window, texture and audio init live only in renderer::init()
//
//  Visual tone: bright, low-saturation neutrals (cream / mist blue / clay /
//               sage green), rounded cards, white-rimmed badges, soft gold
//               selection frame. Move highlights: soft green = can move,
//               clay-orange double ring = can capture.
//
//  Texture assets (assets/ next to the exe; missing files fall back to flat fill):
//    assets/grass.png  assets/water.png  assets/wood.png   512x512 tileable
//    assets/pieces/{mouse,cat,dog,wolf,leopard,tiger,lion,elephant}.png
//                                                         384x384 RGBA
//    assets/win.wav       Original cute 8-bit victory tune (44100Hz/16bit/mono)
//    assets/throne.png    Pixel throne drawn on the den cells (144x144 RGBA)
//    assets/sfx/{step,swim,river,trap,capture,den}.wav
//                         Six move sounds classified from the read-only board;
//                         all stdlib-synthesised, no external material.
// ============================================================
#include "Renderer.h"

#include <iostream>
#include <string>
#include <vector>

#ifdef RENDERER_USE_RAYLIB
#include <cmath>
#endif

namespace {

// ---------------- Layout constants ----------------
const int PANEL_X     = 600;
const int PANEL_W     = 320;   // v16: wider status panel (600..920 in a 1000px window)
// v15: five English status buttons below MOVE LOG (SAVE / LOAD / RESTART /
// UNDO / AI). Coordinates MUST match GameController::BUTTONS.
const int LOG_X       = PANEL_X + 20;
const int LOG_TOP     = 514;          // v19: compact status grid frees skill cards above
const int LOG_LINE_H  = 17;
const int LOG_MAX     = 5;
// StatusButton is declared in Renderer.h because menu-button declarations use it.
enum StatusBtnId { SB_SAVE = 0, SB_LOAD, SB_RESTART, SB_UNDO, SB_AI };
const StatusButton STATUS_BTNS[5] = {
    { 620, 612,  68, 40, "SAVE"    }, // SAVE / LOAD / UNDO on the upper row
    { 696, 612,  68, 40, "LOAD"    },
    { 696, 660, 144, 40, "RESTART" }, // wide RESTART + AI on the lower row
    { 772, 612,  68, 40, "UNDO"    },
    { 620, 660,  68, 40, "AI"      }
};
bool inButton(const StatusButton& b, int px, int py) {
    return px >= b.x && px < b.x + b.w && py >= b.y && py < b.y + b.h;
}

// v16: bottom Christmas shop strip (display only, Controller owns the logic)
const int SHOP_COST = 3;      // games / points needed to redeem the skin
const StatusButton SHOP_REDEEM = { 700, 740, 130, 44, "REDEEM" };
const StatusButton SHOP_SKIN   = { 846, 740,  94, 44, "SKIN"   };
// v22: in-card skill buttons; logical bounds must match Renderer::hit*Button.
// Two buttons share the row between "SKILLS LEFT" (y~214) and the R/B divider
// (y=251), so they never overlap existing content.
const StatusButton SHIELD_BTN  = { 628, 226, 128, 24, "SHIELD" };  // VS COMPUTER: human (RED)
const StatusButton POWER_BTN   = { 764, 226, 128, 24, "POWER"  };
// TWO PLAYERS: both RED and BLUE have their own SHIELD / POWER buttons.
const StatusButton RED_SHIELD_BTN   = { 656, 230, 112, 24, "SHIELD" };
const StatusButton RED_POWER_BTN    = { 774, 230, 112, 24, "POWER"  };
const StatusButton BLUE_SHIELD_BTN  = { 656, 258, 112, 24, "SHIELD" };
const StatusButton BLUE_POWER_BTN   = { 774, 258, 112, 24, "POWER"  };

// v17: main-menu layout (1000x900 window). Everything is centred on x=500.
// Title card 400..600 wide, big type, soft shadows, same palette as the board.
// v18: warm orange pixel-art menu. All buttons live at the bottom of the
// window; the title sits centre-upper with full-body animals on a shelf above.
const StatusButton MENU_START = { 330, 560, 340, 62, "START GAME"     };
const StatusButton MENU_SKIN_N = { 330, 690, 162, 52, "NORMAL"        };
const StatusButton MENU_SKIN_X = { 508, 690, 162, 52, "CHRISTMAS"     };
const StatusButton MENU_QUIT  = { 330, 800, 340, 46, "QUIT"           };
const StatusButton MENU_PVP   = { 300, 520, 400, 88, "TWO PLAYERS"    };
const StatusButton MENU_PVE   = { 300, 636, 400, 88, "VS COMPUTER"    };
const StatusButton MENU_CLASSIC = { 300, 520, 400, 88, "CLASSIC" };
const StatusButton MENU_SKILLS  = { 300, 636, 400, 88, "SKILLS" };
const StatusButton MENU_BACK  = { 330, 792, 340, 50, "BACK"           };
const StatusButton MODE_BACK  = { 330, 792, 340, 50, "BACK"           };
const StatusButton PAUSE_RESUME= { 330, 274, 340, 64, "RESUME" };
const StatusButton GAME_MENU  = { 824, 72, 78, 36, "MENU" };
const StatusButton PAUSE_HOME  = { 330, 590, 340, 58, "MAIN MENU" };
const StatusButton VOL_DOWN    = { 310, 410,  64, 64, "-" };
const StatusButton VOL_UP      = { 626, 410,  64, 64, "+" };
const StatusButton MUSIC_MUTE  = { 330, 502, 340, 54, "MUTE MUSIC" };
const StatusButton MUSIC_UNMUTE= { 330, 502, 340, 54, "UNMUTE MUSIC" };
const int TEX_SIZE    = 512;   // Terrain texture size
const int PIECE_TEX   = 384;   // Portrait texture size (96 grids x 4px)
const int CONFETTI_N  = 36;          // Ribbons / paper bits (see make_confetti.py)
const int CARD_W      = 380;         // Victory card / confetti strip width
const int CARD_H      = 210;         // Victory card / confetti strip height
const int CONSOLE_CELL_W = 7;

const char* ASSET_GRASS = "assets/grass.png";
const char* ASSET_WATER = "assets/water.png";
const char* ASSET_WOOD  = "assets/wood.png";
const char* ASSET_PIECE_DIR = "assets/pieces/";
const char* ASSET_THRONE = "assets/throne.png";
const char* ASSET_XMAS_SNOW = "assets/xmas/snow.png";
const char* ASSET_XMAS_ICE  = "assets/xmas/ice.png";
const char* ASSET_XMAS_HAT  = "assets/xmas/hat.png";
// Christmas main-menu decorations (same original assets used by the HTML prototype)
const char* ASSET_XMAS_DEC[6] = {
    "assets/xmas/wreath.png",       // 0 top-centre wreath
    "assets/xmas/bells.png",        // 1 golden bells
    "assets/xmas/lights.png",       // 2 string lights
    "assets/xmas/candy_cane.png",   // 3 candy cane
    "assets/xmas/gift.png",         // 4 red gift box (right side only)
    "assets/xmas/garland_left.png"  // 5 pine sprig
};
// Order must match enum rank { MOUSE,CAT,DOG,WOLF,LEOPARD,TIGER,LION,ELEPHANT }
const char* PIECE_FILES[8] = {
    "mouse.png", "cat.png", "dog.png", "wolf.png",
    "leopard.png", "tiger.png", "lion.png", "elephant.png"
};
#ifdef RENDERER_AUDIO_ON
const char* ASSET_WIN_SFX = "assets/win.wav";
// SFX indices: STEP / SWIM / RIVER / TRAP / CAPTURE / DEN
const int SFX_STEP = 0, SFX_SWIM = 1, SFX_RIVER = 2, SFX_TRAP = 3,
          SFX_CAPTURE = 4, SFX_DEN = 5;
const int SFX_SNOW = 6, SFX_ICE = 7;
const int SFX_COUNT = 8;
const char* MOVE_SFX_FILES[SFX_COUNT] = {
    "assets/sfx/step.wav", "assets/sfx/swim.wav", "assets/sfx/river.wav",
    "assets/sfx/trap.wav", "assets/sfx/capture.wav", "assets/sfx/den.wav",
    "assets/audio/snow_step.wav", "assets/audio/ice_glide.wav"
};
#endif

#ifdef RENDERER_HAS_SKILLS
// Exact display mapping of A's public windstate. No rule decisions are made here.
const char* windLabel(winddir d) {
    switch (d) {
        case WIND_NORTH: return "NORTH ^";
        case WIND_SOUTH: return "SOUTH v";
        case WIND_WEST:  return "WEST <";
        case WIND_EAST:  return "EAST >";
        default:         return "CALM =";
    }
}
const char* windSideLabel(windside s) {
    if (s == WS_RED)  return "RED";
    if (s == WS_BLUE) return "BLUE";
    return "BOTH";
}
#endif

#ifdef RENDERER_USE_RAYLIB
// Bright + low-saturation neutral palette (matching assets/ and the UI preview)
const Color C_BG        = {246,244,238,255}; // neutral cream background
const Color C_CARD      = {250,249,245,255}; // card / white outer rim
const Color C_FRAME     = {206,198,184,255}; // warm grey outline
const Color C_SHADOW    = {176,168,154,255}; // soft shadow
const Color C_GOLD      = {216,188,128,255}; // soft gold
const Color C_RED       = {198,146,140,255}; // clay mist red
const Color C_BLUE      = {148,178,196,255}; // mist blue
const Color C_RED_EDGE  = {246,234,230,255};
const Color C_BLUE_EDGE = {232,242,246,255};
const Color C_TEXT      = { 84, 84, 80,255}; // neutral charcoal main text
const Color C_MUTED     = {146,146,140,255};
const Color C_HEAD      = {226,232,230,255}; // pale mist grey header
const Color C_TRAP      = {198,152,116,255};
const Color C_DEN       = {172,140,106,255};
const Color C_SEL       = {216,188,128,255};
const Color C_MOVE      = {160,196,158,255}; // sage green
const Color C_WHITE     = {255,255,255,255};
const Color C_PANEL     = {250,249,245,255};
const Color C_LINE      = {224,216,200,255};
const Color C_BLADE     = {166,192,150,255};
const Color C_NUM       = { 84, 84, 80,255};

// Confetti palette: matches assets/confetti.gif, low-saturation bright neutrals,
// following the cream / mist blue / clay / soft gold / sage green tone
const Color C_CONF[6] = {
    {198,146,140,255},            // clay mist red
    {148,178,196,255},            // mist blue
    {216,188,128,255},            // soft gold
    {166,192,150,255},   // sage green
    {238,214,190,255},            // pale apricot
    {226,158,146,255}             // soft peach
};
const Color C_SPARK   = {255,244,200,255}; // cream sparkle highlight

// v18 menu palette: pumpkin orange, biscuit gold and warm cocoa outlines.
// Kept separate from the board palette; the normal game screen is unchanged.
const Color M_BG        = {255,224,184,255};
const Color M_GRID      = {255,241,214,255};
const Color M_DARK      = {156,107, 77,255};
const Color M_SHADOW    = {231,179,128,255};
const Color M_ORANGE    = {244,177,119,255};
const Color M_GOLD      = {255,214,140,255};
const Color M_PEACH     = {255,234,201,255};
const Color M_CREAM     = {255,249,224,255};
const Color M_TEXT      = {145, 96, 70,255};

// 5x7 bitmap alphabet. The menu needs no external font: each set bit is one
// deliberately square pixel, at every size from tiny hints to the title.
const unsigned int PIXEL_GLYPHS[48][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {14, 4, 4, 4, 4, 4,14}, { 7, 2, 2, 2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14, 1, 1,30}, {31, 4, 4, 4, 4, 4, 4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10, 4},
    {17,17,17,21,21,21,10}, {17,17,10, 4,10,17,17},
    {17,17,10, 4, 4, 4, 4}, {31, 1, 2, 4, 8,16,31},
    {14,17,19,21,25,17,14}, { 4,12, 4, 4, 4, 4,14},
    {14,17, 1, 2, 4, 8,31}, {30, 1, 1,14, 1, 1,30},
    { 2, 6,10,18,31, 2, 2}, {31,16,16,30, 1, 1,30},
    {14,16,16,30,17,17,14}, {31, 1, 2, 4, 8, 8, 8},
    {14,17,17,14,17,17,14}, {14,17,17,15, 1, 1,14},
    { 0, 0, 0,31, 0, 0, 0}, // 36: -
    { 0, 0, 0, 0, 0,12,12}, // 37: .
    { 0,12,12, 0,12,12, 0}, // 38: :
    { 1, 1, 2, 4, 8,16,16}, // 39: /
    { 0, 4, 4,31, 4, 4, 0}, // 40: +
    { 4, 4, 4, 4, 4, 0, 4}, // 41: !
    {14,17, 1, 2, 4, 0, 4}, // 42: ?
    { 8, 4, 2, 1, 2, 4, 8}, // 43: >
    { 0, 0, 0, 0, 0, 0, 0}, // 44: space / unsupported
    {16,16,16,16,16,16,16}, // 45: = (calm wind)
    { 2, 4, 8,16, 8, 4, 2}, // 46: < (west wind)
    { 0, 0,31, 0, 0, 0, 0}  // 47: underscore / unavailable marker
};

// v23: the whole UI uses the clean system sans-serif from the HTML prototype
// (Segoe UI), not the 5x7 bitmap font. Scale 1 -> 12px regular, scale >= 2 ->
// bold 18px/27px/54px. Mipmaps + trilinear keep small labels crisp.
struct UiFonts { Font reg = { 0 }; Font bold = { 0 }; bool tried = false; };
static UiFonts& uiFonts() {
    static UiFonts uf;
    if (!uf.tried) {
        uf.tried = true;
        uf.reg  = LoadFontEx("C:/Windows/Fonts/segoeui.ttf", 64, nullptr, 0);
        uf.bold = LoadFontEx("C:/Windows/Fonts/segoeuib.ttf", 64, nullptr, 0);
        if (uf.reg.texture.id) {
            GenTextureMipmaps(&uf.reg.texture);
            SetTextureFilter(uf.reg.texture, TEXTURE_FILTER_TRILINEAR);
        }
        if (uf.bold.texture.id) {
            GenTextureMipmaps(&uf.bold.texture);
            SetTextureFilter(uf.bold.texture, TEXTURE_FILTER_TRILINEAR);
        }
    }
    return uf;
}
static float uiFontSize(int scale) {
    return scale <= 1 ? 12.0f : (float)(scale * 9);
}
static const float UI_SPACING = 0.45f;

static int uiTextWidth(const char* text, int size) {
    if (!text || !*text) return 0;
    UiFonts& uf = uiFonts();
    Font f = (size >= 16 && uf.bold.texture.id) ? uf.bold : uf.reg;
    if (f.texture.id == 0) return (int)std::string(text).size() * size / 2;
    return (int)MeasureTextEx(f, text, (float)size, 0.35f).x;
}
static void uiText(const char* text, int x, int y, int size, Color color) {
    if (!text) return;
    UiFonts& uf = uiFonts();
    Font f = (size >= 16 && uf.bold.texture.id) ? uf.bold : uf.reg;
    if (f.texture.id != 0) {
        DrawTextEx(f, text, Vector2{(float)x, (float)y}, (float)size, 0.35f, color);
    } else {
        DrawTextEx(GetFontDefault(), text, Vector2{(float)x, (float)y},
                   (float)size, 0.0f, color);
    }
}

int pixelTextWidth(const char* text, int scale) {
    if (!text || !*text || scale <= 0) return 0;
    UiFonts& uf = uiFonts();
    Font f = (scale >= 2 && uf.bold.texture.id) ? uf.bold : uf.reg;
    if (f.texture.id == 0) {
        const int n = (int)std::string(text).size();
        return (n * 7 - 1) * scale;
    }
    return (int)MeasureTextEx(f, text, uiFontSize(scale), UI_SPACING).x;
}

void pixelText(const char* text, int x, int y, int scale, Color color) {
    UiFonts& uf = uiFonts();
    Font f = (scale >= 2 && uf.bold.texture.id) ? uf.bold : uf.reg;
    if (f.texture.id != 0) {
        DrawTextEx(f, text, Vector2{(float)x, (float)y},
                   uiFontSize(scale), UI_SPACING, color);
        return;
    }
    if (!text || scale <= 0) return;
    for (const char* p = text; *p; ++p, x += scale * 7) {
        char c = *p;
        const bool southArrow = (c == 'v');
        int idx = 44;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c >= 'A' && c <= 'Z') idx = c - 'A';
        else if (c >= '0' && c <= '9') idx = c - '0' + 26;
        else if (c == '-') idx = 36;
        else if (c == '.') idx = 37;
        else if (c == ':') idx = 38;
        else if (c == '/') idx = 39;
        else if (c == '+') idx = 40;
        else if (c == '!') idx = 41;
        else if (c == '?') idx = 42;
        else if (c == '>') idx = 43;
        else if (c == '=') idx = 45;
        else if (c == '<') idx = 46;
        else if (c == '_') idx = 47;
        else if (c == '^') { // North arrow; no extra glyph array is needed.
            DrawRectangle(x + 2 * scale, y, scale, 3 * scale, color);
            DrawRectangle(x + scale, y + scale, 3 * scale, scale, color);
            DrawRectangle(x, y + 2 * scale, 5 * scale, scale, color);
            continue;
        }
        else if (southArrow) { // South arrow; keep normal "V" as a letter.
            DrawRectangle(x + 2 * scale, y + 4 * scale, scale, 3 * scale, color);
            DrawRectangle(x + scale, y + 5 * scale, 3 * scale, scale, color);
            DrawRectangle(x, y + 4 * scale, 5 * scale, scale, color);
            continue;
        }
        else if (c == '%') {
            // Compact percent sign; glyphs above remain fixed at 5x7 pixels.
            DrawRectangle(x + scale, y, scale, scale, color);
            for (int i = 0; i < 5; ++i)
                DrawRectangle(x + (4 - i) * scale, y + (i + 1) * scale,
                              scale, scale, color);
            DrawRectangle(x + 3 * scale, y + 6 * scale, scale, scale, color);
            continue;
        }
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (PIXEL_GLYPHS[idx][row] & (1u << (4 - col))) {
                    // A complete second pixel column/row makes strokes solid and
                    // bold. Integer coordinates keep the pixel grid perfectly crisp.
                    DrawRectangle(x + col * scale, y + row * scale,
                                  scale + 1, scale + 1, color);
                }
            }
        }
    }
}

void pixelTextCenter(const char* text, int cx, int y, int scale, Color color) {
    pixelText(text, cx - pixelTextWidth(text, scale) / 2, y, scale, color);
}

// Square-cornered panel with small stepped corners and a hard pixel shadow.
void pixelPanel(int x, int y, int w, int h, Color fill, Color edge, Color shadow) {
    DrawRectangle(x + 7, y + 8, w, h, shadow);
    DrawRectangle(x + 4, y, w - 8, h, edge);
    DrawRectangle(x, y + 4, w, h - 8, edge);
    DrawRectangle(x + 8, y + 4, w - 16, h - 8, fill);
    DrawRectangle(x + 4, y + 8, w - 8, h - 16, fill);
}

void menuSpark(int x, int y, int s, Color c) {
    DrawRectangle(x - s, y - 3 * s, 2 * s, 6 * s, c);
    DrawRectangle(x - 3 * s, y - s, 6 * s, 2 * s, c);
    DrawRectangle(x - s, y - s, 2 * s, 2 * s, M_CREAM);
}

void menuPaw(int x, int y, int s, Color c) {
    DrawRectangle(x - 3 * s, y - 3 * s, 2 * s, 3 * s, c);
    DrawRectangle(x + s, y - 3 * s, 2 * s, 3 * s, c);
    DrawRectangle(x - 5 * s, y - s, 2 * s, 3 * s, c);
    DrawRectangle(x + 3 * s, y - s, 2 * s, 3 * s, c);
    DrawRectangle(x - 3 * s, y + 2 * s, 6 * s, 3 * s, c);
    DrawRectangle(x - 2 * s, y + s, 4 * s, 4 * s, c);
}

void menuNote(int x, int y, int s, Color c, bool pair) {
    // Tiny pixel quavers; a visual rhythm without moving any interactive target.
    DrawRectangle(x, y, 2 * s, 10 * s, c);
    DrawRectangle(x + 2 * s, y, 5 * s, 2 * s, c);
    DrawRectangle(x + 5 * s, y + 2 * s, 2 * s, 4 * s, c);
    DrawRectangle(x - 3 * s, y + 8 * s, 5 * s, 4 * s, c);
    if (pair) {
        DrawRectangle(x + 9 * s, y + 2 * s, 2 * s, 10 * s, c);
        DrawRectangle(x + 2 * s, y + 2 * s, 7 * s, 2 * s, c);
        DrawRectangle(x + 6 * s, y + 10 * s, 5 * s, 4 * s, c);
    }
}
#endif

// ---------------- Pure presentation mappings ----------------
// The UI always uses the original 1000x900 logical coordinate system. Only
// the screen transform changes in fullscreen; no hit rectangle is rescaled.
void logicalToWindow(int lx, int ly, int& sx, int& sy) {
    const float scale = (std::min)(static_cast<float>(GetScreenWidth()) / renderer::WINDOW_W,
                                   static_cast<float>(GetScreenHeight()) / renderer::WINDOW_H);
    const float ox = (GetScreenWidth() - renderer::WINDOW_W * scale) * 0.5f;
    const float oy = (GetScreenHeight() - renderer::WINDOW_H * scale) * 0.5f;
    sx = static_cast<int>(ox + lx * scale);
    sy = static_cast<int>(oy + ly * scale);
}

// Raylib default font has no CJK glyphs; all UI text is ASCII / English.
std::string labelOf(rank r) {
    switch (r) {
        case MOUSE:    return "M";
        case CAT:      return "C";
        case DOG:      return "D";
        case WOLF:     return "W";
        case LEOPARD:  return "P";
        case TIGER:    return "T";
        case LION:     return "L";
        case ELEPHANT: return "E";
        default:       return "?";
    }
}

std::string numberOf(rank r) {
    return std::to_string(static_cast<int>(r) + 1); // strength 1..8
}

std::string sideText(side s) { return (s == RED) ? "RED" : "BLUE"; }

std::string stateText(gamestate s) {
    switch (s) {
        case RUNNING:  return "RUNNING";
        case RED_WIN:  return "RED WINS";
        case BLUE_WIN: return "BLUE WINS";
        case DRAW:     return "DRAW";
        default:       return "UNKNOWN";
    }
}

#ifndef RENDERER_USE_RAYLIB
std::string pad7(const std::string& s) {
    std::string out(CONSOLE_CELL_W, ' ');
    int n = static_cast<int>(s.size());
    if (n > CONSOLE_CELL_W) n = CONSOLE_CELL_W;
    int start = (CONSOLE_CELL_W - n) / 2;
    for (int i = 0; i < n; ++i) out[start + i] = s[i];
    return out;
}
std::string trim7(const std::string& s) {
    std::size_t a = s.find_first_not_of(' ');
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(' ') - a + 1);
}
bool inBounds(int x, int y) { return x >= 0 && x < 7 && y >= 0 && y < 9; }
#endif

}  // namespace (anonymous)

// Out-of-class definitions of static const int (C++11/14 odr-use)
const int renderer::COLS;
const int renderer::ROWS;
const int renderer::CELL;
const int renderer::BOARD_X;
const int renderer::BOARD_Y;
const int renderer::WINDOW_W;
const int renderer::WINDOW_H;
const int renderer::SHOP_X;
const int renderer::SHOP_Y;
const int renderer::SHOP_W;
const int renderer::SHOP_H;

// ============================================================
//  Constructor / destructor / lifecycle
// ============================================================
renderer::renderer()
    : inited_(false), xmasOn_(false), shopPoints_(0), shopUnlocked_(false),
      shopSkinOn_(false), aiMode_(false), canUndo_(false), skillMode_(false),
      skillArmed_(-1),
#ifdef RENDERER_VISUAL_TEST
      visualShotPath_{0},
#endif
      hasSelection_(false), selX_(-1), selY_(-1),
      mouseX_(-1), mouseY_(-1)
#ifdef RENDERER_USE_RAYLIB
    , grassOK_(false), waterOK_(false), woodOK_(false), throneOK_(false)
    , snowOK_(false), iceOK_(false), hatOK_(false), pauseFrameOK_(false)
    , canvasFrameOK_(false)
    , buttonHover_(-1), buttonHeld_(-1), lastMouseX_(-1), lastMouseY_(-1)
    , snapReady_(false)
    , overT0_(0.0), wasOver_(false)
#ifdef RENDERER_AUDIO_ON
    , audioOK_(false), sfxOK_(false), clickOK_(false), backOK_(false)
    , musicMuted_(false), pointerWasDown_(false), displayedPage_(-1)
    , musicVolume_(70), musicTrack_(-1)
#endif
#endif
#ifndef RENDERER_USE_RAYLIB
    , consoleFrames_(0)
#endif
{
#ifdef RENDERER_USE_RAYLIB
    for (int i = 0; i < 8; ++i) pieceOK_[i] = false;
    for (int i = 0; i < 2; ++i) buttonOK_[i] = false;
    for (int i = 0; i < 6; ++i) xmasDecOK_[i] = false;
#ifdef RENDERER_AUDIO_ON
    for (int i = 0; i < SFX_COUNT; ++i) moveSfxOK_[i] = false;
    for (int i = 0; i < 4; ++i) musicOK_[i] = false;
#endif
#endif
}

renderer::~renderer() { shutdown(); }

#ifdef RENDERER_USE_RAYLIB
void renderer::loadTextures() {
    texGrass_ = LoadTexture(ASSET_GRASS);
    texWater_  = LoadTexture(ASSET_WATER);
    texWood_   = LoadTexture(ASSET_WOOD);
    grassOK_   = (texGrass_.id != 0);
    waterOK_   = (texWater_.id != 0);
    woodOK_    = (texWood_.id  != 0);
    for (int i = 0; i < 8; ++i) {
        std::string path = std::string(ASSET_PIECE_DIR) + PIECE_FILES[i];
        texPiece_[i] = LoadTexture(path.c_str());
        pieceOK_[i] = (texPiece_[i].id != 0);
        // A 384px texture shrinks to a 44px badge: build mipmaps + trilinear filter,
        // so every screen pixel gets a proper area average instead of lost pixels
        if (pieceOK_[i]) {
            GenTextureMipmaps(&texPiece_[i]);
            SetTextureFilter(texPiece_[i], TEXTURE_FILTER_TRILINEAR);
        }
    }
    texThrone_ = LoadTexture(ASSET_THRONE);
    throneOK_ = (texThrone_.id != 0);
    // Point filtering keeps the 4px pixel blocks crisp at 56px on screen
    if (throneOK_) SetTextureFilter(texThrone_, TEXTURE_FILTER_POINT);

    // Christmas skin assets are optional: missing files simply keep the normal
    // look, so the C++ build still runs without the shop / points feature.
    texSnow_ = LoadTexture(ASSET_XMAS_SNOW);
    texIce_  = LoadTexture(ASSET_XMAS_ICE);
    texHat_  = LoadTexture(ASSET_XMAS_HAT);
    snowOK_ = (texSnow_.id != 0);
    iceOK_  = (texIce_.id  != 0);
    hatOK_  = (texHat_.id  != 0);
    if (hatOK_) SetTextureFilter(texHat_, TEXTURE_FILTER_POINT);
    for (int i = 0; i < 6; ++i) {
        texXmasDec_[i] = LoadTexture(ASSET_XMAS_DEC[i]);
        xmasDecOK_[i] = (texXmasDec_[i].id != 0);
        if (xmasDecOK_[i]) SetTextureFilter(texXmasDec_[i], TEXTURE_FILTER_BILINEAR);
    }

    // The menu reuses the original animal portraits above (no extra textures).
    const char* buttonFiles[2] = { "assets/audio/button_normal.png",
                                   "assets/audio/button_xmas.png" };
    for (int i = 0; i < 2; ++i) {
        texButton_[i] = LoadTexture(buttonFiles[i]);
        buttonOK_[i] = (texButton_[i].id != 0);
        if (buttonOK_[i]) SetTextureFilter(texButton_[i], TEXTURE_FILTER_POINT);
    }
}

void renderer::unloadTextures() {
    if (grassOK_) UnloadTexture(texGrass_);
    if (waterOK_) UnloadTexture(texWater_);
    if (woodOK_)  UnloadTexture(texWood_);
    if (throneOK_) UnloadTexture(texThrone_);
    if (snowOK_) UnloadTexture(texSnow_);
    if (iceOK_)  UnloadTexture(texIce_);
    if (hatOK_)  UnloadTexture(texHat_);
    for (int i = 0; i < 8; ++i) {
        if (pieceOK_[i]) UnloadTexture(texPiece_[i]);
        pieceOK_[i] = false;
    }
    grassOK_ = waterOK_ = woodOK_ = throneOK_ = false;
    snowOK_ = iceOK_ = hatOK_ = false;
    for (int i = 0; i < 2; ++i) {
        if (buttonOK_[i]) UnloadTexture(texButton_[i]);
        buttonOK_[i] = false;
    }
    for (int i = 0; i < 6; ++i) {
        if (xmasDecOK_[i]) UnloadTexture(texXmasDec_[i]);
        xmasDecOK_[i] = false;
    }
}
#endif

void renderer::init() {
    if (inited_) return;
#ifdef RENDERER_USE_RAYLIB
    // Enable the standard title-bar maximize box (WS_MAXIMIZEBOX / GLFW_RESIZABLE)
    // so fullscreen is handled by the OS window button next to minimize/close.
    // raylib updates GetScreenWidth/Height on maximize; presentCanvas() and
    // windowToLogical() scale the 1000x900 logical canvas to fit automatically.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_W, WINDOW_H, "Jungle Chess - View (Renderer)");
    SetTargetFPS(60);
    pauseFrame_ = LoadRenderTexture(WINDOW_W, WINDOW_H);
    pauseFrameOK_ = pauseFrame_.id != 0 && pauseFrame_.texture.id != 0;
    if (pauseFrameOK_) SetTextureFilter(pauseFrame_.texture, TEXTURE_FILTER_POINT);
    canvasFrame_ = LoadRenderTexture(WINDOW_W, WINDOW_H);
    canvasFrameOK_ = canvasFrame_.id != 0 && canvasFrame_.texture.id != 0;
    if (canvasFrameOK_) SetTextureFilter(canvasFrame_.texture, TEXTURE_FILTER_POINT);
    loadTextures();
#ifdef RENDERER_AUDIO_ON
    InitAudioDevice();            // audio init lives in init() (checklist item 5)
    audioOK_ = IsAudioDeviceReady();
    if (audioOK_) {
        winSfx_ = LoadSound(ASSET_WIN_SFX);
        sfxOK_  = (winSfx_.frameCount > 0);   // Missing file: silent, no crash
        for (int i = 0; i < SFX_COUNT; ++i) {
            moveSfx_[i] = LoadSound(MOVE_SFX_FILES[i]);
            moveSfxOK_[i] = (moveSfx_[i].frameCount > 0);
        }
        clickSfx_ = LoadSound("assets/audio/ui_click.wav");
        backSfx_  = LoadSound("assets/audio/ui_back.wav");
        clickOK_ = clickSfx_.frameCount > 0;
        backOK_  = backSfx_.frameCount > 0;
        const char* tracks[4] = { "assets/audio/menu_spring.wav", "assets/audio/game_spring.wav",
                                  "assets/audio/menu_xmas.wav", "assets/audio/game_xmas.wav" };
        for (int i = 0; i < 4; ++i) {
            musicTracks_[i] = LoadMusicStream(tracks[i]);
            musicOK_[i] = musicTracks_[i].frameCount > 0;
            if (musicOK_[i]) {
                musicTracks_[i].looping = true;
                SetMusicVolume(musicTracks_[i],
                    musicVolume_ * (i % 2 ? 0.0030f : 0.0035f));
            }
        }
    }
#endif
#endif
    inited_ = true;
}

void renderer::shutdown() {
    if (!inited_) return;
#ifdef RENDERER_USE_RAYLIB
    unloadTextures();             // must precede CloseWindow (GL context dies after)
    if (pauseFrameOK_) UnloadRenderTexture(pauseFrame_);
    pauseFrameOK_ = false;
    if (canvasFrameOK_) UnloadRenderTexture(canvasFrame_);
    canvasFrameOK_ = false;
#ifdef RENDERER_AUDIO_ON
    if (sfxOK_)  UnloadSound(winSfx_);   // Must precede CloseAudioDevice
    if (clickOK_) UnloadSound(clickSfx_);
    if (backOK_) UnloadSound(backSfx_);
    if (musicTrack_ >= 0 && musicTrack_ < 4 && musicOK_[musicTrack_])
        StopMusicStream(musicTracks_[musicTrack_]);
    for (int i = 0; i < 4; ++i) {
        if (musicOK_[i]) UnloadMusicStream(musicTracks_[i]);
        musicOK_[i] = false;
    }
    musicTrack_ = -1;
    clickOK_ = backOK_ = false;
    for (int i = 0; i < SFX_COUNT; ++i)
        if (moveSfxOK_[i]) UnloadSound(moveSfx_[i]);
    if (audioOK_) CloseAudioDevice();
    sfxOK_ = audioOK_ = false;
    for (int i = 0; i < SFX_COUNT; ++i) moveSfxOK_[i] = false;
#endif
    CloseWindow();
#endif
    inited_ = false;
}

bool renderer::shouldClose() const {
    if (!inited_) return true;
#ifdef RENDERER_USE_RAYLIB
    return WindowShouldClose();
#else
    return consoleFrames_ >= 1;   // console backend draws one preview frame
#endif
}

void renderer::toggleFullscreen() {
#ifdef RENDERER_USE_RAYLIB
    if (!inited_) return;
    // SetWindowSize updates raylib's screen size and viewport synchronously;
    // ToggleBorderlessWindowed() alone can leave the GL viewport at the old
    // window size on some desktop backends.
    if (isFullscreen()) {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(WINDOW_W, WINDOW_H);
        SetWindowPosition(40, 40);
    } else {
        const int monitor = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
        const Vector2 pos = GetMonitorPosition(monitor);
        SetWindowPosition(static_cast<int>(pos.x), static_cast<int>(pos.y));
        SetWindowState(FLAG_WINDOW_UNDECORATED);
    }
#endif
}

bool renderer::isFullscreen() const {
#ifdef RENDERER_USE_RAYLIB
    return inited_ && IsWindowState(FLAG_WINDOW_UNDECORATED);
#else
    return false;
#endif
}

// Shared transform for raylib input and render commands. Existing hit tests
// continue to receive logical coordinates and need no layout-specific cases.
Vector2 renderer::screenPoint(int x, int y) const {
    int sx, sy;
    logicalToWindow(x, y, sx, sy);
    return Vector2{static_cast<float>(sx), static_cast<float>(sy)};
}

float renderer::screenScale() const {
    return (std::min)(static_cast<float>(GetScreenWidth()) / WINDOW_W,
                      static_cast<float>(GetScreenHeight()) / WINDOW_H);
}

#ifdef RENDERER_USE_RAYLIB
void renderer::presentCanvas() {
    BeginDrawing();
    ClearBackground(BLACK);
    const Vector2 origin = screenPoint(0, 0);
    const float scale = screenScale();
    DrawTexturePro(canvasFrame_.texture,
                   Rectangle{ 0, 0, (float)canvasFrame_.texture.width,
                              (float)-canvasFrame_.texture.height },
                   Rectangle{ origin.x, origin.y,
                              (float)WINDOW_W * scale, (float)WINDOW_H * scale },
                   Vector2{0,0}, 0, C_WHITE);
    EndDrawing();
}
#endif

void renderer::windowToLogical(int sx, int sy, int& lx, int& ly) const {
#ifdef RENDERER_USE_RAYLIB
    const float scale = (std::min)(static_cast<float>(GetScreenWidth()) / WINDOW_W,
                                   static_cast<float>(GetScreenHeight()) / WINDOW_H);
    const float ox = (GetScreenWidth() - WINDOW_W * scale) * 0.5f;
    const float oy = (GetScreenHeight() - WINDOW_H * scale) * 0.5f;
    // Floor before int conversion so letterbox margins stay outside the button.
    lx = static_cast<int>(std::floor((sx - ox) / scale));
    ly = static_cast<int>(std::floor((sy - oy) / scale));
#else
    lx = sx;
    ly = sy;
#endif
}

// ============================================================
//  Utility functions
// ============================================================
std::string renderer::pieceLabel(rank r) { return labelOf(r); }
std::string renderer::rankNumber(rank r) { return numberOf(r); }

void renderer::cellToPixel(int x, int y, int& px, int& py) {
    px = BOARD_X + x * CELL;
    py = BOARD_Y + y * CELL;
}

bool renderer::pixelToCell(int px, int py, int& x, int& y) {
    if (px < BOARD_X || py < BOARD_Y) return false;
    int cx = (px - BOARD_X) / CELL;
    int cy = (py - BOARD_Y) / CELL;
    if (cx < 0 || cx >= COLS || cy < 0 || cy >= ROWS) return false;
    x = cx; y = cy;
    return true;
}

// v15: pure hit tests, no side effects. The View reports which button was
// clicked; save / load / restart / undo / AI actions belong to the Controller.
bool renderer::hitSaveButton(int px, int py)    { return inButton(STATUS_BTNS[SB_SAVE], px, py); }
bool renderer::hitLoadButton(int px, int py)    { return inButton(STATUS_BTNS[SB_LOAD], px, py); }
bool renderer::hitRestartButton(int px, int py) { return inButton(STATUS_BTNS[SB_RESTART], px, py); }
bool renderer::hitUndoButton(int px, int py)    { return inButton(STATUS_BTNS[SB_UNDO], px, py); }
bool renderer::hitAiButton(int px, int py)      { return inButton(STATUS_BTNS[SB_AI], px, py); }
bool renderer::hitRedeemButton(int px, int py)  { return inButton(SHOP_REDEEM, px, py); }
bool renderer::hitSkinButton(int px, int py)    { return inButton(SHOP_SKIN, px, py); }
bool renderer::hitShieldButton(int px, int py)  { return inButton(SHIELD_BTN, px, py); }
bool renderer::hitPowerButton(int px, int py)   { return inButton(POWER_BTN, px, py); }
bool renderer::hitRedShieldButton(int px, int py)   { return inButton(RED_SHIELD_BTN, px, py); }
bool renderer::hitRedPowerButton(int px, int py)    { return inButton(RED_POWER_BTN, px, py); }
bool renderer::hitBlueShieldButton(int px, int py)  { return inButton(BLUE_SHIELD_BTN, px, py); }
bool renderer::hitBluePowerButton(int px, int py)   { return inButton(BLUE_POWER_BTN, px, py); }

// v17: menu hit tests (pure geometry, no side effects). The Controller decides
// what each button does; the View only reports which rectangle was clicked.
bool renderer::hitMenuStart(int px, int py)     { return inButton(MENU_START, px, py); }
bool renderer::hitMenuSkinNormal(int px, int py){ return inButton(MENU_SKIN_N, px, py); }
bool renderer::hitMenuSkinXmas(int px, int py)  { return inButton(MENU_SKIN_X, px, py); }
bool renderer::hitMenuQuit(int px, int py)      { return inButton(MENU_QUIT, px, py); }
bool renderer::hitMenuPvp(int px, int py)       { return inButton(MENU_PVP, px, py); }
bool renderer::hitMenuPve(int px, int py)       { return inButton(MENU_PVE, px, py); }
bool renderer::hitMenuBack(int px, int py)      { return hitModeBack(px, py) || hitRuleBack(px, py); }
bool renderer::hitRuleClassic(int px, int py)   { return inButton(MENU_CLASSIC, px, py); }
bool renderer::hitRuleSkills(int px, int py)    { return inButton(MENU_SKILLS, px, py); }
bool renderer::hitRuleBack(int px, int py)      { return inButton(MENU_BACK, px, py); }
bool renderer::hitModeBack(int px, int py)      { return inButton(MODE_BACK, px, py); }
void renderer::setskillmode(bool on) {
    skillMode_ = on;
    if (!on) skillArmed_ = -1;
}
bool renderer::hitGameMenu(int px, int py)       { return inButton(GAME_MENU, px, py); }
bool renderer::hitPauseResume(int px, int py)   { return inButton(PAUSE_RESUME, px, py); }
bool renderer::hitPauseHome(int px, int py)     { return inButton(PAUSE_HOME, px, py); }
bool renderer::hitVolumeDown(int px, int py)    { return inButton(VOL_DOWN, px, py); }
bool renderer::hitVolumeUp(int px, int py)      { return inButton(VOL_UP, px, py); }
bool renderer::hitMusicMute(int px, int py)     { return inButton(MUSIC_MUTE, px, py); }

void renderer::setSelection(int x, int y,
                            const std::vector<std::pair<int, int> >& legalTargets) {
    selX_ = x; selY_ = y;
    targets_ = legalTargets;      // display copy only, never written back to Model
    capTargets_.clear();          // clear stale capture marks from the last selection
    hasSelection_ = true;
}
void renderer::clearSelection() {
    hasSelection_ = false;
    selX_ = selY_ = -1;
    targets_.clear();
    capTargets_.clear();
}
void renderer::setMousePos(int px, int py) {
#ifdef RENDERER_USE_RAYLIB
    windowToLogical(px, py, mouseX_, mouseY_);
#else
    mouseX_ = px;
    mouseY_ = py;
#endif
}

// Input stays in the Controller; the View only responds to its own button visuals.
void renderer::playButtonSound(bool back) {
#ifdef RENDERER_AUDIO_ON
    if (audioOK_) {
        if (back && backOK_) PlaySound(backSfx_);
        else if (!back && clickOK_) PlaySound(clickSfx_);
    }
#else
    (void)back;
#endif
}

void renderer::toggleMusic() {
#ifdef RENDERER_AUDIO_ON
    musicMuted_ = !musicMuted_;
    if (musicTrack_ < 0 || musicTrack_ >= 4 || !musicOK_[musicTrack_]) return;
    if (musicMuted_) PauseMusicStream(musicTracks_[musicTrack_]);
    else ResumeMusicStream(musicTracks_[musicTrack_]);
#endif
}

void renderer::adjustMusicVolume(int step) {
#ifdef RENDERER_AUDIO_ON
    if (step > 0 && musicMuted_) toggleMusic(); // Raising volume audibly restores music.
    // Controller v7 passes percentage points (+/-10); older integrations pass
    // detents (+/-1). Accept both conventions without ever adding 100 per click.
    const int delta = (step >= -1 && step <= 1) ? step * 10 : step;
    musicVolume_ += delta;
    if (musicVolume_ < 0) musicVolume_ = 0;
    if (musicVolume_ > 100) musicVolume_ = 100;
    for (int i = 0; i < 4; ++i) if (musicOK_[i])
        SetMusicVolume(musicTracks_[i], musicVolume_ * (i % 2 ? 0.0030f : 0.0035f));
#else
    (void)step;
#endif
}

int renderer::musicVolume() const {
#ifdef RENDERER_AUDIO_ON
    return musicMuted_ ? 0 : musicVolume_;
#else
    return 0;
#endif
}

bool renderer::musicMuted() const {
#ifdef RENDERER_AUDIO_ON
    return musicMuted_;
#else
    return true;
#endif
}

#ifdef RENDERER_AUDIO_ON
void renderer::updateMusic(bool menu) {
    if (!audioOK_) return;
    const int id = (menu ? 0 : 1) + (shopSkinOn_ ? 2 : 0);
    // Remember the actual track, not just menu/game: switching skins in the same
    // scene must stop the old stream before starting the replacement.
    if (musicTrack_ != id) {
        if (musicTrack_ >= 0 && musicTrack_ < 4 && musicOK_[musicTrack_])
            StopMusicStream(musicTracks_[musicTrack_]);
        musicTrack_ = musicOK_[id] ? id : -1;
    }
    if (musicTrack_ < 0) return;
    Music& track = musicTracks_[musicTrack_];
    SetMusicVolume(track, musicVolume_ * (musicTrack_ % 2 ? 0.0030f : 0.0035f));
    if (musicMuted_) {
        if (IsMusicStreamPlaying(track)) PauseMusicStream(track);
    } else {
        if (!IsMusicStreamPlaying(track)) PlayMusicStream(track);
        else ResumeMusicStream(track); // no-op when already playing
        UpdateMusicStream(track);
    }
}
#endif

#ifdef RENDERER_AUDIO_ON
void renderer::updateButtonFeedback(int page) {
    const bool down = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    const bool click = down && !pointerWasDown_ && displayedPage_ == page;
    pointerWasDown_ = down;
    displayedPage_ = page;
    if (IsKeyPressed(KEY_M)) toggleMusic(); // Independent of Controller hotkeys.
    if (!click) return;
    bool button = false;
    if (page == -1) {
        button = hitGameMenu(mouseX_, mouseY_);
        for (int i = 0; i < 5; ++i) button = button || inButton(STATUS_BTNS[i], mouseX_, mouseY_);
        button = button || hitRedeemButton(mouseX_, mouseY_) || hitSkinButton(mouseX_, mouseY_);
        button = button || hitShieldButton(mouseX_, mouseY_) || hitPowerButton(mouseX_, mouseY_)
              || hitRedShieldButton(mouseX_, mouseY_) || hitRedPowerButton(mouseX_, mouseY_)
              || hitBlueShieldButton(mouseX_, mouseY_) || hitBluePowerButton(mouseX_, mouseY_);
    } else if (page == MENU_TITLE) {
        button = hitMenuStart(mouseX_, mouseY_) || hitMenuSkinNormal(mouseX_, mouseY_)
              || hitMenuSkinXmas(mouseX_, mouseY_) || hitMenuQuit(mouseX_, mouseY_);
    } else if (page == MENU_RULE) {
        button = hitRuleClassic(mouseX_, mouseY_) || hitRuleSkills(mouseX_, mouseY_)
              || hitRuleBack(mouseX_, mouseY_);
    } else if (page == MENU_MODE) {
        button = hitMenuPvp(mouseX_, mouseY_) || hitMenuPve(mouseX_, mouseY_)
              || hitModeBack(mouseX_, mouseY_);
    } else if (page == MENU_PAUSE) {
        button = hitPauseResume(mouseX_, mouseY_) || hitPauseHome(mouseX_, mouseY_)
              || hitVolumeDown(mouseX_, mouseY_) || hitVolumeUp(mouseX_, mouseY_)
              || hitMusicMute(mouseX_, mouseY_);
    }
    if (!button) return;
    const bool back = hitRuleBack(mouseX_, mouseY_) || hitModeBack(mouseX_, mouseY_)
                   || hitPauseHome(mouseX_, mouseY_) || hitMenuQuit(mouseX_, mouseY_);
    playButtonSound(back);
}
#endif

#ifdef RENDERER_USE_RAYLIB
void renderer::drawButtonSkin(int x, int y, int w, int h, bool pressed, bool xmas) {
    const int k = xmas ? 1 : 0;
    if (!buttonOK_[k]) return;
    const int dx = pressed ? 2 : 0, dy = pressed ? 2 : 0;
    const Texture2D& t = texButton_[k];
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 3; ++col) {
        const int sw = col == 1 ? t.width - 32 : 16;
        const int sh = row == 1 ? t.height - 32 : 16;
        const int dw = col == 1 ? w - 16 : 8;
        const int dh = row == 1 ? h - 16 : 8;
        if (dw <= 0 || dh <= 0) continue;
        Rectangle src = { (float)(col == 0 ? 0 : (col == 1 ? 16 : t.width - 16)),
                          (float)(row == 0 ? 0 : (row == 1 ? 16 : t.height - 16)),
                          (float)sw, (float)sh };
        Rectangle dst = { (float)(x + dx + (col == 0 ? 0 : (col == 1 ? 8 : w - 8))),
                          (float)(y + dy + (row == 0 ? 0 : (row == 1 ? 8 : h - 8))),
                          (float)dw, (float)dh };
        DrawTexturePro(t, src, dst, Vector2{0,0}, 0, C_WHITE);
    }
}
#endif

// [Compat] Controller v3 pushes its own UI state once per frame. Reuse the
// View's selection state so the selected piece still highlights, and keep the
// two extra flags for the status panel. No rules, no Model writes.
void renderer::setctrlinfo(bool hasSel, int x, int y, bool aiMode, bool canUndo) {
    hasSelection_ = hasSel;
    selX_ = hasSel ? x : -1;
    selY_ = hasSel ? y : -1;
    if (!hasSel) { targets_.clear(); capTargets_.clear(); }
    aiMode_  = aiMode;
    canUndo_ = canUndo;
}

// v14: pure presentation switch. No points, no shop, no unlock state here -
// that belongs to the Controller / Model; the View only swaps textures.
void renderer::setChristmasSkin(bool on) { xmasOn_ = on; shopSkinOn_ = on; }

// v16: display copy of the Controller's shop state. The View never awards
// points, never unlocks and never writes a save file.
void renderer::setshopinfo(int points, bool unlocked, bool equipped) {
    shopPoints_   = points < 0 ? 0 : points;
    shopUnlocked_ = unlocked;
    shopSkinOn_   = equipped;
    xmasOn_       = equipped;   // reuse the existing presentation switch
}

// v19: this is a display hand-off, not an input handler. In particular, do not
// call game.useskill() here: casting and its validation belong to C / Model.
void renderer::setskillarmed(int id) {
    skillArmed_ = (id == 1 || id == 2) ? id : -1;
}

#ifdef RENDERER_VISUAL_TEST
void renderer::setWindPreviewStyle(int style) {
    (void)style; // Final View uses the selected sparse white-wisp style.
}
#endif

void renderer::setCaptureTargets(const std::vector<std::pair<int, int> >& capTargets) {
    capTargets_ = capTargets;     // display copy only, no rules, no Model writes
}
void renderer::setMoveLog(const std::vector<std::string>& lines) {
    moveLog_ = lines;             // display copy only, the View does not parse it
}

// ============================================================
//  Flat-colour fallback when textures are missing
// ============================================================
#ifdef RENDERER_USE_RAYLIB
void renderer::drawFallbackTerrain(int px, int py, int kind) {
    Color c;
    switch (kind) {
        case 1: c = C_BLUE; break;
        case 2: c = C_TRAP; break;
        case 3: c = C_DEN;  break;
        default: c = ((px / CELL + py / CELL) % 2 == 0)
                     ? Color{168,188,150,255} : Color{158,178,142,255};
    }
    DrawRectangle(px, py, CELL, CELL, c);
}

// ------------------------------------------------------------
// Exact 72x72 pixel runs from the HTML prototype .ripple PNG (white-only).
struct RippleRun { short x, y, w, a; };
static const RippleRun RIPPLE_RUNS[101] = {
    {34,2,4,158}, {34,3,4,158}, {34,4,4,158}, {34,5,4,158},
    {0,8,4,158}, {48,8,16,107}, {0,9,4,158}, {48,9,16,107},
    {0,10,4,158}, {48,10,16,107}, {0,11,4,158}, {0,12,8,107},
    {32,12,8,107}, {0,13,8,107}, {32,13,8,107}, {48,13,16,51},
    {0,14,8,107}, {32,14,8,107}, {48,14,16,51}, {8,16,8,107},
    {24,16,8,107}, {0,17,8,51}, {8,17,8,107}, {24,17,8,107},
    {32,17,8,51}, {0,18,8,51}, {8,18,8,107}, {24,18,8,107},
    {32,18,8,51}, {8,21,8,51}, {24,21,8,51}, {8,22,8,51},
    {24,22,8,51}, {21,25,4,158}, {21,26,4,158}, {21,27,4,158},
    {21,28,4,158}, {32,30,16,107}, {32,31,16,107}, {51,31,4,158},
    {32,32,16,107}, {51,32,4,158}, {51,33,4,158}, {16,34,8,107},
    {51,34,4,158}, {56,34,8,107}, {16,35,8,107}, {32,35,16,51},
    {56,35,8,107}, {16,36,8,107}, {32,36,16,51}, {56,36,8,107},
    {17,37,4,158}, {8,38,8,107}, {17,38,4,158}, {64,38,8,107},
    {8,39,8,107}, {16,39,1,51}, {17,39,4,158}, {21,39,3,51},
    {56,39,8,51}, {64,39,8,107}, {8,40,8,107}, {16,40,1,51},
    {17,40,4,158}, {21,40,3,51}, {56,40,8,51}, {64,40,8,107},
    {8,43,8,51}, {64,43,8,51}, {8,44,8,51}, {64,44,8,51},
    {16,52,16,107}, {16,53,16,107}, {16,54,16,107}, {0,56,8,107},
    {40,56,8,107}, {0,57,8,107}, {16,57,16,51}, {40,57,8,107},
    {0,58,8,107}, {16,58,16,51}, {40,58,8,107}, {4,60,4,158},
    {48,60,8,107}, {64,60,8,107}, {0,61,4,51}, {4,61,4,158},
    {40,61,8,51}, {48,61,8,107}, {64,61,8,107}, {0,62,4,51},
    {4,62,4,158}, {40,62,8,51}, {48,62,8,107}, {64,62,8,107},
    {4,63,4,158}, {48,65,8,51}, {64,65,8,51}, {48,66,8,51},
    {64,66,8,51},
};

//  One terrain cell: texture + procedural ripples / grass / trap / den
// ------------------------------------------------------------
void renderer::drawTerrainCell(const Board& board, int x, int y) {
    int px, py;
    cellToPixel(x, y, px, py);

    // Terrain comes only from A's read-only methods, never hardcoded coordinates
    const bool isW = board.iswater(x, y);
    const bool isT = board.istrap(x, y);
    const bool isD = board.isden(x, y);
    const int  kind = isW ? 1 : (isT ? 2 : (isD ? 3 : 0));

    const float t = static_cast<float>(GetTime());
    // Different texture offset per cell; bounds keep the source rect inside the tile
    const int LIMIT = TEX_SIZE - CELL - 16;
    float ox = static_cast<float>((x * 37 + y * 11) % LIMIT);
    float oy = static_cast<float>((y * 53 + x * 17) % LIMIT);

    // v14 Christmas skin: frozen river is static (no ripple, no sparkle)
    if (isW && xmasOn_ && iceOK_) {
        Rectangle src = { ox, oy, (float)CELL, (float)CELL };
        Rectangle dst = { (float)px, (float)py, (float)CELL, (float)CELL };
        DrawTexturePro(texIce_, src, dst, Vector2{0,0}, 0, C_WHITE);
    } else if (isW && waterOK_) {
        // Matches the HTML prototype exactly: static per-cell crop of water.png
        // plus a 72x72 white ripple overlay scrolling 72px in 9 steps / 1.6s.
        Rectangle src = { (float)((x * 37 + y * 11) % 440),
                          (float)((y * 53 + x * 17) % 440),
                          (float)CELL, (float)CELL };
        Rectangle dst = { (float)px, (float)py, (float)CELL, (float)CELL };
        DrawTexturePro(texWater_, src, dst, Vector2{0,0}, 0, C_WHITE);
        // Exact HTML ripple shape (101 pixel runs of the original 72x72 PNG),
        // drawn in pure white so no texture blending can turn it grey.
        // animation: rippleScroll 1.6s steps(9) infinite, delay -(x*.13+y*.21)s.
        {
            const float phase = t + x * 0.13f + y * 0.21f;
            const int frame = (int)std::floor(phase / 1.6f * 9.0f);
            const int step = ((frame % 9) + 9) % 9;
            const int shift = step * (CELL / 9);
            for (int i = 0; i < 101; ++i) {
                const RippleRun& run = RIPPLE_RUNS[i];
                // Soft white (~55% over the water blue), opaque so raylib's
                // alpha blending cannot turn the stroke grey.
                const Color white = Color{212,234,249,255};
                for (int tile = 0; tile < 2; ++tile) {
                    const int rx = run.x - shift + tile * CELL;
                    const int x0 = rx < 0 ? 0 : rx;
                    const int x1 = rx + run.w > CELL ? CELL : rx + run.w;
                    if (x1 > x0)
                        DrawRectangle(px + x0, py + run.y, x1 - x0, 1, white);
                }
            }
        }
    } else if (!isW && xmasOn_ && snowOK_) {
        Rectangle src = { ox, oy, (float)CELL, (float)CELL };
        Rectangle dst = { (float)px, (float)py, (float)CELL, (float)CELL };
        DrawTexturePro(texSnow_, src, dst, Vector2{0,0}, 0, C_WHITE);
    } else if (grassOK_) {
        Rectangle src = { ox, oy, (float)CELL, (float)CELL };
        Rectangle dst = { (float)px, (float)py, (float)CELL, (float)CELL };
        DrawTexturePro(texGrass_, src, dst, Vector2{0,0}, 0, C_WHITE);
    } else {
        drawFallbackTerrain(px, py, kind);
    }

    // Checker shading applies to land only; no cream overlay on water (keeps milk blue)
    if ((x + y) % 2 == 1 && !isW)
        DrawRectangle(px, py, CELL, CELL, Color{250,248,242,18});

    if (isT) {
        // Spike trap: shallow pit + a cluster of cream triangles with clay outline,
        // clearly distinct from the den (filled circles + gold ring), grass still shows
        const int tcx = px + CELL / 2, tcy = py + CELL / 2;
        const Color PIT   = Color{198,146,140,255};
        const Color SPIKE = Color{250,242,228,255};
        const Color EDGE  = Color{158,106,92,255};
        DrawRectangle(px, py, CELL, CELL, Fade(Color{206,166,132,255}, 0.10f));
        // Equal-height cream spikes, spaced slightly wider than each spike
        const int sx[5]  = { -24, -12, 0, 12, 24 };
        const int SPIKE_H = 19;
        const int by = tcy + 18;
        for (int i = 0; i < 5; ++i) {
            const int cx = tcx + sx[i];
            // Dark triangle 1~2px wider underneath, then cream on top: pixel-art outline
            DrawTriangle(Vector2{(float)(cx - 6), (float)by},
                         Vector2{(float)(cx + 6), (float)by},
                         Vector2{(float)cx, (float)(by - SPIKE_H - 2)}, EDGE);
            DrawTriangle(Vector2{(float)(cx - 5), (float)by},
                         Vector2{(float)(cx + 5), (float)by},
                         Vector2{(float)cx, (float)(by - SPIKE_H)}, SPIKE);
        }
        // One thin baseline anchors the spikes; the old round pit backing is gone
        DrawLineEx(Vector2{(float)(tcx - 29), (float)(by + 3)},
                   Vector2{(float)(tcx + 29), (float)(by + 3)}, 2.0f, Fade(PIT, 0.5f));
    }
    if (isD) {
        DrawRectangle(px, py, CELL, CELL, Fade(Color{222,206,174,255}, 0.34f));
        if (throneOK_) {
            // Pixel throne on the den cell (surrounded by traps)
            Rectangle src = { 0, 0,
                              (float)texThrone_.width, (float)texThrone_.height };
            Rectangle dst = { (float)(px + 8), (float)(py + 8), 56.0f, 56.0f };
            DrawTexturePro(texThrone_, src, dst, Vector2{0,0}, 0, C_WHITE);
        } else {
            // Fallback when assets/throne.png is missing: old cream/gold circles
            int cx = px + CELL / 2, cy = py + CELL / 2;
            DrawCircle(cx, cy, 24, Color{244,238,224,255});
            DrawCircleLines(cx, cy, 25, C_GOLD);
            DrawCircle(cx, cy, 15, C_DEN);
            DrawCircle(cx, cy, 11, Color{196,170,138,255});
        }
    }

    // Grass: the tile already has blades, add a few swaying ones
    if (!isW && !isT && !isD && grassOK_) {
        for (int k = 0; k < 3; ++k) {
            int gx = px + 8 + ((x * 13 + y * 7 + k * 19) % (CELL - 16));
            int gy = py + CELL - 10 - ((x * 5 + y * 11 + k * 7) % 14);
            float sway = std::sin(t * 1.1f + gx * 0.3f) * 1.5f;
            DrawLineEx(Vector2{(float)gx,(float)gy},
                       Vector2{(float)(gx + sway),(float)(gy - 7)},
                       1.0f, Fade(C_BLADE, 0.55f));
        }
    }

    Rectangle cellRect = { (float)px, (float)py, (float)CELL, (float)CELL };
    // Water cells use a paler blue-grey grid line; land keeps warm grey
    DrawRectangleLinesEx(cellRect, 1.0f,
        isW ? Color{120,160,190,70} : Color{156,144,126,102});
}
#endif

// ============================================================
//  drawBoard - 9 rows x 7 cols grid + river + traps + dens
// ============================================================
void renderer::drawBoard(const Board& board) {
#ifdef RENDERER_USE_RAYLIB
    // Rounded cream card + thin warm-grey border (light, does not darken)
    Rectangle shadow = { (float)(BOARD_X - 16), (float)(BOARD_Y - 16),
                         (float)(COLS * CELL + 32), (float)(ROWS * CELL + 32) };
    DrawRectangleRounded(shadow, 0.03f, 8, Fade(C_SHADOW, 0.32f));
    Rectangle outer = { (float)(BOARD_X - 13), (float)(BOARD_Y - 13),
                        (float)(COLS * CELL + 26), (float)(ROWS * CELL + 26) };
    DrawRectangleRounded(outer, 0.025f, 8, C_FRAME);
    Rectangle inner = { (float)(BOARD_X - 10), (float)(BOARD_Y - 10),
                        (float)(COLS * CELL + 20), (float)(ROWS * CELL + 20) };
    DrawRectangleRounded(inner, 0.02f, 8, C_CARD);

    for (int y = 0; y < ROWS; ++y)
        for (int x = 0; x < COLS; ++x)
            drawTerrainCell(board, x, y);

    // Coordinate rulers
    for (int x = 0; x < COLS; ++x) {
        std::string s = std::to_string(x);
        pixelText(s.c_str(), BOARD_X + x * CELL + CELL / 2 - 4,
                  BOARD_Y - 22, 1, C_MUTED);
    }
    for (int y = 0; y < ROWS; ++y) {
        std::string s = std::to_string(y);
        pixelText(s.c_str(), BOARD_X - 24, BOARD_Y + y * CELL + CELL / 2 - 7,
                  1, C_MUTED);
    }
#else
    ensureConsoleGrid();
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            std::string s;
            if (board.iswater(x, y))      s = "~~~";
            else if (board.istrap(x, y))  s = "TRAP";
            else if (board.isden(x, y))   s = "DEN";
            else                          s = ".";
            consoleGrid_[y][x] = pad7(s);
        }
    }
#endif
}

// ============================================================
//  drawPieces - living pieces only, red/blue from getside()
// ============================================================
#ifdef RENDERER_USE_RAYLIB
void renderer::drawPieceBadge(int cx, int cy, rank r, side s, float scale) {
    Color fill = (s == RED) ? C_RED : C_BLUE;
    Color edge = (s == RED) ? C_RED_EDGE : C_BLUE_EDGE;
    const float k = (scale > 0.1f) ? scale : 1.0f;

    DrawCircle((int)(cx + 2 * k), (int)(cy + 4 * k), 28 * k,
               Color{140,132,120,46});       // lighter soft shadow
    DrawCircle(cx, cy, 28 * k, C_CARD); // white outer rim
    DrawCircle(cx, cy, 26 * k, Fade(fill, 0.92f)); // side colour ring (slightly lighter)
    DrawCircleLines(cx, cy, 26 * k, Fade(edge, 0.9f));

    // Top highlight
    const float R = 26.0f * k;
    for (int yy = (int)(-26 * k); yy < -6 * k; ++yy) {
        float v = R * R - (float)yy * yy;
        if (v < 0) v = 0;
        float half = std::sqrt(v);
        DrawRectangle((int)(cx - half), cy + yy, (int)(half * 2), 1,
                      Fade(C_WHITE, 0.07f));
    }

    // Animal portrait texture (rank 0..7 maps directly to PIECE_FILES index)
    // Scaled to 44*k so ~5px of the side colour ring stays visible
    int idx = static_cast<int>(r);
    if (idx >= 0 && idx < 8 && pieceOK_[idx]) {
        Rectangle src = { 0, 0, (float)PIECE_TEX, (float)PIECE_TEX };
        // Exactly centred: 44*k square with its centre at (cx, cy),
        // so the portrait no longer looks shifted down-right / tilted.
        Rectangle dst = { (float)(cx - 22 * k), (float)(cy - 22 * k),
                          44 * k, 44 * k };
        DrawTexturePro(texPiece_[idx], src, dst, Vector2{0,0}, 0, C_WHITE);
        // v14 Santa hat: same 44*k square as the portrait, hat art only occupies
        // the top of the texture so eyes and muzzle stay visible.
        if (xmasOn_ && hatOK_) {
            Rectangle hsrc = { 0, 0, (float)texHat_.width, (float)texHat_.height };
            DrawTexturePro(texHat_, hsrc, dst, Vector2{0,0}, 0, C_WHITE);
        }
        DrawCircleLines(cx, cy, 23 * k, Fade(C_WHITE, 0.45f)); // thin frame line
    } else {
        std::string lab = pieceLabel(r);
        int fs = (int)(20 * k);
        if (fs < 1) fs = 1;
        int tw = uiTextWidth(lab.c_str(), fs);
        uiText(lab.c_str(), cx - tw / 2, (int)(cy - 12 * k), fs, C_TEXT);
    }

    // Strength number at bottom-right: small cream disc + dark grey text
    const int ox = (int)(19 * k), oy = (int)(19 * k);
    DrawCircle(cx + ox, cy + oy, 9 * k, C_BG);
    DrawCircleLines(cx + ox, cy + oy, 9 * k, Fade(C_FRAME, 0.6f));
    std::string n = rankNumber(r);
    int fs = (int)(11 * k);
    if (fs < 1) fs = 1;
    int nw = uiTextWidth(n.c_str(), fs);
    uiText(n.c_str(), cx + ox - nw / 2, (int)(cy + 14 * k), fs, C_NUM);
}

// ------------------------------------------------------------
//  Presentation animation: compare read-only snapshots of adjacent frames,
//  interpolate the drawing; the Model still owns the pieces, we only add a visual transition.
// ------------------------------------------------------------
void renderer::collectSnapshot(const Board& board, std::vector<PieceSnap>& out) {
    out.clear();
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            piece* p = board.pieceat(x, y); // Model-owned pointer, read-only
            if (!p || !p->isalive()) continue;
            PieceSnap s;
            s.x = x; s.y = y; s.r = p->getrank(); s.s = p->getside();
            out.push_back(s);
        }
    }
}

#ifdef RENDERER_AUDIO_ON
// Pick one of the six short move sounds using only read-only board queries.
// Priority: capture > den coronation > trap > river dash > swimming > grass step.
// This is presentation classification, not rule evaluation: no Model writes.
int renderer::classifyMove(const Board& board, const MoveAnim& an, bool captured) {
    if (captured) return SFX_CAPTURE;                 // short tuned "ao-wu"
    if (board.isden(an.tx, an.ty)) return SFX_DEN;   // "deng deng deng deng" coronation
    if (board.istrap(an.tx, an.ty)) return SFX_TRAP; // metal clamp snap
    // A jump passes over water cells (lion/tiger crossing the river)
    const int dx = an.tx - an.fx, dy = an.ty - an.fy;
    const int steps = (dx ? (dx > 0 ? dx : -dx) : (dy > 0 ? dy : -dy));
    if (steps > 1) {
        const int sx = dx ? (dx > 0 ? 1 : -1) : 0;
        const int sy = dy ? (dy > 0 ? 1 : -1) : 0;
        for (int k = 1; k < steps; ++k)
            if (board.iswater(an.fx + sx * k, an.fy + sy * k)) return SFX_RIVER;
    }
    // The mouse moving into / out of / within water gives a soft paddle sound
    if (board.iswater(an.tx, an.ty) || board.iswater(an.fx, an.fy))
        return SFX_SWIM;
    return SFX_STEP;                                  // bouncy "chu"
}

void renderer::playMoveSfx(int idx) {
    // Christmas terrain has its own sounds; capture / trap / den are shared.
    if (xmasOn_) {
        if (idx == SFX_STEP) idx = SFX_SNOW;
        else if (idx == SFX_SWIM || idx == SFX_RIVER) idx = SFX_ICE;
    }
    if (!audioOK_ || idx < 0 || idx >= SFX_COUNT || !moveSfxOK_[idx]) return;
    PlaySound(moveSfx_[idx]);
}
#endif

void renderer::detectMoves(const Board& board, const std::vector<PieceSnap>& cur) {
#ifndef RENDERER_AUDIO_ON
    (void)board; // Only sound classification reads terrain.
#endif
    if (!snapReady_) { prevSnap_ = cur; snapReady_ = true; return; }

    // Too many differences (load / new game): skip the glide, avoid chaos
    std::size_t changed = 0;
    for (std::size_t i = 0; i < cur.size(); ++i) {
        bool same = false;
        for (std::size_t j = 0; j < prevSnap_.size(); ++j) {
            const PieceSnap& a = prevSnap_[j];
            if (a.r == cur[i].r && a.s == cur[i].s &&
                a.x == cur[i].x && a.y == cur[i].y) { same = true; break; }
        }
        if (!same) ++changed;
    }
    if (changed > 2) { anims_.clear(); prevSnap_ = cur; return; }

    // One piece per rank per side, so (rank, side) is a unique identity key.
    // A shrinking snapshot means a piece was captured this frame.
#ifdef RENDERER_AUDIO_ON
    const bool captured = cur.size() < prevSnap_.size();
#endif
    for (std::size_t i = 0; i < cur.size(); ++i) {
        for (std::size_t j = 0; j < prevSnap_.size(); ++j) {
            const PieceSnap& a = prevSnap_[j];
            const PieceSnap& b = cur[i];
            if (a.r != b.r || a.s != b.s) continue;
            if (a.x == b.x && a.y == b.y) continue;
            bool dup = false;
            for (std::size_t m = 0; m < anims_.size(); ++m)
                if (anims_[m].tx == b.x && anims_[m].ty == b.y) dup = true;
            if (dup) continue;
            MoveAnim an;
            an.fx = a.x; an.fy = a.y; an.tx = b.x; an.ty = b.y;
            an.r = b.r; an.s = b.s; an.t0 = GetTime();
            anims_.push_back(an);
#ifdef RENDERER_AUDIO_ON
            // Play once, at the moment the move is detected (no flash, no teleport)
            playMoveSfx(classifyMove(board, an, captured));
#endif
        }
    }
    prevSnap_ = cur;
}

bool renderer::isAnimatingTo(int x, int y) const {
    for (std::size_t i = 0; i < anims_.size(); ++i)
        if (anims_[i].tx == x && anims_[i].ty == y) return true;
    return false;
}

float renderer::liftOffset() const {
    return 11.0f + static_cast<float>(std::sin(GetTime() * 3.0)) * 2.0f; // breathing float
}

void renderer::drawAnimations() {
    const double now = GetTime();
    const double DUR = 0.34;
    for (std::size_t i = 0; i < anims_.size(); ) {
        const MoveAnim& an = anims_[i];
        double u = (now - an.t0) / DUR;
        if (u >= 1.0) { anims_.erase(anims_.begin() + i); continue; }
        if (u < 0.0) u = 0.0;
        const float e = (float)(u * u * (3.0 - 2.0 * u)); // smoothstep ease in / out
        const float gx = BOARD_X + (an.fx + (an.tx - an.fx) * e) * CELL + CELL / 2.0f;
        const float gy = BOARD_Y + (an.fy + (an.ty - an.fy) * e) * CELL + CELL / 2.0f;
        const float arc = (float)(std::sin(u * 3.14159265) * 16.0); // parabolic arc
        // Ground shadow: the higher the piece, the fainter and smaller the shadow
        DrawCircle((int)gx, (int)(gy + 6.0f), 26.0f - arc * 0.4f,
                   Fade(C_SHADOW, 0.26f * (1.0f - arc / 20.0f)));
        drawPieceBadge((int)gx, (int)(gy - arc), an.r, an.s, 1.06f);
        ++i;
    }
}

// Confetti only: thin ribbons + paper bits slowly falling, swaying, spinning.
// Parameters match .preview/make_confetti.py (36 items, 380x210 centred strip,
// 24 frames x 80ms = 1.92s per loop),
// Fully procedural: no texture, no characters, no Model changes.
void renderer::drawConfetti(float t, float appear) {
    if (appear <= 0.0f) return;
    const float PI = 3.14159265f;
    const int cx = BOARD_X + COLS * CELL / 2;
    const int cy = BOARD_Y + ROWS * CELL / 2;
    // The strip is centred on the board (cx, cy), not a full-width banner
    const float cardX = (float)(cx - CARD_W / 2);
    const float cardY = (float)(cy - CARD_H / 2);
    const float cardW = (float)CARD_W;
    const float cardH = (float)CARD_H;
    const float period = 1.92f;
    const float frame = t / (period / 24.0f); // converted to a GIF frame index

    for (int i = 0; i < CONFETTI_N; ++i) {
        const float ph = (float)i;
        // 2D low-discrepancy sequence (golden ratio family): uncorrelated x/y, even coverage
        const float phaseY = std::fmod(ph * 0.5698402910f, 1.0f) * (cardH + 60.0f);
        const float speed = 3.2f + (i % 5) * 0.55f; // pixels of falling per frame
        float y = std::fmod(phaseY + frame * speed, cardH + 60.0f) - 30.0f;
        // std::fmod is always non-negative here; skip out-of-range items
        if (y < -20.0f || y > cardH + 20.0f) continue;

        const float x0 = 18.0f + std::fmod(ph * 0.7548776662f, 1.0f) * (cardW - 36.0f);
        const float sway = 6.0f + (i % 4) * 3.0f;
        const float x = x0 + sway * std::sin(2.0f * PI * (t / period)
                                            * (1 + (i % 3)) + ph * 0.7f);

        float fade = 1.0f;
        if (y < 26.0f) fade = y / 26.0f < 0.15f ? 0.15f : y / 26.0f;
        else if (y > cardH - 26.0f) {
            float f = (cardH - y) / 26.0f;
            fade = f < 0.15f ? 0.15f : f;
        }
        const Color c = Fade(C_CONF[i % 6], 0.90f * fade * appear);
        const float size = (8.0f + (float)((i * 5) % 7)) * fade;
        // Matches rot/spin in make_confetti.py (-7/+7 plus a small i%3 speed delta)
        const float ang = (float)((i * 37) % 360) * PI / 180.0f
                        + frame * ((i % 2 ? -7.0f : 7.0f) + (float)(i % 3)) * PI / 180.0f;
        const float cs = std::cos(ang), sn = std::sin(ang);

        if (i % 4 != 3) {
            // Thin bent ribbon: two line segments with a slight kink at the end
            Vector2 a = { cardX + x - size * cs, cardY + y - size * sn };
            Vector2 b = { cardX + x + size * cs, cardY + y + size * sn };
            Vector2 m = { cardX + x + size * 0.20f * sn,
                          cardY + y - size * 0.30f * cs };
            const float thick = size * 0.32f < 2.0f ? 2.0f : size * 0.32f;
            DrawLineEx(a, m, thick, c);
            DrawLineEx(m, b, thick, c);
        } else {
            // Small paper square / dot
            if (i % 3 == 0)
                DrawCircle((int)(cardX + x), (int)(cardY + y), size * 0.30f, c);
            else
                DrawRectangle((int)(cardX + x - size * 0.35f),
                              (int)(cardY + y - size * 0.25f),
                              (int)(size * 0.70f), (int)(size * 0.50f), c);
        }
    }

    // Fine sparkles: fixed positions, per-frame blink + size breathing, fill the strip.
    // Matches sparkles in make_confetti.py, drawn above the confetti.
    for (int k = 0; k < 14; ++k) {
        const float sx = 24.0f + std::fmod((float)k * 0.7548776662f, 1.0f) * (cardW - 48.0f);
        const float sy = 20.0f + std::fmod((float)k * 0.5698402910f, 1.0f) * (cardH - 40.0f);
        const float blink = 0.5f + 0.5f * std::sin(2.0f * PI *
            (t / period * (1 + k % 3) + (float)k * 0.37f));
        const float r = 1.0f + (float)(k % 3) * 0.6f + blink * 0.8f;
        const Color sc = (k % 3 == 0) ? C_SPARK : C_CONF[(k + 2) % 6];
        DrawCircle((int)(cardX + sx), (int)(cardY + sy), r,
                   Fade(sc, (0.20f + 0.45f * blink) * appear));
    }
}

// Victory entrance: detect the moment isover() flips from false to true,
// then display only (card shadow / outline / corner stars / text rules / halos / dots /
// falling confetti / sparkles / text pop-in),
// and play the victory tune once; no Model changes at any point.
void renderer::drawWinOverlay(const Game& game) {
    if (!game.isover()) { wasOver_ = false; return; }
    const double now = GetTime();
    if (!wasOver_) {
        overT0_ = now;
        wasOver_ = true;
#ifdef RENDERER_AUDIO_ON
        if (sfxOK_) PlaySound(winSfx_); // played once, at the moment of victory
#endif
    }

    float u = (float)((now - overT0_) / 0.65);
    if (u > 1.0f) u = 1.0f;
    const float e = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);  // easeOutCubic
    const float t = (float)(now - overT0_); // time relative to the celebration start
    const int cx = BOARD_X + COLS * CELL / 2;
    const int cy = BOARD_Y + ROWS * CELL / 2;

    Color accent = C_GOLD;
    if (game.getstate() == RED_WIN)       accent = C_RED;
    else if (game.getstate() == BLUE_WIN) accent = C_BLUE;

    // Rounded cream card: widened centred strip (380x210, same as confetti.gif),
    // replacing the old 480x184 full-width banner; focus sits at board centre
    Rectangle card = { (float)(cx - CARD_W / 2), (float)(cy - CARD_H / 2),
                       (float)CARD_W, (float)CARD_H };
    // Soft shadow makes the card float
    Rectangle shadow = { card.x + 4, card.y + 8, (float)CARD_W, (float)CARD_H };
    DrawRectangleRounded(shadow, 0.10f, 8, Fade(C_SHADOW, 0.14f * e));
    // Thin outline: a slightly larger rounded rect in the winner colour leaves a 3px edge
    Rectangle outline = { card.x - 3, card.y - 3,
                          (float)(CARD_W + 6), (float)(CARD_H + 6) };
    DrawRectangleRounded(outline, 0.10f, 8, Fade(accent, 0.42f * e));
    DrawRectangleRounded(card, 0.10f, 8, Fade(C_CARD, 0.95f * e));
    // Three concentric halos: inner is the entrance ring end, outer two are fainter
    DrawCircleLines(cx, cy, 40 + e * 170,
                    Fade(accent, 0.45f * (1.0f - e) + 0.12f));
    DrawCircleLines(cx, cy, 236, Fade(accent, 0.10f * e));
    DrawCircleLines(cx, cy, 252, Fade(accent, 0.06f * e));

    // Four small diamonds + centre highlights fill the card corners
    const float co[4][2] = {
        { card.x + 20,              card.y + 20              },
        { card.x + CARD_W - 20,     card.y + 20              },
        { card.x + 20,              card.y + CARD_H - 20     },
        { card.x + CARD_W - 20,     card.y + CARD_H - 20     }
    };
    for (int i = 0; i < 4; ++i) {
        Vector2 p = { co[i][0], co[i][1] };
        DrawPoly(p, 4, 3.5f, 0.0f, Fade(accent, 0.60f * e));
        DrawCircle((int)p.x, (int)p.y, 1.0f, Fade(C_WHITE, 0.75f * e));
    }
    // A thin rule above and below the text + end dots + a centre star
    for (int s = -1; s <= 1; s += 2) {
        const int yy = cy + s * 62;
        DrawLine(cx - 50, yy, cx + 50, yy, Fade(accent, 0.35f * e));
        DrawCircle(cx - 56, yy, 1.5f, Fade(accent, 0.45f * e));
        DrawCircle(cx + 56, yy, 1.5f, Fade(accent, 0.45f * e));
        Vector2 sp = { (float)cx, (float)yy };
        DrawPoly(sp, 4, 3.0f, 0.0f, Fade(accent, 0.55f * e));
    }

    // Slowly rising soft dots (pure decoration), spread along the strip width
    for (int i = 0; i < 10; ++i) {
        const float ph = (float)(now * 0.45 + i * 0.37);
        const float fx = cx + (float)std::sin(i * 2.4 + ph) * (46 + (i % 3) * 24);
        const float fy = cy + 70 - (ph - (float)std::floor(ph)) * 140;
        DrawCircle((int)fx, (int)fy, 3.0f + (float)(i % 2),
                   Fade((i % 2) ? accent : C_GOLD, 0.55f * e));
    }

    // Confetti only: low-saturation ribbons + bits slowly fall and spin, no characters
    drawConfetti(t, e);

    // Text is drawn last so confetti never covers it; vertically centred,
    // over a translucent cream capsule so the focus is exactly centred
    const std::string state = stateText(game.getstate());
    const int fs = (int)(20 + 26 * e);
    const int tw = uiTextWidth(state.c_str(), fs);
    Rectangle cap = { (float)(cx - tw / 2 - 14), (float)(cy - fs / 2 - 10),
                      (float)(tw + 28), (float)(fs + 20) };
    DrawRectangleRounded(cap, 0.35f, 8, Fade(C_CARD, 0.86f * e));
    uiText(state.c_str(), cx - tw / 2, cy - fs / 2, fs, C_TEXT);
}
#endif

void renderer::drawPieces(const Board& board) {
#ifndef RENDERER_USE_RAYLIB
    ensureConsoleGrid();
#endif
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            // Model-owned pointer, read-only here; never delete it / change state
            piece* p = board.pieceat(x, y);
            if (!p || !p->isalive()) continue;
#ifdef RENDERER_USE_RAYLIB
            int px, py;
            cellToPixel(x, y, px, py);
            // A piece flying into this cell is drawn by drawAnimations (no double image)
            if (isAnimatingTo(x, y)) continue;
            const int cx = px + CELL / 2, cy = py + CELL / 2;

            // Selected piece "lifted up": ground shadow + gold halo + rise/scale + breathing float
            if (hasSelection_ && x == selX_ && y == selY_) {
                const float L = liftOffset();
                DrawCircle(cx + 2, cy + 4, 26, Fade(C_SHADOW, 0.30f));
                DrawCircle(cx, cy, 33, Fade(C_SEL, 0.10f));
                DrawCircleLines(cx, cy, 30, Fade(C_SEL, 0.65f));
                drawPieceBadge(cx, (int)(cy - L), p->getrank(), p->getside(), 1.12f);
            } else {
                drawPieceBadge(cx, cy, p->getrank(), p->getside());
            }
#else
            consoleGrid_[y][x] = pad7((p->getside() == RED ? "R-" : "B-") +
                                      pieceLabel(p->getrank()) + rankNumber(p->getrank()));
#endif
        }
    }
}

// ============================================================
//  drawSelection - highlighting (no rule evaluation)
// ============================================================
void renderer::drawSelection(const Board& board, int x, int y) {
    const std::vector<std::pair<int, int> > empty;
    drawSelection(board, x, y, empty);
}

void renderer::drawSelection(const Board& board, int x, int y,
                             const std::vector<std::pair<int, int> >& legalTargets) {
    (void)board;   // Coordinates only: the View does not read the Model here
#ifdef RENDERER_USE_RAYLIB
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(GetTime() * 3.4));
    // Legal target cells (computed by the Controller, drawn by the View):
    //   soft green frame + dot = empty move; clay-orange double ring + threat ring = capture.
    // "Can capture" only looks up the capTargets_ display copy; the View judges no rules.
    for (std::size_t i = 0; i < legalTargets.size(); ++i) {
        int tx = legalTargets[i].first, ty = legalTargets[i].second;
        if (tx < 0 || tx >= COLS || ty < 0 || ty >= ROWS) continue;
        int px, py;
        cellToPixel(tx, ty, px, py);
        const int cx = px + CELL / 2, cy = py + CELL / 2;
        bool cap = false;
        for (std::size_t c = 0; c < capTargets_.size(); ++c)
            if (capTargets_[c].first == tx && capTargets_[c].second == ty) { cap = true; break; }
        const Color capCol = {198,120,104,255};
        Rectangle cellR = { (float)(px + 3), (float)(py + 3),
                            (float)(CELL - 6), (float)(CELL - 6) };
        if (!cap) {
            DrawRectangle(px + 3, py + 3, CELL - 6, CELL - 6,
                          Fade(C_MOVE, 0.16f + pulse * 0.07f));
            // Cream + sage double frame stays visible on the green grass texture
            DrawRectangleLinesEx(cellR, 3.0f, Fade(C_WHITE, 0.85f));
            Rectangle inner = { (float)(px + 5), (float)(py + 5),
                                (float)(CELL - 10), (float)(CELL - 10) };
            DrawRectangleLinesEx(inner, 2.0f, Fade(C_MOVE, 0.85f));
            DrawCircleLines(cx, cy, 9 + pulse * 2, Fade(C_WHITE, 0.75f));
            DrawCircle(cx, cy, 7, C_MOVE);
        } else {
            // Double ring frames the enemy piece, centre stays clear of the portrait
            DrawRectangleLinesEx(cellR, 2.0f, Fade(capCol, 0.80f));
            DrawCircleLines(cx, cy, 26 + pulse * 1.5f, Fade(capCol, 0.92f));
            DrawCircleLines(cx, cy, 30 + pulse * 2.0f, Fade(C_WHITE, 0.65f));
            for (int k = 0; k < 16; ++k) { // slowly rotating dotted threat ring
                const float a = k * 3.14159265f / 8.0f + static_cast<float>(GetTime()) * 0.25f;
                DrawCircle((int)(cx + 34 * std::cos(a)), (int)(cy + 34 * std::sin(a)),
                           1.4f, Fade(capCol, 0.75f));
            }
            DrawCircle(px + CELL - 10, py + 10, 4, capCol); // small top-right corner mark
        }
    }
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    int px, py;
    cellToPixel(x, y, px, py);
    // Selected cell: breathing gold halo + frame, paired with the lifted piece
    DrawCircleLines(px + CELL / 2, py + CELL / 2, 30 + pulse * 3,
                    Fade(C_SEL, 0.35f));
    Rectangle r = { (float)(px + 2), (float)(py + 2),
                    (float)(CELL - 4), (float)(CELL - 4) };
    DrawRectangleLinesEx(r, 3.0f, C_SEL);
#else
    ensureConsoleGrid();
    for (std::size_t i = 0; i < legalTargets.size(); ++i) {
        int tx = legalTargets[i].first, ty = legalTargets[i].second;
        if (!inBounds(tx, ty)) continue;
        bool cap = false;
        for (std::size_t c = 0; c < capTargets_.size(); ++c)
            if (capTargets_[c].first == tx && capTargets_[c].second == ty) { cap = true; break; }
        // + = empty move, * = capturable (matching the two graphical colours)
        consoleGrid_[ty][tx] = pad7((cap ? "*" : "+") + trim7(consoleGrid_[ty][tx]));
    }
    if (inBounds(x, y))
        consoleGrid_[y][x] = pad7("[" + trim7(consoleGrid_[y][x]) + "]");
#endif
}

// Compatibility overload drawSelection(const Cell&) from the detailed PDF
void renderer::drawSelection(const Cell& cell) {
    if (!cell.p || !cell.p->isalive()) return;
    const int x = cell.p->getx(), y = cell.p->gety();
#ifdef RENDERER_USE_RAYLIB
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    int px, py;
    cellToPixel(x, y, px, py);
    Rectangle r = { (float)(px + 2), (float)(py + 2),
                    (float)(CELL - 4), (float)(CELL - 4) };
    DrawRectangleLinesEx(r, 3.0f, C_SEL);
#else
    ensureConsoleGrid();
    if (inBounds(x, y))
        consoleGrid_[y][x] = pad7("[" + trim7(consoleGrid_[y][x]) + "]");
#endif
}

// ============================================================
//  Status-panel buttons (English only; hit tests are the hit* functions)
// ============================================================
#ifdef RENDERER_USE_RAYLIB
void renderer::drawStatusButtons() {
    for (int i = 0; i < 5; ++i) {
        const StatusButton& b = STATUS_BTNS[i];
        const bool hover    = inButton(b, mouseX_, mouseY_);
        const bool disabled = (i == SB_UNDO && !canUndo_);
        const bool active   = (i == SB_AI && aiMode_);

        Rectangle shadow = { (float)(b.x + 2), (float)(b.y + 4),
                             (float)b.w, (float)b.h };
        DrawRectangleRounded(shadow, 0.28f, 8, Fade(C_SHADOW, 0.30f));
        Rectangle r = { (float)b.x, (float)b.y, (float)b.w, (float)b.h };
        Color fill = (i == SB_RESTART) ? C_GOLD : (active ? C_BLUE : C_HEAD);
        DrawRectangleRounded(r, 0.28f, 8,
                             Fade(fill, disabled ? 0.28f : (hover ? 0.92f : 0.62f)));
        drawButtonSkin(b.x, b.y, b.w, b.h,
                       hover && IsMouseButtonDown(MOUSE_LEFT_BUTTON), shopSkinOn_);
        if (disabled) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_CARD,.50f));
        else if (active) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_BLUE,.20f));
        DrawRectangleRoundedLines(r, 0.28f, 8,
                                  Fade(C_WHITE, disabled ? 0.35f : (hover ? 0.95f : 0.72f)));

        const int pressOffset = hover && IsMouseButtonDown(MOUSE_LEFT_BUTTON) ? 2 : 0;
        pixelTextCenter(b.label, b.x + b.w / 2,
                        b.y + (b.h - 14) / 2 + pressOffset, 2,
                        disabled ? Fade(C_TEXT, 0.45f) : C_TEXT);

        // Keyboard shortcut corner badge (matches GameController::HOTKEYS).
        // Same pixel font and warm palette; no layout or style change.
        static const char* KEY_HINT[5] = { "S", "L", "R", "U", "N" };
        pixelText(KEY_HINT[i], b.x + b.w - 9, b.y + 3, 1,
                  Fade(C_TEXT, disabled ? 0.30f : 0.62f));

    }
}
#endif

// ============================================================
//  Christmas shop strip (bottom of window, English only, display only)
//  Points / unlock / equipped come from setshopinfo(); the View only draws.
// ============================================================
#ifdef RENDERER_USE_RAYLIB
void renderer::drawShopBar() {
    const bool cold = shopSkinOn_;
    const Color bg   = cold ? Color{224,238,246,255} : Color{240,236,226,255};
    const Color edge = cold ? Color{164,196,216,255} : C_LINE;
    const Color lab  = {162,151,138,255};

    Rectangle shadow = { (float)(SHOP_X + 3), (float)(SHOP_Y + 5),
                         (float)SHOP_W, (float)SHOP_H };
    DrawRectangleRounded(shadow, 0.06f, 10, Fade(C_SHADOW, 0.25f));
    Rectangle bar = { (float)SHOP_X, (float)SHOP_Y,
                      (float)SHOP_W, (float)SHOP_H };
    DrawRectangleRounded(bar, 0.06f, 10, bg);
    DrawRectangleRoundedLines(bar, 0.06f, 10, edge);

    uiText("CHRISTMAS SHOP", SHOP_X + 20, SHOP_Y + 14, 20, C_TEXT);
    uiText("PLAY 3 GAMES TO UNLOCK THE CHRISTMAS SKIN",
             SHOP_X + 20, SHOP_Y + 42, 14, lab);

    // Points and three progress dots (pure display copies)
    uiText("POINTS", SHOP_X + 20, SHOP_Y + 80, 14, lab);
    const std::string pts = std::to_string(shopPoints_) + " / " +
                            std::to_string(SHOP_COST);
    uiText(pts.c_str(), SHOP_X + 20, SHOP_Y + 100, 24, C_TEXT);
    for (int i = 0; i < SHOP_COST; ++i) {
        const int dx = SHOP_X + 150 + i * 30;
        const int dy = SHOP_Y + 112;
        if (i < shopPoints_) DrawCircle(dx, dy, 9.0f, cold ? C_BLUE : C_GOLD);
        DrawCircleLines(dx, dy, 9, Fade(C_WHITE, 0.90f));
    }

    // Skin status line
    const char* skin = shopSkinOn_
                     ? "SKIN: CHRISTMAS (SNOW / ICE / SANTA HAT)"
                     : "SKIN: NORMAL";
    uiText(skin, SHOP_X + 290, SHOP_Y + 94, 16, C_TEXT);
    uiText(shopUnlocked_ ? "UNLOCKED - TOGGLE WITH SKIN"
                           : "LOCKED - REDEEM AT 3 POINTS",
             SHOP_X + 290, SHOP_Y + 118, 13, lab);

    // REDEEM / SKIN buttons. hitRedeemButton / hitSkinButton are the hit tests.
    const StatusButton btns[2] = { SHOP_REDEEM, SHOP_SKIN };
    for (int i = 0; i < 2; ++i) {
        const StatusButton& b = btns[i];
        const bool hover    = inButton(b, mouseX_, mouseY_);
        const bool disabled = (i == 0) ? (shopUnlocked_ || shopPoints_ < SHOP_COST)
                                       : !shopUnlocked_;
        const std::string caption = (i == 1 && shopUnlocked_)
                                  ? (shopSkinOn_ ? "SKIN OFF" : "SKIN ON") : b.label;
        Rectangle r = { (float)b.x, (float)b.y, (float)b.w, (float)b.h };
        const Color fill = (i == 0) ? C_GOLD : (cold ? C_BLUE : C_HEAD);
        drawButtonSkin(b.x, b.y, b.w, b.h,
                       !disabled && hover && IsMouseButtonDown(MOUSE_LEFT_BUTTON), shopSkinOn_);
        if (disabled) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_CARD,.60f));
        else if (hover) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_WHITE,.13f));
        DrawRectangleRoundedLines(r, 0.28f, 8,
                                  Fade(C_WHITE, disabled ? 0.35f : 0.72f));
        pixelTextCenter(caption.c_str(), b.x + b.w / 2,
                        b.y + (b.h - 14) / 2, 2,
                        disabled ? Fade(C_TEXT, 0.45f) : C_TEXT);
        if (i == 1 && !disabled)
            pixelText("X", b.x + b.w - 9, b.y + 3, 1, Fade(C_TEXT, 0.62f));
    }

    // A few faint snow dots when equipped (decoration only, no animation state)
    if (cold) {
        for (int i = 0; i < 12; ++i)
            DrawCircle(SHOP_X + 40 + (i * 83) % 880,
                       SHOP_Y + 12 + (i * 37) % 120, 2.0f,
                       Fade(C_WHITE, 0.80f));
    }
}
#endif

// ============================================================
//  v19 skill visualization: read-only effects and status card
// ============================================================
#ifdef RENDERER_USE_RAYLIB
// A soft current over the river. The paths follow the Model's direction,
// stay behind the pieces and never participate in movement or input.
void renderer::drawWindEffect(const Game& game) {
    if (!skillMode_) return;
#ifdef RENDERER_HAS_SKILLS
    const windstate& wind = game.getskill().getwind();
    if (wind.dir_ == WIND_CALM) return;
    (void)game.getboard();

    const float time = static_cast<float>(GetTime());
    const float dx = wind.dir_ == WIND_EAST ? 1.0f
                   : wind.dir_ == WIND_WEST ? -1.0f : 0.0f;
    const float dy = wind.dir_ == WIND_SOUTH ? 1.0f
                   : wind.dir_ == WIND_NORTH ? -1.0f : 0.0f;
    // Perpendicular unit vector; "v" offsets measure along it.
    const float nx = -dy, ny = dx;
    const bool horiz = (dx != 0.0f);
    const Color white = {255,255,255,255};

    // Style B: razor-straight ultra-thin speed lines travelling in staggered
    // bundles (one long line + one shorter parallel companion line). Pure
    // straight translation along (dx, dy): no curves, no bending, no sway.
    // Scissored strictly to the two 2x3 water lakes so the water texture's
    // ripples stay untouched and wind never draws over land.
    const int lakeCols[2] = {1, 4};
    for (int li = 0; li < 2; ++li) {
        const int lx = BOARD_X + lakeCols[li] * CELL;
        const int ly = BOARD_Y + 3 * CELL;
        const int lw = 2 * CELL;
        const int lh = 3 * CELL;
        BeginScissorMode(lx, ly, lw, lh);

        const float span = horiz ? static_cast<float>(lw) : static_cast<float>(lh);
        const float perp = horiz ? static_cast<float>(lh) : static_cast<float>(lw);
        const int count = 9;
        const float margin = 18.0f;

        for (int i = 0; i < count; ++i) {
            const float vFrac = (static_cast<float>(i) + 0.5f) / count;
            const float v = margin + vFrac * (perp - 2.0f * margin);

            const float lenRnd = std::fmod(static_cast<float>(i * 29 + li * 17), 27.0f) / 27.0f;
            const float spdRnd = std::fmod(static_cast<float>(i * 19 + li * 11), 25.0f) / 25.0f;
            const float len = 88.0f + lenRnd * 44.0f;
            const float speed = 245.0f + spdRnd * 50.0f;
            const float cycle = span + 2.0f * len + 80.0f;
            const float phaseSeed = std::fmod(static_cast<float>(i * 53 + li * 31), 101.0f) / 101.0f * cycle;
            const float p = std::fmod(phaseSeed + time * speed, cycle);
            const float uHead = p - len - 35.0f;
            const float uTail = uHead - len;

            // Smooth fade-in / fade-out right at the river banks.
            float edgeA = (std::min)(uHead + 10.0f, span - uTail + 10.0f) / 22.0f;
            edgeA = std::max(0.0f, std::min(1.0f, edgeA));
            if (edgeA <= 0.01f) continue;

            auto mapUV = [&](float u, float vv) -> Vector2 {
                if (dx > 0.0f)  return {lx + u,        ly + vv};
                if (dx < 0.0f)  return {lx + lw - u,   ly + vv};
                if (dy > 0.0f)  return {lx + vv,       ly + u};
                return               {lx + vv,       ly + lh - u};
            };

            // Primary crisp straight line.
            const Vector2 a1 = mapUV(uTail, v), b1p = mapUV(uHead, v);
            DrawLineEx(a1, b1p, 6.6f, Fade(Color{215,246,255,255}, 0.34f * edgeA));
            DrawLineEx(a1, b1p, 2.3f, Fade(white, 1.0f * edgeA));

            // Shorter parallel companion line in the same bundle.
            const float len2 = len * 0.60f;
            const float uH2 = uHead - len * 0.16f;
            const float uT2 = uH2 - len2;
            const float v2 = std::max(8.0f, std::min(perp - 8.0f,
                v + (vFrac > 0.5f ? -8.0f : 8.0f)));
            const Vector2 a2 = mapUV(uT2, v2), b2p = mapUV(uH2, v2);
            DrawLineEx(a2, b2p, 5.6f, Fade(Color{215,246,255,255}, 0.28f * edgeA));
            DrawLineEx(a2, b2p, 2.0f, Fade(white, 0.95f * edgeA));
        }
        EndScissorMode();
    }

    // High-clarity wind direction badge: deep-teal pill, bright rim, drop shadow,
    // vector direction arrow icon and clean Segoe UI bold direction name.
    const char* dirWord = wind.dir_ == WIND_EAST ? "EAST"
                        : wind.dir_ == WIND_WEST ? "WEST"
                        : wind.dir_ == WIND_SOUTH ? "SOUTH" : "NORTH";
    UiFonts& uf = uiFonts();
    const Font fBold  = uf.bold.texture.id ? uf.bold : GetFontDefault();
    const float smallSize = 13.5f, boldSize = 21.0f;
    const Vector2 szSmall = MeasureTextEx(fBold, "WIND", smallSize, 0.8f);
    const Vector2 szDir   = MeasureTextEx(fBold, dirWord, boldSize, 0.7f);

    const float iconBox = 28.0f, gapIcon = 11.0f, gapTxt = 8.0f;
    const float contentW = iconBox + gapIcon + szSmall.x + gapTxt + szDir.x;
    const float pillW = contentW + 30.0f, pillH = 43.0f;
    const float bx = BOARD_X + COLS * CELL * 0.5f;
    const float by = BOARD_Y + 4 * CELL - 16;
    Rectangle pill = {bx - pillW * 0.5f, by - pillH * 0.5f, pillW, pillH};

    // Soft drop shadow and crisp light rim.
    DrawRectangleRounded(Rectangle{pill.x + 2, pill.y + 4, pill.width, pill.height},
                         0.5f, 16, Fade(Color{22,52,70,255}, 0.32f));
    DrawRectangleRounded(pill, 0.5f, 16, Color{236,250,255,255});
    Rectangle inner = {pill.x + 2.5f, pill.y + 2.5f, pill.width - 5.0f, pill.height - 5.0f};
    DrawRectangleRounded(inner, 0.5f, 16, Color{26,82,108,255});

    // Solid-triangle direction arrow in a compass disc, pointing along (dx, dy).
    // For EAST (dx=+1, dy=0) tip is strictly to the right of the base.
    const float ax = pill.x + 17.0f + iconBox * 0.5f - 3.0f;
    const float ay = by;
    DrawCircleV(Vector2{ax, ay}, 13.0f, Color{52,120,148,255});
    const Vector2 tip   = {ax + dx * 9.5f, ay + dy * 9.5f};
    const Vector2 tailA = {ax - dx * 8.0f, ay - dy * 8.0f};
    const Vector2 shaftEnd = {ax + dx * 2.0f, ay + dy * 2.0f};
    const Vector2 b1    = {ax + dx * 1.0f + nx * 6.8f, ay + dy * 1.0f + ny * 6.8f};
    const Vector2 b2    = {ax + dx * 1.0f - nx * 6.8f, ay + dy * 1.0f - ny * 6.8f};
    const Color arrowC  = {196,243,255,255};
    DrawLineEx(tailA, shaftEnd, 3.4f, arrowC);
    DrawTriangle(tip, b2, b1, arrowC);

    const float tx = ax + iconBox * 0.5f + gapIcon - 4.0f;
    const Color smallC = {168,230,255,255};
    DrawTextEx(fBold, "WIND", Vector2{tx, by - szSmall.y * 0.5f - 0.5f},
               smallSize, 0.8f, smallC);
    DrawTextEx(fBold, dirWord, Vector2{tx + szSmall.x + gapTxt, by - szDir.y * 0.5f - 1.0f},
               boldSize, 0.7f, white);
#else
    (void)game;
#endif
}

// A transparent dome surrounding the animal, with a bright rim and a small
// shield crest. It deliberately sits above the portrait rather than in a corner.
void renderer::drawShieldShell(int cx, int cy, float scale) {
    const float k = scale > 0.1f ? scale : 1.0f;
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(GetTime() * 2.6));
    const float r = (31.5f + pulse * 0.8f) * k;
    const Color rim = {238,184,59,255};
    const Color light = {255,238,155,255};
    DrawCircle(cx, cy + 1, r + 3.0f * k, Fade(Color{153,110,35,255}, 0.14f));
    DrawCircle(cx, cy, r, Fade(Color{255,213,87,255}, 0.17f + pulse * 0.055f));
    DrawRing(Vector2{(float)cx, (float)cy}, r - 2.6f * k, r, 0, 360, 64,
             Fade(rim, 0.86f));
    DrawRing(Vector2{(float)cx, (float)cy}, r + 1.0f * k, r + 2.1f * k,
             0, 360, 64, Fade(light, 0.76f));
    DrawRing(Vector2{(float)cx, (float)cy}, r - 1.0f * k, r + 0.3f * k,
             205, 308, 28, Fade(Color{255,252,218,255}, 0.96f));
    DrawRing(Vector2{(float)cx, (float)cy}, r - 4.2f * k, r - 2.7f * k,
             218, 267, 18, Fade(C_WHITE, 0.56f));
    // A few square glints keep the dome in the same pixel-art language.
    DrawRectangle(static_cast<int>(cx - 22 * k), static_cast<int>(cy - 23 * k),
                  3, 3, Fade(C_WHITE, 0.90f));
    DrawRectangle(static_cast<int>(cx + 19 * k), static_cast<int>(cy - 16 * k),
                  2, 4, Fade(light, 0.90f));
    const int sx = cx + static_cast<int>(23 * k), sy = cy - static_cast<int>(24 * k);
    DrawRectangle(sx - 7, sy - 6, 14, 11, Fade(rim, 0.96f));
    DrawRectangle(sx - 5, sy + 5, 10, 3, Fade(rim, 0.96f));
    DrawRectangle(sx - 3, sy + 8, 6, 3, Fade(rim, 0.96f));
    DrawRectangle(sx - 1, sy + 11, 2, 2, Fade(rim, 0.96f));
    DrawRectangle(sx - 4, sy - 3, 8, 7, light);
    DrawRectangle(sx - 2, sy + 4, 4, 3, light);
    DrawRectangle(sx - 2, sy - 2, 2, 4, Fade(C_WHITE, 0.90f));
}

void renderer::drawSkillOverlay(const Game& game) {
    if (!skillMode_) return;
    const Board& b = game.getboard();
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(GetTime() * 5.0));
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            const piece* p = b.pieceat(x, y);
            if (!p || !p->isalive()) continue;
            bool shield = false;
            int bonus = 0;
#ifdef RENDERER_HAS_SKILLS
            const skill& sk = game.getskill();
            shield = sk.immune(*p);
            bonus = sk.bonus(*p);
#endif
            int px, py;
            cellToPixel(x, y, px, py);
            const int cy = (hasSelection_ && selX_ == x && selY_ == y)
                         ? py + CELL / 2 - static_cast<int>(liftOffset()) : py + CELL / 2;
            if (shield) drawShieldShell(px + CELL / 2, cy,
                                        hasSelection_ && selX_ == x && selY_ == y ? 1.12f : 1.0f);
            if (bonus > 0) {
                const std::string text = "+" + std::to_string(bonus);
                const int bw = pixelTextWidth(text.c_str(), 1) + 8;
                const int bx = px + CELL - 14 - bw, by = cy - 34;
                DrawRectangle(bx + 1, by + 2, bw, 16, Fade(C_SHADOW, 0.36f));
                DrawRectangle(bx, by, bw, 16, C_CARD);
                DrawRectangle(bx + 2, by + 2, bw - 4, 12, Color{238,190,109,255});
                pixelTextCenter(text.c_str(), bx + bw / 2, by + 4, 1, C_TEXT);
            }
            if (skillArmed_ > 0 && p->getside() == game.getcurrentside()) {
                const Color aim = (skillArmed_ == 1) ? Color{221,184,105,255}
                                                    : Color{213,137,101,255};
                Rectangle ring = { (float)(px + 3), (float)(py + 3),
                                   (float)(CELL - 6), (float)(CELL - 6) };
                DrawRectangleLinesEx(ring, 2.0f, Fade(aim, 0.48f + pulse * 0.34f));
                // A small centre dot distinguishes skill aiming from normal selection.
                DrawCircle(px + CELL / 2, py + CELL - 8, 2.0f, aim);
            }
        }
    }
}

void renderer::drawSkillStatus(const Game& game) {
    const int x = PANEL_X + 18, y = BOARD_Y + 148, w = PANEL_W - 36;
    const Color lab = {146,137,125,255};
    if (!skillMode_) {
        Rectangle card = { (float)x, (float)y, (float)w, 139.0f };
        DrawRectangleRounded(card, 0.06f, 6, Color{250,247,239,255});
        DrawRectangleRoundedLines(card, 0.06f, 6, C_LINE);
        pixelTextCenter("CLASSIC RULES", x + w / 2, y + 29, 2, C_TEXT);
        pixelTextCenter("STANDARD JUNGLE CHESS", x + w / 2, y + 62, 1, lab);
        pixelTextCenter("NO SKILLS OR WIND EFFECTS", x + w / 2, y + 85, 1, lab);
        pixelTextCenter("BACK TO RULE PICKER NEXT GAME", x + w / 2, y + 116, 1, lab);
        return;
    }
    const Color edge = {224,211,184,255};
    const Color fill = {251,247,234,255};
    Rectangle card = { (float)x, (float)y, (float)w, 139.0f };
    DrawRectangleRounded(card, 0.06f, 6, fill);
    DrawRectangleRoundedLines(card, 0.06f, 6, edge);
    // v23/v25: unmistakably clickable raised skill buttons. The action arm,
    // legality, cost and cast live in Controller/Model, never here;
    // skillArmed_ == 1/2 highlights the armed button.
    // VS COMPUTER: only the human side (RED) gets buttons.
    // TWO PLAYERS: RED and BLUE each get their own SHIELD / POWER pair.
    pixelText("SKILLS LEFT (3 EACH)", x + 10, y + 6, 1, lab);
    const char* skillKeys[2] = { "1", "2" };
    auto drawSkillButton = [this](const StatusButton& b, int left,
                                  bool disabled, bool active, const char* key) {
        const bool hover  = inButton(b, mouseX_, mouseY_);
        const bool held   = hover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        const int dx = (!disabled && held) ? 1 : 0;
        const int dy = (!disabled && held) ? 2 : 0;

        DrawRectangleRounded(
            Rectangle{ (float)(b.x + 2), (float)(b.y + 3), (float)b.w, (float)b.h },
            0.28f, 8, Fade(C_SHADOW, 0.32f));
        Rectangle r = { (float)(b.x + dx), (float)(b.y + dy),
                        (float)b.w, (float)b.h };
        const Color fill = active ? C_GOLD : C_HEAD;
        DrawRectangleRounded(r, 0.28f, 8,
                             Fade(fill, disabled ? 0.28f : (hover ? 0.95f : 0.78f)));
        drawButtonSkin(b.x + dx, b.y + dy, b.w, b.h, !disabled && held, shopSkinOn_);
        if (disabled) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_CARD, .50f));
        else if (active) DrawRectangle(b.x, b.y, b.w, b.h, Fade(C_GOLD, .22f));
        DrawRectangleRoundedLines(r, 0.28f, 8,
                                  Fade(C_WHITE, disabled ? 0.35f : (hover ? 0.98f : 0.78f)));

        const std::string caption = active ? std::string(b.label) + " ON"
                                           : std::string(b.label);
        pixelTextCenter(caption.c_str(), b.x + b.w / 2,
                        b.y + (b.h - 14) / 2 + dy, 2,
                        disabled ? Fade(C_TEXT, 0.45f) : C_TEXT);
        if (left >= 0) {
            const std::string cnt = std::string("x") + std::to_string(left);
            pixelText(cnt.c_str(), b.x + 3, b.y + 2, 1,
                      disabled ? C_MUTED : Fade(C_TEXT, 0.85f));
        }
        pixelText(key, b.x + b.w - 8, b.y + 2, 1, Fade(C_TEXT, 0.72f));
    };

#ifdef RENDERER_HAS_SKILLS
    int left[2][2] = { {-1, -1}, {-1, -1} };
    left[RED][0]  = game.usesleft(RED, SKILL_SHIELD);
    left[RED][1]  = game.usesleft(RED, SKILL_POWER);
    left[BLUE][0] = game.usesleft(BLUE, SKILL_SHIELD);
    left[BLUE][1] = game.usesleft(BLUE, SKILL_POWER);
#endif
    if (aiMode_) {
        const StatusButton btns[2] = { SHIELD_BTN, POWER_BTN };
        for (int i = 0; i < 2; ++i) {
            const bool disabled = (left[RED][i] == 0) || (game.getcurrentside() != RED);
            drawSkillButton(btns[i], left[RED][i], disabled,
                            (skillArmed_ == i + 1), skillKeys[i]);
        }
    } else {
        const StatusButton btns[2][2] = {
            { RED_SHIELD_BTN,  RED_POWER_BTN  },
            { BLUE_SHIELD_BTN, BLUE_POWER_BTN }
        };
        const int labelX[2] = { x + 8, x + 4 };
        const int labelY[2] = { y + 26, y + 54 };
        const Color sideColor[2] = { Color{174,112,102,255}, Color{101,145,173,255} };
        const char* sideLabel[2] = { "RED", "BLUE" };
        for (int side = 0; side < 2; ++side) {
            pixelText(sideLabel[side], labelX[side], labelY[side], 1, sideColor[side]);
            for (int i = 0; i < 2; ++i) {
                const bool disabled = (left[side][i] == 0) ||
                                      (game.getcurrentside() != side);
                drawSkillButton(btns[side][i], left[side][i], disabled,
                                (skillArmed_ == i + 1 && game.getcurrentside() == side),
                                skillKeys[i]);
            }
        }
    }

    const int cy = y + 51;
    if (aiMode_) {
        DrawRectangle(x + 92, cy - 8, 1, 27, edge);
        pixelText("R", x + 13, cy, 2, Color{174,112,102,255});
        pixelText("B", x + 167, cy, 2, Color{101,145,173,255});
    }
#ifdef RENDERER_HAS_SKILLS
    // 人机模式用这一行紧凑显示 R/B 双方计数；双人模式四个按钮各自显示次数
    if (aiMode_) {
        const int rs = game.usesleft(RED, SKILL_SHIELD);
        const int rp = game.usesleft(RED, SKILL_POWER);
        const int bs = game.usesleft(BLUE, SKILL_SHIELD);
        const int bp = game.usesleft(BLUE, SKILL_POWER);
        const std::string rt = "S" + std::to_string(rs) + " P" + std::to_string(rp);
        const std::string bt = "S" + std::to_string(bs) + " P" + std::to_string(bp);
        pixelText(rt.c_str(), x + 33, cy + 1, 1, C_TEXT);
        pixelText(bt.c_str(), x + 187, cy + 1, 1, C_TEXT);
        for (int i = 0; i < 3; ++i) {
            DrawRectangle(x + 33 + i * 8, cy + 12, 6, 8,
                          i < rs ? Color{214,168,84,255} : C_LINE);
            DrawRectangle(x + 61 + i * 8, cy + 12, 6, 8,
                          i < rp ? C_RED : C_LINE);
            DrawRectangle(x + 187 + i * 8, cy + 12, 6, 8,
                          i < bs ? Color{214,168,84,255} : C_LINE);
            DrawRectangle(x + 215 + i * 8, cy + 12, 6, 8,
                          i < bp ? C_BLUE : C_LINE);
        }
    }
    const windstate& wind = game.getskill().getwind();
    const std::string wl = windLabel(wind.dir_);
    pixelText(wl.c_str(), x + 11, y + 85, 1, C_TEXT);
    const Color fav = wind.favor_ == WS_RED ? C_RED
                    : wind.favor_ == WS_BLUE ? C_BLUE : C_GOLD;
    pixelText(windSideLabel(wind.favor_), x + 131, y + 85, 1, fav);
    const std::string turns = std::to_string(wind.turnsleft_) + " TURNS";
    pixelText(turns.c_str(), x + 205, y + 85, 1, C_TEXT);
#else
    pixelText("_", x + 46, cy - 1, 3, C_MUTED);
    pixelText("_", x + 200, cy - 1, 3, C_MUTED);
    pixelText("SKILL DATA NOT AVAILABLE", x + 11, y + 85, 1, C_MUTED);
#endif
    if (skillArmed_ > 0 && skillMode_) {
        const bool shield = (skillArmed_ == 1);
        Rectangle aim = { (float)(x + 6), (float)(y + 106),
                          (float)(w - 12), 27.0f };
        DrawRectangleRounded(aim, 0.15f, 5,
                             shield ? Color{246,230,185,255} : Color{246,216,190,255});
        const char* prompt = shield ? "SHIELD: PICK YOUR PIECE" : "POWER: PICK YOUR PIECE";
        pixelTextCenter(prompt, x + w / 2, y + 113, 1, C_TEXT);
    } else {
        pixelTextCenter("CLICK A SKILL BUTTON ABOVE", x + w / 2, y + 116, 1, lab);
    }
}
#endif

// ============================================================
//  drawUI - turn / result / step / selected / last move / move log
// ============================================================
void renderer::drawUI(const Game& game, int stepCount) {
    const std::string turn  = sideText(game.getcurrentside());
    const std::string state = stateText(game.getstate());
    const std::string step  = (stepCount < 0) ? "-" : std::to_string(stepCount);

#ifdef RENDERER_USE_RAYLIB
    // Rounded cream panel + thin warm-grey border
    Rectangle pShadow = { (float)(PANEL_X - 6), (float)(BOARD_Y - 13),
                          (float)(PANEL_W + 12), (float)(ROWS * CELL + 26) };
    DrawRectangleRounded(pShadow, 0.03f, 8, Fade(C_SHADOW, 0.28f));
    Rectangle pOut = { (float)(PANEL_X - 4), (float)(BOARD_Y - 11),
                       (float)(PANEL_W + 8), (float)(ROWS * CELL + 22) };
    DrawRectangleRounded(pOut, 0.03f, 8, C_FRAME);
    Rectangle panel = { (float)(PANEL_X - 1), (float)(BOARD_Y - 8),
                        (float)(PANEL_W + 2), (float)(ROWS * CELL + 16) };
    DrawRectangleRounded(panel, 0.025f, 8, C_PANEL);

    Rectangle head = { (float)(PANEL_X + 10), (float)(BOARD_Y + 6),
                       (float)(PANEL_W - 20), 50 };
    DrawRectangleRounded(head, 0.22f, 8, C_HEAD);
    uiText("JUNGLE CHESS", PANEL_X + 24, BOARD_Y + 22, 20, C_TEXT);
    // Visible entry to the existing pause page. Controller switches to
    // renderMenu(MENU_PAUSE) when hitGameMenu() reports a click.
    drawMenuButton(GAME_MENU, C_GOLD, false, 0);
    DrawRectangle(PANEL_X + 20, BOARD_Y + 70, PANEL_W - 40, 2, C_LINE);
    uiText("TURN", PANEL_X + 20, BOARD_Y + 85, 13, C_MUTED);
    DrawCircle(PANEL_X + 27, BOARD_Y + 112, 6,
               (game.getcurrentside() == RED) ? C_RED : C_BLUE);
    DrawCircleLines(PANEL_X + 27, BOARD_Y + 112, 6, Fade(C_WHITE, 0.85f));
    uiText(turn.c_str(), PANEL_X + 40, BOARD_Y + 103, 16,
             (game.getcurrentside() == RED) ? Color{170,116,112,255}
                                            : Color{104,140,164,255});
    uiText("STEP", PANEL_X + 146, BOARD_Y + 85, 13, C_MUTED);
    uiText(step.c_str(), PANEL_X + 146, BOARD_Y + 101, 20,
             Color{160,138,106,255});
    uiText("STATE", PANEL_X + 209, BOARD_Y + 85, 13, C_MUTED);
    Color stateCol = C_TEXT;
    if (game.getstate() == RED_WIN)       stateCol = C_RED;
    else if (game.getstate() == BLUE_WIN) stateCol = C_BLUE;
    uiText(state.c_str(), PANEL_X + 209, BOARD_Y + 105, 13, stateCol);
    DrawRectangle(PANEL_X + 20, BOARD_Y + 137, PANEL_W - 40, 2, C_LINE);

    // v19: all values below are read from A's official public skill interface.
    drawSkillStatus(game);
    DrawRectangle(PANEL_X + 20, BOARD_Y + 302, PANEL_W - 40, 2, C_LINE);

    // ---- v15 step status area + five English buttons ----
    const Color cLab = {162,151,138,255};
    const Color cLog = {124,113,101,255};
    uiText("SELECTED", LOG_X, BOARD_Y + 314, 13, cLab);
    std::string selLine = "-";
    if (hasSelection_) {
        selLine = "(" + std::to_string(selX_) + "," + std::to_string(selY_) + ")  MOVE " +
                  std::to_string(targets_.size() - capTargets_.size()) +
                  "  CAP " + std::to_string(capTargets_.size());
    }
    if (aiMode_)  selLine += "  AI";        // Controller UI flags (setctrlinfo)
    if (canUndo_) selLine += "  UNDO";
    uiText(selLine.c_str(), LOG_X, BOARD_Y + 332, 15, C_TEXT);

    uiText("LAST MOVE", LOG_X, BOARD_Y + 369, 13, cLab);
    const std::string lastLine = moveLog_.empty() ? "-" : moveLog_.back();
    uiText(lastLine.c_str(), LOG_X, BOARD_Y + 388, 15, C_TEXT);

    DrawRectangle(PANEL_X + 20, BOARD_Y + 429, PANEL_W - 40, 2, C_LINE);
    uiText("MOVE LOG", LOG_X, BOARD_Y + 440, 13, cLab);
    const int total = (int)moveLog_.size();
    const int show  = total < LOG_MAX ? total : LOG_MAX;
    for (int i = 0; i < show; ++i)
        uiText(moveLog_[total - 1 - i].c_str(), LOG_X,
                 LOG_TOP + i * LOG_LINE_H, 13, cLog);

    // v15: five interactive options in the status panel (Controller owns actions)
    drawStatusButtons();
    // v16: bottom Christmas shop strip (display only)
    drawShopBar();

    // Victory entrance animation (detects isover() change, display only)
    drawWinOverlay(game);
#else
    ensureConsoleGrid();
    consoleUI_.clear();
    consoleUI_.push_back("==== JUNGLE CHESS / VIEW (read-only) ====");
    consoleUI_.push_back("TURN  : " + turn);
    consoleUI_.push_back("STATE : " + state);
    consoleUI_.push_back("STEP  : " + step);
#ifdef RENDERER_HAS_SKILLS
    if (skillMode_) {
        const skill& sk = game.getskill();
        const windstate& wind = sk.getwind();
        consoleUI_.push_back("SKILLS: R S" + std::to_string(game.usesleft(RED, SKILL_SHIELD)) +
                             " P" + std::to_string(game.usesleft(RED, SKILL_POWER)) +
                             " / B S" + std::to_string(game.usesleft(BLUE, SKILL_SHIELD)) +
                             " P" + std::to_string(game.usesleft(BLUE, SKILL_POWER)) +
                             "  [3 EACH / 1 SHIELD / 2 POWER +2]");
        consoleUI_.push_back(std::string("WIND  : ") + windLabel(wind.dir_) +
                             " / " + windSideLabel(wind.favor_) + " / " +
                             std::to_string(wind.turnsleft_) + " TURNS");
    } else {
        consoleUI_.push_back("CLASSIC: NO SKILL OR WIND DISPLAY");
    }
#else
    consoleUI_.push_back("SKILLS: _ / WIND: _ (skill module not present)");
#endif
    if (skillArmed_ > 0 && skillMode_)
        consoleUI_.push_back(std::string(skillArmed_ == 1 ? "SHIELD" : "POWER") +
                             ": PICK YOUR PIECE");
    consoleUI_.push_back("MAP   : ~~~ river / TRAP / DEN / . land");
    consoleUI_.push_back("PIECE : R-E8 = RED Elephant(8), B-M1 = BLUE Mouse(1)");
    consoleUI_.push_back("HILITE: [..] selected / +.. move / *.. capturable (Controller)");
    consoleUI_.push_back("BUTTONS: SAVE / LOAD / RESTART / UNDO / AI (Controller owns actions)");
    consoleUI_.push_back("SFX   : STEP / SWIM / RIVER / TRAP / CAPTURE / DEN (CORONATION)");
    consoleUI_.push_back(std::string("SKIN  : ") +
                         (xmasOn_ ? "CHRISTMAS (SNOW / ICE / SANTA HATS)" : "NORMAL"));
    consoleUI_.push_back("SHOP  : CHRISTMAS SHOP - POINTS " +
                         std::to_string(shopPoints_) + " / " +
                         std::to_string(SHOP_COST) +
                         (shopUnlocked_ ? " (UNLOCKED)" : " (LOCKED)"));
    consoleUI_.push_back("STEP LOG (Controller fed, newest first):");
    const int n = (int)moveLog_.size();
    const int cnt = n < LOG_MAX ? n : LOG_MAX;
    if (!cnt) consoleUI_.push_back("  (no moves yet)");
    for (int i = 0; i < cnt; ++i)
        consoleUI_.push_back("  " + moveLog_[n - 1 - i]);
#endif
}

// ============================================================
//  render - main entry, calls the above in order (for Controller::run())
//  Note: the graphical backend owns BeginDrawing / EndDrawing; C must not wrap them.
// ============================================================
void renderer::render(const Game& game, int stepCount) {
    if (!inited_) return;
    const Board& board = game.getboard(); // read-only board reference

#ifdef RENDERER_USE_RAYLIB
    // Take a read-only snapshot and compare with last frame to detect moves (display only)
    std::vector<PieceSnap> snap;
    collectSnapshot(board, snap);
    detectMoves(board, snap);

#ifdef RENDERER_AUDIO_ON
    updateMusic(false);
    updateButtonFeedback(-1);
#endif
    const bool offscreen = canvasFrameOK_;
    if (offscreen) {
        BeginTextureMode(canvasFrame_);
        ClearBackground(C_BG);
    } else {
        BeginDrawing();
        ClearBackground(C_BG);
    }
    // Pale oak background tiling (does not darken, keeps everything bright)
    if (woodOK_) {
        for (int ty = 0; ty < WINDOW_H; ty += TEX_SIZE)
            for (int tx = 0; tx < WINDOW_W; tx += TEX_SIZE) {
                Rectangle src = { 0, 0, (float)TEX_SIZE, (float)TEX_SIZE };
                Rectangle dst = { (float)tx, (float)ty, (float)TEX_SIZE, (float)TEX_SIZE };
                DrawTexturePro(texWood_, src, dst, Vector2{0,0}, 0, C_WHITE);
            }
    }
    DrawRectangle(0, 0, WINDOW_W, WINDOW_H, Fade(Color{250,248,244,255}, 0.40f));
#endif
#ifndef RENDERER_USE_RAYLIB
    consoleGrid_.assign(ROWS, std::vector<std::string>(COLS, pad7(".")));
    consoleUI_.clear();
#endif

    drawBoard(board);
#ifdef RENDERER_USE_RAYLIB
    drawWindEffect(game);         // animated river current, below the pieces
#endif
    drawPieces(board);
#ifdef RENDERER_USE_RAYLIB
    drawSkillOverlay(game);       // badges from the live Model, never invented data
    drawAnimations();             // moving pieces draw above static ones
#endif
    if (hasSelection_) drawSelection(board, selX_, selY_, targets_);
    drawUI(game, stepCount);

#ifdef RENDERER_USE_RAYLIB
    if (offscreen) EndTextureMode();
#ifdef RENDERER_VISUAL_TEST
    if (visualShotPath_[0] != '\0') {
        // Capture the logical render target, independent of display scaling.
        if (offscreen) {
            Image image = LoadImageFromTexture(canvasFrame_.texture);
            ImageFlipVertical(&image);
            ExportImage(image, visualShotPath_);
            UnloadImage(image);
        } else {
            TakeScreenshot(visualShotPath_);
        }
        visualShotPath_[0] = '\0';
    }
#endif
    if (offscreen) {
        // Keep an unchanged logical snapshot for the pause overlay.
        if (pauseFrameOK_) {
            BeginTextureMode(pauseFrame_);
            ClearBackground(C_BG);
            DrawTexturePro(canvasFrame_.texture,
                           Rectangle{ 0, 0, (float)canvasFrame_.texture.width,
                                      (float)-canvasFrame_.texture.height },
                           Rectangle{ 0, 0, (float)WINDOW_W, (float)WINDOW_H },
                           Vector2{0,0}, 0, C_WHITE);
            EndTextureMode();
        }
        presentCanvas();
    } else {
        EndDrawing();
    }
#else
    std::cout << "     ";
    for (int x = 0; x < COLS; ++x) std::cout << pad7(std::to_string(x));
    std::cout << "\n";
    for (int y = 0; y < ROWS; ++y) {
        std::cout << " " << y << " |";
        for (int x = 0; x < COLS; ++x) std::cout << consoleGrid_[y][x];
        std::cout << "|\n";
    }
    std::cout << "\n";
    for (std::size_t i = 0; i < consoleUI_.size(); ++i)
        std::cout << consoleUI_[i] << "\n";
    std::cout << std::endl;
    ++consoleFrames_;
#endif
}

#ifndef RENDERER_USE_RAYLIB
void renderer::ensureConsoleGrid() {
    if (consoleGrid_.size() != static_cast<std::size_t>(ROWS))
        consoleGrid_.assign(ROWS, std::vector<std::string>(COLS, pad7(".")));
}
#endif

// ============================================================
//  v17 Main menu - title card / skin picker / mode picker
//  Presentation only: the View reads its own display copies (shopSkinOn_,
//  shopUnlocked_, shopPoints_, aiMode_) and never touches the Model.
// ============================================================
void renderer::renderMenu(int page) {
    if (!inited_) return;
#ifdef RENDERER_USE_RAYLIB
#ifdef RENDERER_AUDIO_ON
    updateMusic(page != MENU_PAUSE);
    updateButtonFeedback(page);
#endif
    BeginTextureMode(canvasFrame_);
    if (page == MENU_PAUSE) {
        // Pause keeps the board visible. No Model reads or snapshot comparisons:
        // the cached frame is reused until Controller returns to SCR_GAME.
        ClearBackground(BLACK);
        if (pauseFrameOK_) {
            DrawTexturePro(pauseFrame_.texture,
                       Rectangle{ 0, 0, (float)pauseFrame_.texture.width,
                                  (float)-pauseFrame_.texture.height },
                       Rectangle{ 0, 0, (float)WINDOW_W, (float)WINDOW_H },
                       Vector2{0,0}, 0, C_WHITE);
        }
    } else {
        // Christmas skin: pale icy-blue/white background like the HTML prototype.
        // Normal skin: clean solid background, no checkerboard grid.
        if (shopSkinOn_ || xmasOn_) {
            ClearBackground(Color{233,242,245,255});   // #e9f2f5
            DrawRectangle(0, 8, WINDOW_W, 4, Color{206,224,231,255});
            DrawRectangle(0, WINDOW_H - 12, WINDOW_W, 4, Color{206,224,231,255});
        } else {
            ClearBackground(M_BG);
            DrawRectangle(0, 8, WINDOW_W, 4, M_GOLD);
            DrawRectangle(0, WINDOW_H - 12, WINDOW_W, 4, M_GOLD);
        }
    }
    drawMenuPage(page);
    EndTextureMode();
#ifdef RENDERER_VISUAL_TEST
    if (visualShotPath_[0] != '\0') {
        Image image = LoadImageFromTexture(canvasFrame_.texture);
        ImageFlipVertical(&image);
        ExportImage(image, visualShotPath_);
        UnloadImage(image);
        visualShotPath_[0] = '\0';
    }
#endif
    presentCanvas();
#else
    // Console backend: one readable frame, no interactivity (GUI-only feature).
    std::cout << "==== JUNGLE CHESS ====\n";
    if (page == MENU_TITLE) {
        std::cout << "  START GAME\n  SKIN: "
                  << (shopSkinOn_ ? "CHRISTMAS" : "NORMAL")
                  << (shopUnlocked_ ? " (unlocked)" : " (locked)")
                  << "\n  QUIT\n";
    } else if (page == MENU_RULE) {
        std::cout << "  CLASSIC  /  SKILLS\n  BACK\n";
    } else if (page == MENU_MODE) {
        std::cout << "  TWO PLAYERS  /  VS COMPUTER\n  BACK\n";
    } else if (page == MENU_PAUSE) {
        std::cout << "  RESUME / MUSIC VOLUME / MAIN MENU\n";
    }
    ++consoleFrames_;
#endif
}

#ifdef RENDERER_USE_RAYLIB
// Head-only fallback, also drawn with square corners (never smooth circles).
void renderer::drawMenuPortrait(int cx, int cy, ::rank r, side s, int size) {
    (void)s;
    const int half = size / 2;
    const int idx = static_cast<int>(r);
    if (idx >= 0 && idx < 8 && pieceOK_[idx]) {
        Rectangle src = { 0, 0, (float)texPiece_[idx].width, (float)texPiece_[idx].height };
        Rectangle dst = { (float)(cx - half), (float)(cy - half),
                          (float)size, (float)size };
        DrawTexturePro(texPiece_[idx], src, dst, Vector2{0,0}, 0, C_WHITE);
        if (shopSkinOn_ && hatOK_) {
            Rectangle hsrc = { 0, 0, (float)texHat_.width, (float)texHat_.height };
            DrawTexturePro(texHat_, hsrc, dst, Vector2{0,0}, 0, C_WHITE);
        }
    } else {
        pixelTextCenter(labelOf(r).c_str(), cx, cy - 7, 4, M_TEXT);
    }
}

// The menu uses only the original portrait textures above.

#ifdef RENDERER_VISUAL_TEST
void renderer::takeVisualScreenshot(const char* path) {
    if (inited_ && path) std::snprintf(visualShotPath_, sizeof(visualShotPath_), "%s", path);
}
#endif

void renderer::drawMenuButton(const StatusButton& b, Color fill, bool disabled, const char* sub) {
    const bool hover = !disabled && inButton(b, mouseX_, mouseY_);
    const bool held = hover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    const int lift = held ? -2 : (hover ? 2 : 0);
    if (hover && !held) {
        const float glow = 0.58f + 0.16f * static_cast<float>(std::sin(GetTime() * 5.0));
        DrawRectangle(b.x - 4, b.y - lift + 4, 4, b.h - 8, Fade(M_GOLD, glow));
        DrawRectangle(b.x + b.w, b.y - lift + 4, 4, b.h - 8, Fade(M_GOLD, glow));
        DrawRectangle(b.x + 4, b.y - lift - 4, b.w - 8, 4, Fade(M_CREAM, glow));
        DrawRectangle(b.x + 4, b.y - lift + b.h, b.w - 8, 4, Fade(M_CREAM, glow));
        menuSpark(b.x - 15, b.y + 9, 2, M_CREAM);
        menuSpark(b.x + b.w + 15, b.y + b.h - 9, 2, M_GOLD);
    }
    const bool xmasMenu = (shopSkinOn_ || xmasOn_);
    const bool primary = (fill.r == M_GOLD.r && fill.g == M_GOLD.g && fill.b == M_GOLD.b);
    const Color btnFill = xmasMenu
        ? (primary ? Color{194,220,231,255} : Color{248,217,204,255})   // #c2dce7 / #f8d9cc
        : M_PEACH;
    pixelPanel(b.x, b.y - lift, b.w, b.h, btnFill, M_DARK, M_SHADOW);
    if (!xmasMenu)
        drawButtonSkin(b.x + 4, b.y - lift + 4, b.w - 8, b.h - 8, held, shopSkinOn_);
    if (disabled) DrawRectangle(b.x + 4, b.y - lift + 4, b.w - 8, b.h - 8,
                                Fade(btnFill, 0.60f));
    if (hover && !held) DrawRectangle(b.x + 4, b.y - lift + 4, b.w - 8, b.h - 8,
                                      Fade(M_CREAM, 0.16f));
    int scale = sub ? 3 : (b.h >= 60 ? 4 : 3);
    while (scale > 1 && pixelTextWidth(b.label, scale) > b.w - 28) --scale;
    const int ty = b.y - lift + (sub ? 17 : (b.h - 7 * scale) / 2);
    pixelTextCenter(b.label, b.x + b.w / 2, ty, scale, disabled ? Fade(M_TEXT,.48f) : M_TEXT);
    if (sub) pixelTextCenter(sub, b.x + b.w / 2, b.y - lift + b.h - 29, 2, M_TEXT);
    (void)fill;
}

static void menuSelectedRing(const StatusButton& b) {
    DrawRectangle(b.x - 7, b.y - 3, 4, b.h - 2, M_CREAM);
    DrawRectangle(b.x + b.w + 3, b.y - 3, 4, b.h - 2, M_CREAM);
    DrawRectangle(b.x - 3, b.y - 7, b.w + 6, 4, M_CREAM);
    DrawRectangle(b.x - 3, b.y + b.h + 3, b.w + 6, 4, M_CREAM);
}

void renderer::menuTitle() {
    // User-confirmed layout (Menu_Layout_Editor.html coordinates, 2026-12-27).
    // Eight 136px original heads wrap the title: both ends sit beside it,
    // the centre stays close above it. The other four editor heads are off-canvas.
    const ::rank animals[8] = { MOUSE, CAT, DOG, WOLF, LEOPARD, TIGER, LION, ELEPHANT };
    const int xs[8]  = { 186, 264, 356, 442, 541, 642, 742, 814 };
    const int ys[8]  = { 377, 306, 283, 270, 264, 285, 307, 375 };
    const int sz[8]  = { 136, 136, 136, 136, 136, 136, 136, 136 };
    for (int i = 0; i < 8; ++i) {
        // v23: draw the transparent portrait directly, no square halo box.
        drawMenuPortrait(xs[i], ys[i], animals[i], i < 4 ? RED : BLUE, sz[i]);
    }
    const char* title = "JUNGLE CHESS";
    const int titleScale = 6; // Six-pixel strokes keep all 11 letters inside the card.
    const int tx = 500 - pixelTextWidth(title, titleScale) / 2;
    pixelText(title, tx + 5, 348 + 6, titleScale, M_SHADOW);
    pixelText(title, tx + 2, 348 + 2, titleScale, M_DARK);
    pixelText(title, tx, 348, titleScale, M_CREAM);
    pixelTextCenter("THE ANIMAL BOARD GAME", 500, 435, 3, M_TEXT);
    DrawRectangle(240, 474, 160, 4, M_DARK);
    DrawRectangle(600, 474, 160, 4, M_DARK);
    menuSpark(460, 476, 2, M_CREAM);
    menuSpark(540, 476, 2, M_CREAM);
}

static int menuButtonId(int x, int y) {
    if (inButton(MENU_START,x,y)) return 1;
    if (inButton(MENU_SKIN_N,x,y)) return 2;
    if (inButton(MENU_SKIN_X,x,y)) return 3;
    if (inButton(MENU_QUIT,x,y)) return 4;
    if (inButton(MENU_PVP,x,y)) return 5;
    if (inButton(MENU_PVE,x,y)) return 6;
    if (inButton(MENU_BACK,x,y)) return 7;
    return 0;
}

void renderer::drawMenuPage(int page) {
    if (page == MENU_PAUSE) {
        DrawRectangle(0, 0, WINDOW_W, WINDOW_H, Fade(M_DARK, 0.32f));
        pixelPanel(254, 124, 492, 606, M_PEACH, M_DARK, M_SHADOW);
        pixelTextCenter("PAUSED", 500, 174, 6, M_TEXT);
        drawMenuButton(PAUSE_RESUME, M_GOLD, false, 0);
        pixelTextCenter("MUSIC VOLUME", 500, 369, 3, M_TEXT);
        drawMenuButton(VOL_DOWN, M_PEACH, false, 0);
        drawMenuButton(VOL_UP, M_PEACH, false, 0);
        const std::string vol = std::to_string(musicVolume()) + "%";
        pixelTextCenter(vol.c_str(), 500, 422, 4, M_TEXT);
        for (int i = 0; i < 5; ++i) {
            const Color c = i < musicVolume() / 20 ? M_ORANGE : M_CREAM;
            DrawRectangle(406 + i * 40, 470, 28, 10, c);
        }
        drawMenuButton(musicMuted() ? MUSIC_UNMUTE : MUSIC_MUTE, M_PEACH, false, 0);
        drawMenuButton(PAUSE_HOME, M_PEACH, false, 0);
        pixelTextCenter("MAIN MENU KEEPS THIS GAME IN MEMORY", 500, 677, 1, M_TEXT);
        pixelTextCenter("ESC PAUSES / RESUMES", 500, 696, 1, M_TEXT);
        return;
    }
    const int mx = mouseX_, my = mouseY_;
    const int hover = menuButtonId(mx, my);
    if (hover != buttonHover_ || mx != lastMouseX_ || my != lastMouseY_) {
        buttonHover_ = hover;
        lastMouseX_ = mx; lastMouseY_ = my;
    }
    const bool down = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    buttonHeld_ = down ? hover : -1;
    const double now = GetTime();
    const bool xmasMenu = (shopSkinOn_ || xmasOn_);
    if (!xmasMenu) {
        const float pawPulse = 0.38f + 0.08f * static_cast<float>(std::sin(now * 2.8));
        menuPaw(100, 122, 5, Fade(M_ORANGE, pawPulse + 0.05f));
        menuPaw(886, 212, 4, Fade(M_ORANGE, pawPulse));
        menuPaw(116, 524, 4, Fade(M_ORANGE, pawPulse - 0.02f));

        // Playful but restrained: only the decorations move. The confirmed title,
        // portrait coordinates and button hit rectangles remain completely fixed.
        const int sparkX[6] = { 900, 104, 904, 66, 936, 252 };
        const int sparkY[6] = {  84, 358, 442,  70, 550, 112 };
        for (int i = 0; i < 6; ++i) {
            const int bob = static_cast<int>(3.0 * std::sin(now * 2.5 + i * 0.9));
            menuSpark(sparkX[i], sparkY[i] + bob, i % 3 == 0 ? 3 : 2,
                      Fade(i % 2 ? M_CREAM : M_GOLD,
                           0.62f + 0.28f * static_cast<float>(std::sin(now * 3.0 + i))));
        }
        menuNote(66, 183 + static_cast<int>(4 * std::sin(now * 2.0)), 2,
                 Fade(M_DARK, 0.58f), true);
        menuNote(884, 133 + static_cast<int>(4 * std::sin(now * 2.0 + 1.4)), 2,
                 Fade(M_DARK, 0.52f), false);
        menuNote(66, 457 + static_cast<int>(3 * std::sin(now * 2.2 + 2.5)), 2,
                 Fade(M_ORANGE, 0.80f), false);
        menuNote(884, 472 + static_cast<int>(3 * std::sin(now * 2.2 + 3.7)), 2,
                 Fade(M_ORANGE, 0.80f), true);
    } else {
        // Christmas menu from the HTML prototype (.xmas-decor): the normal paws
        // and music notes above are hidden; wreath, bells, lights, candy canes,
        // one right-hand gift box, pine sprigs and falling pixel snow instead.
        // Drawn before menuTitle() so the portrait arch and title stay in front.
        auto drawDec = [&](int idx, float x, float y, float w, float h,
                           float rot, bool flip) {
            if (!xmasDecOK_[idx]) return;
            const Texture2D& t = texXmasDec_[idx];
            Rectangle src = { 0.0f, 0.0f,
                              flip ? -(float)t.width : (float)t.width, (float)t.height };
            Rectangle dst = { x + w * 0.5f, y + h * 0.5f, w, h };
            DrawTexturePro(t, src, dst, Vector2{w * 0.5f, h * 0.5f}, rot, C_WHITE);
        };
        // String lights on both upper corners (drawn opaque so canvas alpha stays 1)
        if (xmasDecOK_[2]) {
            DrawTexturePro(texXmasDec_[2], Rectangle{0,0,(float)texXmasDec_[2].width,(float)texXmasDec_[2].height},
                           Rectangle{28, 60, 224, 80}, Vector2{0,0}, 0, C_WHITE);
            DrawTexturePro(texXmasDec_[2], Rectangle{0,0,(float)texXmasDec_[2].width,(float)texXmasDec_[2].height},
                           Rectangle{748, 60, 224, 80}, Vector2{0,0}, 0, C_WHITE);
        }
        // Top-centre wreath (placed just above the portrait arch)
        drawDec(0, 408, 4.0f + (float)std::sin(now * 1.4) * 2.0f, 184, 184, 0.0f, false);
        // Golden side bells with a small sway
        drawDec(1, 296, 104, 68, 68, (float)std::sin(now * 2.4) * 6.0f, false);
        drawDec(1, 660, 114, 64, 64, (float)std::sin(now * 2.4 + 1.6) * 6.0f, false);
        // Candy canes on the left and right edges
        drawDec(3, 52, 183.0f + (float)std::sin(now * 1.6) * 3.0f, 58, 96, -13.0f, false);
        drawDec(3, 911, 219.0f + (float)std::sin(now * 1.6 + 2.0) * 3.0f, 49, 82, 12.0f, false);
        // Single red gift box beside the right elephant (asymmetric, per HTML)
        drawDec(4, 880, 358.0f + (float)std::sin(now * 1.5) * 3.0f, 94, 84, 0.0f, false);
        // (Lower-side green pine sprigs removed per user request.)

        // Four tiny winter twinkles (+ shape), opaque
        const Color twCol = {252,253,254,255};
        DrawRectangle(317, 57, 3, 15, twCol);
        DrawRectangle(311, 63, 15, 3, twCol);
        DrawRectangle(681, 68, 3, 15, twCol);
        DrawRectangle(675, 74, 15, 3, twCol);
        DrawRectangle(204, 434, 3, 15, twCol);
        DrawRectangle(198, 440, 15, 3, twCol);
        DrawRectangle(772, 404, 3, 15, twCol);
        DrawRectangle(766, 410, 15, 3, twCol);

        // 54 opaque pre-mixed snowflakes: brighter than the #e9f2f5 backdrop and
        // never reduce canvas alpha (avoids grey squares in RenderTexture).
        for (int i = 0; i < 54; ++i) {
            const float dur = (float)(7 + (i * 11) % 9);
            const float ph = (float)(now / dur) + (float)(i * 0.071);
            const float sy = (ph - (int)ph) * (WINDOW_H + 40.0f) - 20.0f;
            const float sx = (float)((i * 83) % WINDOW_W)
                           + (float)std::sin(now * 0.7 + (float)i * 0.3) * 22.0f;
            const int s = 3 + ((i * 7) % 4) * 2;   // 3..9 px like HTML --s
            const Color sc = (i % 3 == 0) ? Color{242,248,251,255}
                                          : Color{252,254,255,255};
            DrawRectangle((int)sx, (int)sy, s, s, sc);
        }
    }
    menuTitle();

    if (page == MENU_TITLE) {
        if (xmasMenu) {
            // HTML .xmas-greeting "WINTER MELODIES" in soft green, below divider
            const char* greet = "WINTER MELODIES";
            uiText(greet, 500 - uiTextWidth(greet, 15) / 2, 506, 15,
                   Color{97,134,107,255});
        } else {
            pixelTextCenter("READY FOR A LITTLE ADVENTURE?", 500, 518, 2, M_TEXT);
        }
        drawMenuButton(MENU_START, M_GOLD, false, 0);
        pixelTextCenter("CHOOSE YOUR SKIN", 382, 659, 2, M_TEXT);
        const std::string pts = "POINTS " + std::to_string(shopPoints_) + " / 3";
        pixelText(pts.c_str(), 510, 659, 2, M_TEXT);
        drawMenuButton(MENU_SKIN_N, M_PEACH, false, 0);
        drawMenuButton(MENU_SKIN_X, M_ORANGE, !shopUnlocked_, 0);
        menuSelectedRing(shopSkinOn_ && shopUnlocked_ ? MENU_SKIN_X : MENU_SKIN_N);
        const char* note = !shopUnlocked_
            ? "CHRISTMAS: FINISH 3 GAMES + REDEEM IN SHOP"
            : (shopSkinOn_ ? "CHRISTMAS ON: SNOW + ICE + SANTA HATS"
                           : "NORMAL ON: CHRISTMAS IS UNLOCKED");
        pixelTextCenter(note, 500, 762, 2, M_TEXT);
        drawMenuButton(MENU_QUIT, M_PEACH, false, 0);
    } else if (page == MENU_RULE) {
        pixelTextCenter("CHOOSE YOUR RULES", 500, 492, 3, M_TEXT);
        drawMenuButton(MENU_CLASSIC, M_GOLD, false, "STANDARD JUNGLE CHESS");
        drawMenuButton(MENU_SKILLS, M_PEACH, false, "SHIELD / POWER +2 / WIND");
        pixelTextCenter("NEXT: CHOOSE YOUR OPPONENT", 500, 754, 2, M_TEXT);
        drawMenuButton(MENU_BACK, M_PEACH, false, 0);
    } else if (page == MENU_MODE) {
        pixelTextCenter("SELECT YOUR OPPONENT", 500, 492, 3, M_TEXT);
        drawMenuButton(MENU_PVP, M_GOLD, false, "HOT-SEAT: RED MOVES FIRST");
        drawMenuButton(MENU_PVE, M_PEACH, false, "YOU ARE RED: COMPUTER IS BLUE");
        std::string note = skillMode_ ? "RULES: SKILLS" : "RULES: CLASSIC";
        note += shopSkinOn_ ? " / SKIN: CHRISTMAS" : " / SKIN: NORMAL";
        pixelTextCenter(note.c_str(), 500, 754, 2, M_TEXT);
        drawMenuButton(MODE_BACK, M_PEACH, false, 0);
    }

}
#endif
