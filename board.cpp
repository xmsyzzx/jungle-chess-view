// ============================================================
//  board.cpp —— 棋盘类实现
//  ⚠️ 临时替身：A 尚未交付 Model 实现，本文件由 C 代写以跑通整合 Demo。
//     A 正式交付 board.cpp 后，直接整文件替换即可。2026-12-27
// ============================================================
#include "board.h"

namespace {
    bool inb(int x, int y) { return x >= 0 && x < 7 && y >= 0 && y < 9; }
}

// ---------- 访问器 ----------
cell& board::getcell(int x, int y) {
    if (!inb(x, y)) x = y = 0;          // 防御：越界请求折返到 (0,0)，不崩
    return grid_[x][y];
}
const cell& board::getcell(int x, int y) const {   // 给 view 用的只读入口
    if (!inb(x, y)) x = y = 0;
    return grid_[x][y];
}

piece* board::pieceat(int x, int y) const {
    if (!inb(x, y)) return nullptr;
    return grid_[x][y].p;
}

// ---------- 地形查询 ----------
bool board::iswater(int x, int y) const {
    // 小河：中间三行（y=3~5），左右两段（列 1,2 和 4,5），第 3 列是陆桥
    return inb(x, y) && y >= 3 && y <= 5 && x >= 1 && x <= 5 && x != 3;
}

bool board::istrap(int x, int y) const {
    if (!inb(x, y)) return false;
    if (y == 0 && (x == 2 || x == 4)) return true;   // 红方兽穴两侧
    if (y == 1 && x == 3) return true;               // 红方兽穴前
    if (y == 8 && (x == 2 || x == 4)) return true;   // 蓝方兽穴两侧
    if (y == 7 && x == 3) return true;               // 蓝方兽穴前
    return false;
}

bool board::isden(int x, int y) const {
    return inb(x, y) && x == 3 && (y == 0 || y == 8);   // 两端中间是兽穴
}

// ---------- 棋子操作 ----------
void board::movepiece(int fx, int fy, int tx, int ty) {
    if (!inb(fx, fy) || !inb(tx, ty)) return;
    grid_[tx][ty].p = grid_[fx][fy].p;
    grid_[fx][fy].p = nullptr;
}

void board::removepiece(int x, int y) {
    if (inb(x, y)) grid_[x][y].p = nullptr;   // 被吃的兽对象由 game 的 owned_ 持有
}

// ---------- 初始化：地形 + 清空棋子 ----------
void board::init() {
    for (int x = 0; x < 7; ++x) {
        for (int y = 0; y < 9; ++y) {
            grid_[x][y].p = nullptr;
            celltype t = LAND;
            if (iswater(x, y)) t = WATER;
            if (istrap(x, y))  t = TRAP;
            if (isden(x, y))   t = DEN;
            grid_[x][y].type = t;
        }
    }
}
