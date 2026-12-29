// ============================================================
//  game.cpp —— 规则引擎实现（对应 game.h）
//  职责：走法合法性 / 吃子 / 胜负判定 / 换边 / 重开。
//  布局约定：红方在上 y=0~2，蓝方在下 y=6~8，红方先走。
//  内存：owned_ 持有全部 16 只兽，统一 new / delete；棋盘只存指针。
//  规则：走一格 / 狮虎跳河 / 鼠下水 / 鼠吃象 / 陷阱降战力 /
//        不进自家兽穴 / 隔地形不互咬 / 进敌穴、吃光或困死判胜负。
// ============================================================
#include "game.h"
#include "skill.h"
#include <cstdlib>   // std::abs

namespace {
    bool inb(int x, int y) { return x >= 0 && x < 7 && y >= 0 && y < 9; }

    // 按等级 rank 造出对应的兽（多态：返回 piece*，实际是 8 种派生类之一）
    piece* makepiece(rank r, side s, int x, int y) {
        switch (r) {
            case MOUSE:    return new mouse(s, x, y);
            case CAT:      return new cat(s, x, y);
            case DOG:      return new dog(s, x, y);
            case WOLF:     return new wolf(s, x, y);
            case LEOPARD:  return new leopard(s, x, y);
            case TIGER:    return new tiger(s, x, y);
            case LION:     return new lion(s, x, y);
            case ELEPHANT: return new elephant(s, x, y);
            default:       return new elephant(s, x, y);
        }
    }

    // 初始布局表：按 rank 枚举顺序列出（红方在上 y=0~2，蓝方镜像在下 y=6~8）
    struct startpos { rank r; int x, y; };
    const startpos RED_START[8] = {
        { MOUSE,    0, 2 }, { CAT,      5, 1 }, { DOG,      1, 1 },
        { WOLF,     4, 2 }, { LEOPARD,  2, 2 }, { TIGER,    6, 0 },
        { LION,     0, 0 }, { ELEPHANT, 6, 2 },
    };
    const startpos BLUE_START[8] = {
        { MOUSE,    6, 6 }, { CAT,      1, 7 }, { DOG,      5, 7 },
        { WOLF,     2, 6 }, { LEOPARD,  4, 6 }, { TIGER,    0, 8 },
        { LION,     6, 8 }, { ELEPHANT, 0, 6 },
    };

    void findStart(side s, rank r, int& x, int& y) {
        const startpos* t = (s == RED) ? RED_START : BLUE_START;
        for (int i = 0; i < 8; ++i)
            if (t[i].r == r) { x = t[i].x; y = t[i].y; return; }
    }

    // 兽穴归属：y==0 是红穴，y==8 是蓝穴
    side denSide(int y) { return (y == 0) ? RED : BLUE; }
    // 陷阱归属：红方陷阱在 y<=1，蓝方陷阱在 y>=7
    side trapSide(int y) { return (y <= 1) ? RED : BLUE; }
}

// ---------- 生命周期 ----------
game::game() : skill_(new skill(*this)) {
    restart();   // 构造 = 重开一局：摆子和重开共用同一套逻辑
}

game::~game() {
    for (size_t k = 0; k < owned_.size(); ++k) delete owned_[k];
    owned_.clear();
}

void game::restart() {
    board_.init();                       // 铺地形 + 清空棋子指针

    if (owned_.empty()) {                // 第一次：new 出全部 16 只
        for (int i = 0; i < 8; ++i) {
            owned_.push_back(makepiece(RED_START[i].r,  RED,  RED_START[i].x,  RED_START[i].y));
            owned_.push_back(makepiece(BLUE_START[i].r, BLUE, BLUE_START[i].x, BLUE_START[i].y));
        }
    }

    // 全部复活归位（restart 复用同一批对象，不重复分配内存）
    for (size_t k = 0; k < owned_.size(); ++k) {
        piece* p = owned_[k];
        int x, y;
        findStart(p->getside(), p->getrank(), x, y);
        p->setpos(x, y);
        p->setalive(true);
        board_.getcell(x, y).p = p;
    }

    currentside_ = RED;
    state_ = RUNNING;
    skill_->reset();                     // 技能钩子：重开清空增益、次数与风
}

// ---------- 只读查询 ----------
side game::getcurrentside() const { return currentside_; }
gamestate game::getstate()  const { return state_; }
bool game::isover()         const { return state_ != RUNNING; }
const board& game::getboard() const { return board_; }

side game::getwinner() const {
    if (state_ == RED_WIN)  return RED;
    if (state_ == BLUE_WIN) return BLUE;
    return currentside_;                 // 未结束/平局时无实际意义
}

// ---------- 吃子判定（战力 + 鼠吃象 + 陷阱降战力）----------
// 走 piece::cancapture 多态：鼠吃象、象不吃鼠、同类互吃都在派生类里，
// 这里只额外处理"陷阱降战力"这一条棋盘规则。
bool game::caneat(const piece& att, const piece& def) const {
    if (skill_->immune(def)) return false;   // 技能钩子：金钟罩免被吃

    // 敌兽站在"攻方"的陷阱里 → 战力视为 0，任何兽都能吃它
    if (board_.istrap(def.getx(), def.gety()) && trapSide(def.gety()) == att.getside())
        return true;

    if (skill_->bonus(att) != 0 || skill_->bonus(def) != 0)
        return skill_->effectivebeat(att, def);   // 技能钩子：带加成的战力比较

    return att.cancapture(def);          // 多态：自动处理鼠吃象 / 象不吃鼠 / 战力比较
}

// ---------- 走法合法性（普通一格 / 狮虎跳河 / 鼠下水，全在这判）----------
bool game::islegalmove(int fx, int fy, int tx, int ty) const {
    if (state_ != RUNNING) return false;
    if (!inb(fx, fy) || !inb(tx, ty)) return false;
    if (fx == tx && fy == ty) return false;

    const piece* p = board_.pieceat(fx, fy);
    if (p == nullptr || !p->isalive() || p->getside() != currentside_) return false;

    // 不进自家兽穴（进敌穴 = 胜利，允许）
    if (board_.isden(tx, ty) && denSide(ty) == p->getside()) return false;

    int dx = tx - fx, dy = ty - fy;
    bool aligned = (dx == 0 || dy == 0);
    int dist = std::abs(dx) + std::abs(dy);

    if (dist == 1) {
        // 普通一格，落到下面统一检查
    } else if (aligned && p->canjumpriver()) {
        if (!skill_->allowjump(*p, dx, dy)) return false;        // 技能钩子：风向跳河
        // —— 跳河：沿直线跨越连续水面，正好落在对岸第一块陆地 ——
        int sx = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
        int sy = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
        int cx = fx + sx, cy = fy + sy;
        while (inb(cx, cy) && board_.iswater(cx, cy)) {
            if (board_.pieceat(cx, cy) != nullptr) return false;   // 水面有兽（鼠）挡路
            cx += sx; cy += sy;
        }
        if (!inb(cx, cy) || cx != tx || cy != ty) return false;    // 必须正好到对岸
    } else {
        return false;                                              // 其余距离/方向不合法
    }

    // —— 目标格通用检查 ——
    bool toWater = board_.iswater(tx, ty);
    if (toWater && !p->canswim()) return false;                    // 只有鼠能下水

    const piece* d = board_.pieceat(tx, ty);
    if (d != nullptr && d->getside() == p->getside()) return false; // 不吃自己人
    if (d != nullptr) {
        // 隔地形不互咬：鼠在水里吃不了岸上的兽，岸上的也咬不到水里的鼠
        bool fromWater = board_.iswater(fx, fy);
        if (fromWater != toWater) return false;
        if (!caneat(*p, *d)) return false;
    }
    return true;
}

// ---------- 执行一步：先吃后移 ----------
bool game::trymove(int fx, int fy, int tx, int ty) {
    if (!islegalmove(fx, fy, tx, ty)) return false;

    piece* victim = board_.pieceat(tx, ty);
    if (victim != nullptr) {              // 能合法走进去 = 必定可吃
        victim->setalive(false);
        board_.removepiece(tx, ty);
    }

    board_.movepiece(fx, fy, tx, ty);
    piece* mover = board_.pieceat(tx, ty);
    if (mover != nullptr) mover->setpos(tx, ty);   // 兽坐标同步到新格子
    return true;
}

// ---------- 胜负判定：进敌穴 / 吃光 / 困死 ----------
void game::checkwin() {
    // 1. 有兽踩进敌方兽穴 → 该方立即获胜
    for (int x = 0; x < 7; ++x) {
        for (int y = 0; y < 9; ++y) {
            const piece* p = board_.pieceat(x, y);
            if (p != nullptr && board_.isden(x, y) && denSide(y) != p->getside()) {
                state_ = (p->getside() == RED) ? RED_WIN : BLUE_WIN;
                return;
            }
        }
    }

    // 2. 一方兽被吃光
    int redAlive = 0, blueAlive = 0;
    for (size_t k = 0; k < owned_.size(); ++k) {
        if (!owned_[k]->isalive()) continue;
        if (owned_[k]->getside() == RED) ++redAlive; else ++blueAlive;
    }
    if (redAlive == 0 && blueAlive == 0) { state_ = DRAW;     return; }
    if (redAlive == 0)                   { state_ = BLUE_WIN; return; }
    if (blueAlive == 0)                  { state_ = RED_WIN;  return; }

    // 3. 当前方无路可走 → 判负（全被困死）
    for (int fx = 0; fx < 7; ++fx) {
        for (int fy = 0; fy < 9; ++fy) {
            const piece* p = board_.pieceat(fx, fy);
            if (p == nullptr || p->getside() != currentside_) continue;
            for (int tx = 0; tx < 7; ++tx)
                for (int ty = 0; ty < 9; ++ty)
                    if (islegalmove(fx, fy, tx, ty)) return;   // 有一手可走就没输
        }
    }
    state_ = (currentside_ == RED) ? BLUE_WIN : RED_WIN;
}

// ---------- 换边 ----------
void game::switchturn() {
    currentside_ = (currentside_ == RED) ? BLUE : RED;
    skill_->onturn();                    // 技能钩子：递减增益、刷新风向
}

// ---------- 技能模块转发（game 对外只认自己的接口）----------
bool game::useskill(int id, int x, int y) {
    return skill_->useskill(currentside_, id, x, y);
}
int game::usesleft(side s) const {
    return skill_->usesleft(s);
}
int game::usesleft(side s, int id) const {
    return skill_->usesleft(s, id);
}
const skill& game::getskill() const {
    return *skill_;
}
