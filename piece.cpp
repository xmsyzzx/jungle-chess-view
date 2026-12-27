// ============================================================
//  piece.cpp —— 棋子类实现
//  ⚠️ 临时替身：A 尚未交付 Model 实现，本文件由 C 代写以跑通整合 Demo。
//     A 正式交付 piece.cpp 后，直接整文件替换即可（签名与 piece.h 一一对应）。
//     2026-12-27
// ============================================================
#include "piece.h"

// ---------- 基类 piece ----------
piece::piece(rank r, side s, int x, int y)
    : rank_(r), side_(s), x_(x), y_(y), alive_(true) {
}

piece::~piece() {
    // 纯虚基类的虚析构：实际释放由 game 的 owned_ 统一做
}

rank piece::getrank() const { return rank_; }
side piece::getside() const { return side_; }
int  piece::getx()    const { return x_; }
int  piece::gety()    const { return y_; }
bool piece::isalive() const { return alive_; }

void piece::setpos(int x, int y)   { x_ = x; y_ = y; }
void piece::setalive(bool alive)   { alive_ = alive; }

// 默认吃子判定：战力不小于对方即可吃（同类互吃也走这里）
bool piece::cancapture(const piece& other) const {
    return rank_ >= other.rank_;
}

// ---------- 8 个派生类 ----------
mouse::mouse(side s, int x, int y) : piece(MOUSE, s, x, y) {}
std::string mouse::name() const { return "Mouse"; }
bool mouse::cancapture(const piece& other) const {
    if (other.getrank() == ELEPHANT) return true;   // 覆盖：鼠能吃象
    return rank_ >= other.getrank();                // 其余按战力（鼠最小，吃不了别的）
}

cat::cat(side s, int x, int y) : piece(CAT, s, x, y) {}
std::string cat::name() const { return "Cat"; }

dog::dog(side s, int x, int y) : piece(DOG, s, x, y) {}
std::string dog::name() const { return "Dog"; }

wolf::wolf(side s, int x, int y) : piece(WOLF, s, x, y) {}
std::string wolf::name() const { return "Wolf"; }

leopard::leopard(side s, int x, int y) : piece(LEOPARD, s, x, y) {}
std::string leopard::name() const { return "Leopard"; }

tiger::tiger(side s, int x, int y) : piece(TIGER, s, x, y) {}
std::string tiger::name() const { return "Tiger"; }

lion::lion(side s, int x, int y) : piece(LION, s, x, y) {}
std::string lion::name() const { return "Lion"; }

elephant::elephant(side s, int x, int y) : piece(ELEPHANT, s, x, y) {}
std::string elephant::name() const { return "Elephant"; }
bool elephant::cancapture(const piece& other) const {
    if (other.getrank() == MOUSE) return false;     // 覆盖：象不能吃鼠
    return rank_ >= other.getrank();
}
