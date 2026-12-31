#ifndef board_h
#define board_h

#include <array>
#include "piece.h"

// 格子类型：陆地 / 小河 / 陷阱 / 兽穴
enum celltype {
    LAND, WATER, TRAP, DEN
};

// 一个格子：类型 + 站着的兽（空指针表示没兽）
struct cell {
    celltype type;
    piece*   p;
};

class board {
public:
    // 棋盘尺寸：7 列 x 9 行。这是本尺寸在全项目里的【唯一定义处】——
    // View 的布局常量与 Controller 的棋盘遍历都引用它，
    // 避免同一个数字散落在三个层里各写一遍。
    static const int COLS = 7;
    static const int ROWS = 9;

private:
    std::array<std::array<cell, ROWS>, COLS> grid_;

public:
    cell& getcell(int, int);
    const cell& getcell(int, int) const;//给view用的只读入口，不能少

    piece* pieceat(int, int) const;

    bool iswater(int, int) const;
    bool istrap(int, int) const;  
    bool isden(int, int) const;   

    void movepiece(int, int, int, int);

    void removepiece(int, int);

    void init();
};

#endif
