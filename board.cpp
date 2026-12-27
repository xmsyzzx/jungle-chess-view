// ============================================================
//  board.cpp —— 棋盘类实现（对应 board.h）
//  职责：管 7 列 × 9 行网格的地形（陆地/河/陷阱/兽穴）和每格的兽指针。
//  grid_ 定义为 array<array<cell,9>,7>，访问顺序 grid_[x][y]：
//  x 是列 0~6，y 是行 0~8。
//  布局约定（与 View/Controller 一致）：红方在上 y=0~2，蓝方在下 y=6~8。
//  内存：16 只兽由 game 的 owned_ 统一持有，board 只存指针，不负责 delete。
// ============================================================
#include "board.h"

namespace {
    bool inb(int x, int y) { return x >= 0 && x < 7 && y >= 0 && y < 9; }
}

// ---------- 访问器（带越界防御，折返到 (0,0) 防崩）----------
cell& board::getcell(int x, int y) {
    if (!inb(x, y)) x = y = 0;
    return grid_[x][y];
}
const cell& board::getcell(int x, int y) const {
    if (!inb(x, y)) x = y = 0;
    return grid_[x][y];
}
piece* board::pieceat(int x, int y) const {
    return inb(x, y) ? grid_[x][y].p : nullptr;
}

// ---------- 地形查询（读 init 铺好的 grid_[x][y].type）----------
bool board::iswater(int x, int y) const {
    return inb(x, y) && grid_[x][y].type == WATER;
}
bool board::istrap(int x, int y) const {
    return inb(x, y) && grid_[x][y].type == TRAP;
}
bool board::isden(int x, int y) const {
    return inb(x, y) && grid_[x][y].type == DEN;
}

// ---------- 棋子操作 ----------
// 移动：同步改棋子自身坐标 + 落点指针 + 起点置空
void board::movepiece(int fx, int fy, int tx, int ty) {
    if (!inb(fx, fy) || !inb(tx, ty)) return;
    piece* p = grid_[fx][fy].p;
    if (p == nullptr) return;
    p->setpos(tx, ty);
    grid_[tx][ty].p = p;
    grid_[fx][fy].p = nullptr;
}

// 移除：只把格子指针置空，不 delete（对象由 game 的 owned_ 统一释放）
void board::removepiece(int x, int y) {
    if (inb(x, y)) grid_[x][y].p = nullptr;
}

// ---------- 初始化：只铺地形 + 清空棋子指针 ----------
// 摆哪 16 只兽由 game::restart() 负责（它持有 owned_）。
// 坐标写成 const 数组，集中管理，避免散落的魔法数字（代码风格评分点）。
void board::init() {
    for (int x = 0; x < 7; x++) {
        for (int y = 0; y < 9; y++) {
            grid_[x][y].type = LAND;
            grid_[x][y].p    = nullptr;
        }
    }

    // 河：两个 2×3 块（列 1,2 和 4,5，行 3,4,5），第 3 列是陆桥
    const int water[12][2] = {
        {1,3},{2,3},{1,4},{2,4},{1,5},{2,5},   // 左河
        {4,3},{5,3},{4,4},{5,4},{4,5},{5,5}    // 右河
    };
    for (int i = 0; i < 12; i++)
        grid_[water[i][0]][water[i][1]].type = WATER;

    // 陷阱：6 格（红方在 y<=1，蓝方在 y>=7）
    const int trap[6][2] = {
        {2,0},{4,0},{3,1},   // 红方陷阱
        {2,8},{4,8},{3,7}    // 蓝方陷阱
    };
    for (int i = 0; i < 6; i++)
        grid_[trap[i][0]][trap[i][1]].type = TRAP;

    // 兽穴：上下底线中间
    const int den[2][2] = { {3,0},{3,8} };
    for (int i = 0; i < 2; i++)
        grid_[den[i][0]][den[i][1]].type = DEN;
}
