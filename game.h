#ifndef GAME_H
#define GAME_H

#include "board.h"
#include "piece.h"

enum gamestate{
    RUNNING,RED_WIN,BLUE_WIN,DRAW
};

class game{
private:
    board board_;
    side currentside_;
    gamestate state_;
public:
    game();               // 构造函数：开局调 board_.init()、红方先走
    side getcurrentside() const;
    gamestate getstate() const;
    bool isover() const;
    side getwinner() const;
    const board& getboard() const;

    bool islegalmove(int,int,int,int) const;
    bool caneat(const piece&,const piece&) const;
    bool trymove(int,int,int,int);
    void checkwin();
    void switchturn();
};



#endif