// ============================================================
//  piece.cpp —— 棋子类实现（对应 piece.h）
//  实现文件第一件事：#include 自己的头文件，让编译器核对声明与实现一致。
//  多态体现在：cancapture / canswim / canjumpriver 是虚函数，
//  mouse / elephant / tiger / lion 按需覆盖，其余用基类默认实现。
// ============================================================
#include "piece.h"

// ---------- 构造函数 + 初始化列表 ----------
piece::piece(rank r, side s, int x, int y)
    : rank_(r), side_(s), x_(x), y_(y), alive_(true) {
}

// 虚析构：有虚函数的基类必须有虚析构，保证用基类指针删派生类不漏删
piece::~piece() {
}

// ---------- getter / setter ----------
rank piece::getrank() const { return rank_; }
side piece::getside() const { return side_; }
int  piece::getx()    const { return x_; }
int  piece::gety()    const { return y_; }
bool piece::isalive() const { return alive_; }

void piece::setpos(int x, int y) { x_ = x; y_ = y; }
void piece::setalive(bool alive) { alive_ = alive; }

// ---------- 吃子默认实现（战力不小于对方即可吃，含同类互吃）----------
// rank 枚举按战力从小到大排列（MOUSE=0 ... ELEPHANT=7），
// 所以直接比数值大小即可。mouse / elephant 两个特例覆盖它。
// 注意：canswim() / canjumpriver() 在 piece.h 里已内联，这里不重复实现。
bool piece::cancapture(const piece& other) const {
    return rank_ >= other.rank_;
}

// ---------- 8 个派生类构造函数：初始化列表调基类构造 ----------
mouse::mouse(side s, int x, int y)       : piece(MOUSE, s, x, y) {}
cat::cat(side s, int x, int y)           : piece(CAT, s, x, y) {}
dog::dog(side s, int x, int y)           : piece(DOG, s, x, y) {}
wolf::wolf(side s, int x, int y)         : piece(WOLF, s, x, y) {}
leopard::leopard(side s, int x, int y)   : piece(LEOPARD, s, x, y) {}
tiger::tiger(side s, int x, int y)       : piece(TIGER, s, x, y) {}
lion::lion(side s, int x, int y)         : piece(LION, s, x, y) {}
elephant::elephant(side s, int x, int y) : piece(ELEPHANT, s, x, y) {}

// ---------- 纯虚函数 name()：各兽返回中文名（多态最直观的体现）----------
std::string mouse::name() const    { return "鼠"; }
std::string cat::name() const      { return "猫"; }
std::string dog::name() const      { return "狗"; }
std::string wolf::name() const     { return "狼"; }
std::string leopard::name() const  { return "豹"; }
std::string tiger::name() const    { return "虎"; }
std::string lion::name() const     { return "狮"; }
std::string elephant::name() const { return "象"; }

// ---------- override：两个"鼠象"特殊规则 ----------
// 鼠能吃象（也能吃同类鼠），但吃不了比自己大的猫狗狼豹虎狮。
bool mouse::cancapture(const piece& other) const {
    return other.getrank() == ELEPHANT || other.getrank() == MOUSE;
}

// 象战力最高，唯独不能吃鼠（"鼠吃象"的对称规则）。
bool elephant::cancapture(const piece& other) const {
    return other.getrank() != MOUSE;
}
