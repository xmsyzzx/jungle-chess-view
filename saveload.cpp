// ============================================================
//  saveload.cpp —— 文件 I/O 实现（存档 / 读档 / 悔棋快照共用）
//  硬门槛：文件 I/O。存档格式固定，且 Controller 的悔棋直接复用
//  save / load 拍快照，所以格式保持稳定：
//    首行魔法字 + 当前方 + 状态 + 16 行"side rank x y alive"
//  saveload 是 game 的 friend，可直接访问 owned_ / board_ / currentside_ / state_。
// ============================================================
#include "saveload.h"
#include "piece.h"
#include "skill.h"
#include <fstream>

namespace {
    const char* const MAGIC    = "JUNGLE_SAVE_V2";
    const char* const MAGIC_V1 = "JUNGLE_SAVE_V1";   // 兼容读旧档
    bool inb(int x, int y) { return x >= 0 && x < 7 && y >= 0 && y < 9; }
}

// ---------- 存档：把当前棋局写进文件 ----------
bool saveload::save(const game& g, const string& path) {
    ofstream f(path.c_str());
    if (!f) return false;

    f << MAGIC << "\n";
    f << (int)g.getcurrentside() << " " << (int)g.getstate() << "\n";
    for (size_t k = 0; k < g.owned_.size(); ++k) {       // friend：直接读全部兽
        const piece* p = g.owned_[k];
        f << (int)p->getside() << " " << (int)p->getrank() << " "
          << p->getx() << " " << p->gety() << " "
          << (p->isalive() ? 1 : 0) << "\n";
    }
    g.getskill().serialize(f);                           // V2：追加技能状态段
    return (bool)f;
}

// ---------- 读档：从文件恢复棋局 ----------
bool saveload::load(game& g, const string& path) {
    ifstream f(path.c_str());
    if (!f) return false;

    string magic;
    if (!(f >> magic) || (magic != MAGIC && magic != MAGIC_V1)) return false;
    bool isv2 = (magic == MAGIC);

    int s, st;
    if (!(f >> s >> st) || s < 0 || s > 1 || st < 0 || st > 3) return false;

    int data[16][5];                                     // side rank x y alive
    for (int i = 0; i < 16; ++i) {
        if (!(f >> data[i][0] >> data[i][1] >> data[i][2] >> data[i][3] >> data[i][4]))
            return false;
        // 先全部校验再动棋局：存活的兽坐标必须在棋盘内
        if (data[i][4] == 1 && !inb(data[i][2], data[i][3])) return false;
    }

    // 坐标唯一性校验：两只存活兽不能占同一格。
    // 否则后写的会覆盖先写的 board 指针，那只兽在棋盘上凭空"消失"，
    // 而 owned_ 里它仍算存活 —— 局面会自相矛盾。
    for (int i = 0; i < 16; ++i) {
        if (data[i][4] != 1) continue;
        for (int j = i + 1; j < 16; ++j) {
            if (data[j][4] != 1) continue;
            if (data[i][2] == data[j][2] && data[i][3] == data[j][3]) return false;
        }
    }

    // 校验通过：先重开到初始局面（16 只兽全在起点、全存活），再按文件逐只改
    g.restart();
    for (size_t k = 0; k < g.owned_.size(); ++k) {
        piece* p = g.owned_[k];
        int row = -1;                                    // 按 side+rank 找到对应行
        for (int i = 0; i < 16; ++i)
            if (data[i][0] == (int)p->getside() && data[i][1] == (int)p->getrank()) {
                row = i; break;
            }
        if (row < 0) return false;

        if (data[row][4] == 0) {                         // 被吃掉的：移出棋盘
            g.board_.getcell(p->getx(), p->gety()).p = nullptr;   // friend：直接改格子
            p->setalive(false);
            p->setpos(-1, -1);
        } else if (data[row][2] != p->getx() || data[row][3] != p->gety()) {
            g.board_.getcell(p->getx(), p->gety()).p = nullptr;   // 离开起点格
            p->setpos(data[row][2], data[row][3]);
            g.board_.getcell(data[row][2], data[row][3]).p = p;   // 站到存档位置
        }
    }

    g.currentside_ = (side)s;                            // friend：恢复回合与状态
    g.state_ = (gamestate)st;
    if (isv2 && !g.skill_->deserialize(f, g)) return false;  // V2：恢复技能状态段
    return true;
}
