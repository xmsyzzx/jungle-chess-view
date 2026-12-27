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
private:
    std::array<std::array<cell, 9>, 7> grid_;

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
