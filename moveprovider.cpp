// ============================================================
//  moveprovider.cpp —— 出招者实现（Controller 层的策略模式）
//  两个策略都只读 Model 的公开接口，绝不直接改棋盘数据：
//    - humanpicker：只缓存鼠标点出来的一手
//    - aigreedy   ：只查询 islegalmove / caneat / pieceat，产出一手
// ============================================================
#include "moveprovider.h"

#include "game.h"       // game：getcurrentside / isover / islegalmove / caneat / getboard
#include "board.h"      // board：pieceat
#include "piece.h"      // piece：getside / isalive / getrank
#include <cstdlib>      // rand
#include <vector>

// constexpr static 成员：类内初始化后仍需一处定义（C++14 要求），供 odr-use
constexpr int aigreedy::THINK_FRAMES;

// ---------------- humanpicker ----------------
void humanpicker::offer(int fx, int fy, int tx, int ty) {
    fx_ = fx; fy_ = fy; tx_ = tx; ty_ = ty;
    has_ = true;
}

void humanpicker::clear() {
    has_ = false;
}

bool humanpicker::nextmove(int& fx, int& fy, int& tx, int& ty) {
    if (!has_) return false;
    fx = fx_; fy = fy_; tx = tx_; ty = ty_;
    has_ = false;
    return true;
}

// ---------------- aigreedy ----------------
aigreedy::aigreedy(const game& g) : game_(g) {}

void aigreedy::reset() {
    cooldown_ = THINK_FRAMES;
}

bool aigreedy::nextmove(int& fx, int& fy, int& tx, int& ty) {
    // 只在"轮到蓝方且棋局未结束"时出手；冷却期间假装思考
    if (game_.getcurrentside() != BLUE || game_.isover()) return false;
    if (cooldown_ > 0) { --cooldown_; return false; }

    // 收集全部合法着法（跳河/下水/吃子全由 Model 的 islegalmove 一手包办）
    // 棋盘 7 列 × 9 行，与 A 的 board.h 布局一致
    struct cand { int fx, fy, tx, ty; int score; };
    std::vector<cand> cs;

    const board& b = game_.getboard();
    for (int x = 0; x < 7; ++x) {
        for (int y = 0; y < 9; ++y) {
            const piece* p = b.pieceat(x, y);
            if (p == nullptr || !p->isalive() || p->getside() != game_.getcurrentside())
                continue;

            for (int tx2 = 0; tx2 < 7; ++tx2) {
                for (int ty2 = 0; ty2 < 9; ++ty2) {
                    if (!game_.islegalmove(x, y, tx2, ty2)) continue;
                    int sc = 0;
                    const piece* d = b.pieceat(tx2, ty2);
                    if (d != nullptr && d->isalive() && d->getside() != p->getside()
                        && game_.caneat(*p, *d)) {
                        sc = 10 + static_cast<int>(d->getrank());   // 吃大子分高
                    }
                    cand c = { x, y, tx2, ty2, sc };
                    cs.push_back(c);
                }
            }
        }
    }

    if (cs.empty()) return false;   // 被困死：交回 Controller，由它请 Model 判胜负

    // 找最高分（吃子），同分里随机挑一个，避免每局走法一模一样
    int best = 0;
    for (size_t i = 0; i < cs.size(); ++i)
        if (cs[i].score > best) best = cs[i].score;

    std::vector<cand> top;
    for (size_t i = 0; i < cs.size(); ++i)
        if (cs[i].score == best) top.push_back(cs[i]);

    const cand& mv = top[rand() % top.size()];   // 随机性够用，不引入额外依赖
    fx = mv.fx; fy = mv.fy; tx = mv.tx; ty = mv.ty;
    cooldown_ = THINK_FRAMES;    // 出手后重新装填冷却：下一轮"你走 → 稍等 → 我走"
    return true;
}
