// ============================================================
//  moveprovider.cpp —— 出招者实现（Controller 层的策略模式）
//  两个策略都只读 Model 的公开接口，绝不直接改棋盘数据：
//    - humanpicker：只缓存鼠标点出来的一手
//    - aigreedy   ：在内部值类型棋盘快照上做 Alpha-Beta 搜索，
//                   生成一手棋 / 一次技能决策，交 Controller 执行
//  搜索规则与 Model（game.cpp / skill.cpp）逐条对齐：普通走一格、
//  狮虎跳河、鼠下水、鼠吃象、象不吃鼠、陷阱降战力、隔地形不互咬、
//  金钟罩免疫、神兵 +2、不进自家兽穴、进敌穴/吃光/困死判胜。
// ============================================================
#include "moveprovider.h"

#include "game.h"       // game：getcurrentside / isover / islegalmove / usesleft / getskill
#include "board.h"      // board：pieceat / iswater / istrap
#include "piece.h"      // piece：getside / isalive / getrank
#include "skill.h"      // skill：immune / bonus（只读）
#include <algorithm>    // sort / max / min
#include <cstdlib>      // rand
#include <vector>

constexpr int aigreedy::THINK_FRAMES;
constexpr int aigreedy::SKILL_PAUSE_FRAMES;
constexpr int aigreedy::SEARCH_DEPTH;

namespace {

const int W = 7, H = 9;
const int MATE = 1000000;
const int INF  = 2000000;
const int POWER_BONUS = 2;    // 与 skill.cpp 的 POWER_BONUS 对齐

// 子力价值：象最高但不能吃鼠，鼠能杀象且能下水，故鼠价值高于猫狗
const int VAL[8] = { 70, 110, 150, 200, 260, 330, 380, 460 };

enum terrain { T_LAND, T_WATER, T_TRAP, T_DEN };

struct simp {
    signed char side;    // -1 空, 0 RED, 1 BLUE
    signed char rank;    // 0..7 (MOUSE..ELEPHANT)
    signed char shield;  // 剩余免疫回合，0 = 无
    signed char power;   // 剩余战力加成回合，0 = 无
};

struct sim {
    simp c[W][H];
    int turn;            // 0 RED, 1 BLUE
};

struct smove {
    signed char fx, fy, tx, ty;
    int order;           // 着法排序分（吃子越大越先搜）
};

bool inb(int x, int y) { return x >= 0 && x < W && y >= 0 && y < H; }

terrain cellAt(int x, int y) {
    if (x == 3 && (y == 0 || y == 8)) return T_DEN;
    if ((x == 2 || x == 4) && (y == 0 || y == 8)) return T_TRAP;
    if (x == 3 && (y == 1 || y == 7)) return T_TRAP;
    if ((x == 1 || x == 2 || x == 4 || x == 5) && y >= 3 && y <= 5) return T_WATER;
    return T_LAND;
}

int trapOwner(int y) { return (y <= 1) ? RED : BLUE; }
int denOwner(int y)  { return (y == 0) ? RED : BLUE; }

// 导入真实棋局到值类型快照：只读，不触碰 Model 的任何指针
sim toSim(const game& g) {
    sim s;
    for (int x = 0; x < W; ++x)
        for (int y = 0; y < H; ++y)
            s.c[x][y] = simp{ -1, 0, 0, 0 };

    const board& b = g.getboard();
    const skill& sk = g.getskill();
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            const piece* p = b.pieceat(x, y);
            if (p == nullptr || !p->isalive()) continue;
            s.c[x][y].side  = static_cast<signed char>(p->getside());
            s.c[x][y].rank  = static_cast<signed char>(p->getrank());
            s.c[x][y].shield = sk.immune(*p) ? 2 : 0;
            s.c[x][y].power  = (sk.bonus(*p) > 0) ? 2 : 0;
        }
    }
    s.turn = static_cast<int>(g.getcurrentside());
    return s;
}

// 带技能与陷阱的吃子判定，逐条对齐 game::caneat / skill::effectivebeat
bool canBeat(const simp& att, const simp& def, int tx, int ty) {
    if (def.shield > 0) return false;                      // 金钟罩免疫
    if (cellAt(tx, ty) == T_TRAP && trapOwner(ty) == att.side)
        return true;                                        // 踩进攻方陷阱 → 战力 0
    if (att.power > 0 || def.power > 0) {
        int ar = att.rank + (att.power > 0 ? POWER_BONUS : 0);
        int dr = def.rank + (def.power > 0 ? POWER_BONUS : 0);
        if (att.rank == MOUSE)    return def.rank == ELEPHANT || ar >= dr;
        if (att.rank == ELEPHANT) return def.rank != MOUSE && ar >= dr;
        return ar >= dr;
    }
    // 无增益时与 piece::cancapture 多态一致
    if (att.rank == MOUSE)    return def.rank == ELEPHANT || att.rank >= def.rank;
    if (att.rank == ELEPHANT) return def.rank != MOUSE && att.rank >= def.rank;
    return att.rank >= def.rank;
}

// 走法合法性（深层搜索用；狮虎跳河放宽风向，根节点严格用 Model 判定）
bool legalFor(const sim& s, int side, int fx, int fy, int tx, int ty) {
    if (!inb(fx, fy) || !inb(tx, ty) || (fx == tx && fy == ty)) return false;
    const simp& a = s.c[fx][fy];
    if (a.side != side) return false;
    if (cellAt(tx, ty) == T_DEN && denOwner(ty) == side) return false;  // 不进自家兽穴

    const int dx = tx - fx, dy = ty - fy;
    const bool aligned = (dx == 0 || dy == 0);
    const int dist = std::abs(dx) + std::abs(dy);

    if (dist == 1) {
        // 普通一步
    } else if (aligned && (a.rank == TIGER || a.rank == LION)) {
        // 跨连续水面到对岸第一块陆地，水面不能有鼠挡路
        const int sx = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
        const int sy = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
        int cx = fx + sx, cy = fy + sy;
        while (inb(cx, cy) && cellAt(cx, cy) == T_WATER) {
            if (s.c[cx][cy].side != -1) return false;
            cx += sx; cy += sy;
        }
        if (!inb(cx, cy) || cx != tx || cy != ty) return false;
    } else {
        return false;
    }

    const bool fromWater = (cellAt(fx, fy) == T_WATER);
    const bool toWater   = (cellAt(tx, ty) == T_WATER);
    if (toWater && a.rank != MOUSE) return false;           // 只有鼠能下水

    const simp& d = s.c[tx][ty];
    if (d.side == side) return false;                        // 不吃自己人
    if (d.side != -1) {
        if (fromWater != toWater) return false;              // 隔地形不互咬
        if (!canBeat(a, d, tx, ty)) return false;
    }
    return true;
}

// 在快照上执行一步：先吃后移 → 换边 → 递减 buff（对齐 skill::onturn）
void apply(sim& s, const smove& m) {
    simp a = s.c[m.fx][m.fy];
    s.c[m.tx][m.ty] = a;
    s.c[m.fx][m.fy] = simp{ -1, 0, 0, 0 };
    s.turn ^= 1;
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            if (s.c[x][y].shield > 0) --s.c[x][y].shield;
            if (s.c[x][y].power  > 0) --s.c[x][y].power;
        }
    }
}

// 用真实 Model 的 islegalmove 生成根着法（风向/增益/免疫全部准确）
std::vector<smove> rootMoves(const game& g) {
    std::vector<smove> out;
    const board& b = g.getboard();
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            const piece* p = b.pieceat(x, y);
            if (p == nullptr || !p->isalive() || p->getside() != BLUE) continue;
            for (int tx = 0; tx < W; ++tx) {
                for (int ty = 0; ty < H; ++ty) {
                    if (!g.islegalmove(x, y, tx, ty)) continue;
                    const piece* d = b.pieceat(tx, ty);
                    int order = 0;
                    if (d != nullptr) order = VAL[d->getrank()] * 10;
                    if (cellAt(tx, ty) == T_DEN && denOwner(ty) == RED) order += 10000;
                    out.push_back(smove{
                        static_cast<signed char>(x), static_cast<signed char>(y),
                        static_cast<signed char>(tx), static_cast<signed char>(ty), order });
                }
            }
        }
    }
    return out;
}

void genMoves(const sim& s, int side, std::vector<smove>& out) {
    out.clear();
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            if (s.c[x][y].side != side) continue;
            for (int tx = 0; tx < W; ++tx) {
                for (int ty = 0; ty < H; ++ty) {
                    if (!legalFor(s, side, x, y, tx, ty)) continue;
                    int order = 0;
                    if (s.c[tx][ty].side != -1) order = VAL[s.c[tx][ty].rank] * 10;
                    if (cellAt(tx, ty) == T_DEN && denOwner(ty) != side) order += 10000;
                    out.push_back(smove{
                        static_cast<signed char>(x), static_cast<signed char>(y),
                        static_cast<signed char>(tx), static_cast<signed char>(ty), order });
                }
            }
        }
    }
    std::sort(out.begin(), out.end(),
              [](const smove& a, const smove& b) { return a.order > b.order; });
}

// 返回 BLUE 已胜 +MATE / RED 已胜 -MATE / 未结束 0；depthLeft 让早赢分更高
int terminal(const sim& s, int depthLeft) {
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            const simp& p = s.c[x][y];
            if (p.side == -1 || cellAt(x, y) != T_DEN) continue;
            if (denOwner(y) != p.side)
                return (p.side == BLUE) ? (MATE + depthLeft * 100)
                                        : (-MATE - depthLeft * 100);
        }
    }
    int nr = 0, nb = 0;
    for (int x = 0; x < W; ++x)
        for (int y = 0; y < H; ++y) {
            if (s.c[x][y].side == RED) ++nr;
            else if (s.c[x][y].side == BLUE) ++nb;
        }
    if (nr == 0) return MATE + depthLeft * 100;
    if (nb == 0) return -MATE - depthLeft * 100;
    return 0;
}

// 静态评估（BLUE 视角）：子力 + 推进/兽穴距离 + 陷阱 + 威胁
int evaluate(const sim& s) {
    int score = 0;
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            const simp& p = s.c[x][y];
            if (p.side == -1) continue;
            const int sign = (p.side == BLUE) ? 1 : -1;
            int v = VAL[p.rank];
            if (p.shield > 0) v += 45;
            if (p.power  > 0) v += 35;

            // 向前推进 + 逼近敌方兽穴（高阶子更看重突进）
            const int adv = (p.side == BLUE) ? (8 - y) : y;
            const int denDist = std::abs(x - 3) + ((p.side == BLUE) ? y : (8 - y));
            v += adv * 5;
            v += (11 - denDist) * ((p.rank >= TIGER) ? 9 : 4);
            if (x == 3) v += 8;                          // 中列陆桥机动性
            if (p.rank == MOUSE && cellAt(x, y) == T_WATER) v += 25;

            // 敌兽踩进我方陷阱 → 我方可无损吃掉，加分；反之扣分
            const terrain t = cellAt(x, y);
            if (t == T_TRAP && trapOwner(y) != p.side) v += 35;

            score += sign * v;
        }
    }

    // 威胁项：被敌方合法着法瞄准的兽按价值扣分（受金钟罩保护则免疫）
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            const simp& p = s.c[x][y];
            if (p.side == -1 || p.shield > 0) continue;
            const int foe = p.side ^ 1;
            bool threatened = false;
            for (int dx = -1; dx <= 1 && !threatened; ++dx) {
                for (int dy = -1; dy <= 1 && !threatened; ++dy) {
                    const int ex = x + dx, ey = y + dy;
                    if (!inb(ex, ey) || (dx == 0 && dy == 0)) continue;
                    if (s.c[ex][ey].side == foe && legalFor(s, foe, ex, ey, x, y))
                        threatened = true;
                }
            }
            if (threatened) score += (p.side == BLUE ? -1 : 1) * (VAL[p.rank] / 3);
        }
    }
    return score;
}

int alphabeta(sim& s, int depth, int alpha, int beta) {
    if (const int t = terminal(s, depth)) return t;
    if (depth <= 0) return evaluate(s);

    std::vector<smove> ms;
    genMoves(s, s.turn, ms);
    if (ms.empty())
        return (s.turn == BLUE) ? (-MATE - depth * 100) : (MATE + depth * 100);

    if (s.turn == BLUE) {
        int best = -INF;
        for (const smove& m : ms) {
            sim next = s;
            apply(next, m);
            best = std::max(best, alphabeta(next, depth - 1, alpha, beta));
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = INF;
        for (const smove& m : ms) {
            sim next = s;
            apply(next, m);
            best = std::min(best, alphabeta(next, depth - 1, alpha, beta));
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

// 某方是否有合法着法能走到 (x,y)（用于技能收益评估）
bool underAttack(const sim& s, int foe, int x, int y) {
    for (int ex = 0; ex < W; ++ex) {
        for (int ey = 0; ey < H; ++ey) {
            if (s.c[ex][ey].side == foe && legalFor(s, foe, ex, ey, x, y))
                return true;
        }
    }
    return false;
}

// 神兵附体对某只兽的直接收益：新打开的可吃目标 + 强化进攻 - 反吃风险
int powerGain(sim s, int x, int y) {
    const simp a = s.c[x][y];
    int before = 0, after = 0;
    for (int ex = 0; ex < W; ++ex) {
        for (int ey = 0; ey < H; ++ey) {
            if (s.c[ex][ey].side != RED) continue;
            if (legalFor(s, BLUE, x, y, ex, ey)) before += VAL[s.c[ex][ey].rank];
        }
    }
    s.c[x][y].power = POWER_BONUS;
    for (int ex = 0; ex < W; ++ex) {
        for (int ey = 0; ey < H; ++ey) {
            if (s.c[ex][ey].side != RED) continue;
            if (legalFor(s, BLUE, x, y, ex, ey)) after += VAL[s.c[ex][ey].rank];
        }
    }
    const int risk = underAttack(s, RED, x, y) ? (VAL[a.rank] / 3) : 0;
    return (after - before) * 3 / 2 + (after > 0 ? VAL[a.rank] / 4 : 0) - risk;
}

} // namespace

// ============================================================
//  humanpicker
// ============================================================
void humanpicker::offer(int fx, int fy, int tx, int ty) {
    fx_ = fx; fy_ = fy; tx_ = tx; ty_ = ty;
    has_ = true;
}

void humanpicker::clear() { has_ = false; }

bool humanpicker::nextmove(int& fx, int& fy, int& tx, int& ty) {
    if (!has_) return false;
    fx = fx_; fy = fy_; tx = tx_; ty = ty_;
    has_ = false;
    return true;
}

// ============================================================
//  aigreedy（Alpha-Beta 搜索 + 技能决策）
// ============================================================
aigreedy::aigreedy(const game& g) : game_(g) {}

void aigreedy::reset() {
    cooldown_ = THINK_FRAMES;
    skilldone_ = false;
}

bool aigreedy::nextskill(int& id, int& x, int& y) {
    if (game_.getcurrentside() != BLUE || game_.isover()) return false;
    // 两种技能各自独立 3 次：分别看蓝方剩余，不会因一种用完而封死另一种
    const int shieldLeft = game_.usesleft(BLUE, SKILL_SHIELD);
    const int powerLeft  = game_.usesleft(BLUE, SKILL_POWER);
    if (shieldLeft + powerLeft <= 0 || skilldone_) return false;
    skilldone_ = true;                    // 每回合最多评估一次，避免逐帧重复计算

    const sim s = toSim(game_);
    int bestGain = 0, bestId = -1, bestX = -1, bestY = -1;

    for (int px = 0; px < W; ++px) {
        for (int py = 0; py < H; ++py) {
            const simp& p = s.c[px][py];
            if (p.side != BLUE) continue;
            const int denDist = std::abs(px - 3) + py;
            const bool threat = underAttack(s, RED, px, py);

            // 金钟罩：保护正被威胁的高价值兽，或护送临近红穴的主力
            if (p.shield == 0 && shieldLeft > 0) {
                int gain = 0;
                if (threat && VAL[p.rank] >= 150)
                    gain = VAL[p.rank] * 7 / 10;
                else if (p.rank >= LION && denDist <= 4)
                    gain = VAL[p.rank] / 3;
                if (gain > bestGain) {
                    bestGain = gain; bestId = SKILL_SHIELD;
                    bestX = px; bestY = py;
                }
            }

            // 神兵附体：打开吃子或强化进攻
            if (p.power == 0 && powerLeft > 0) {
                const int gain = powerGain(s, px, py);
                if (gain > bestGain) {
                    bestGain = gain; bestId = SKILL_POWER;
                    bestX = px; bestY = py;
                }
            }
        }
    }

    const int need = (bestId == SKILL_POWER) ? 70 : 110;
    if (bestId < 0 || bestGain < need) return false;   // 收益不足则攒着技能次数
    id = bestId; x = bestX; y = bestY;
    cooldown_ = SKILL_PAUSE_FRAMES;    // 放完技能稍停，让玩家看清再走子
    return true;
}

bool aigreedy::nextmove(int& fx, int& fy, int& tx, int& ty) {
    if (game_.getcurrentside() != BLUE || game_.isover()) return false;
    if (cooldown_ > 0) { --cooldown_; return false; }

    const std::vector<smove> roots = rootMoves(game_);
    if (roots.empty()) return false;    // 被困死：交回 Controller 请 Model 判胜负

    const sim root = toSim(game_);
    int bestScore = -INF;
    std::vector<smove> best;
    for (const smove& m : roots) {
        sim next = root;
        apply(next, m);
        const int t = terminal(next, SEARCH_DEPTH - 1);
        const int sc = t ? t : alphabeta(next, SEARCH_DEPTH - 1, -INF, INF);
        if (sc > bestScore) {
            bestScore = sc;
            best.clear();
            best.push_back(m);
        } else if (sc == bestScore) {
            best.push_back(m);
        }
    }

    if (best.empty()) return false;    // 理论上不可达（roots 非空即必有候选），防御性保护
    const smove& chosen = best[static_cast<size_t>(std::rand()) % best.size()];
    fx = chosen.fx; fy = chosen.fy; tx = chosen.tx; ty = chosen.ty;
    skilldone_ = false;
    cooldown_ = THINK_FRAMES;
    return true;
}
