#ifndef GAME_H
#define GAME_H

#include "board.h"
#include "piece.h"
#include <memory>       // skill 模块：unique_ptr 持有
#include <vector>       // ⚠️ 临时补丁需要（见下方标记块）

enum gamestate{
    RUNNING,RED_WIN,BLUE_WIN,DRAW
};

class saveload;         // ⚠️ 临时补丁：friend 前向声明
class skill;            // 技能模块：前向声明，避免循环包含

class game{
private:
    board board_;
    side currentside_;
    gamestate state_;

    // ⚠️ ======================================================
    // ⚠️ 临时补丁开始（C 为跑通 Demo 代写 Model 实现所需的最小改动；
    //    A 正式交付 piece.cpp/board.cpp/game.cpp/saveload.cpp 后，
    //    本补丁块连同 game.cpp 一并整体替换。2026-12-27）
    // ==========================================================
    std::vector<piece*> owned_;      // 持有全部 16 只兽，负责 new / delete
    std::unique_ptr<skill> skill_;   // 技能模块（增益多态类族 + 风向跳河）
public:
    ~game();                         // 释放 owned_
    void restart();                  // 重开一局（Controller 的"再来一局"依赖它）
    friend class saveload;           // 存读档需要直接访问 board_ / owned_
    friend class skill;              // 技能模块需要直接访问 board_ / owned_ / currentside_
    // ⚠️ 临时补丁结束
    // ==========================================================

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

    // ---- 技能模块只读入口（View / Controller 取展示数据）----
    bool useskill(int id, int x, int y);   // 当前方放技能，转发给 skill_
    int  usesleft(side s) const;           // 该方剩余技能总次数（两种技能合计）
    int  usesleft(side s, int id) const;   // 该方某一种技能的剩余次数
    // 风向与增益明细在 skill.h 里，调用方 include "skill.h" 后访问 getskill()
    const skill& getskill() const;
};

#endif
