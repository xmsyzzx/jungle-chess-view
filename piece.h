// ============================================================
//  piece.h —— 棋子类声明（示范：头文件怎么写）
//  文件名和类名一致：piece 类 → piece.h（声明）+ piece.cpp（实现）
// ============================================================

// ---------- 写法 1：头文件保护（include guard）----------
// 作用：防止同一个头文件被 #include 多次，导致"重复定义"报错。
// 这是每个 .h 文件的第一件事，必须写。
#ifndef piece_h
#define piece_h

#include <string>   // 用到了 std::string，所以要包含它

// ---------- 写法 2：枚举 enum ----------
// 用一组有名字的常量代替"魔法数字"，可读性高、不易写错。
// 默认值从 0 开始递增，这里按战力从小到大排，elephant 最大。
enum rank {
    MOUSE, CAT, DOG, WOLF, LEOPARD, TIGER, LION, ELEPHANT
};

enum side {
    RED,    // 红方
    BLUE    // 蓝方
};

// ---------- 写法 3：类声明 class ----------
class piece {
public:
    // ---------- 构造函数：创建对象时初始化数据成员 ----------
    piece(rank r, side s, int x, int y);

    // ---------- 虚析构函数 ----------
    // 有虚函数的类，析构函数一定要写 virtual，
    // 否则用"基类指针"删除"派生类对象"时会出错。
    virtual ~piece();

    // ---------- getter（只读访问器）----------
    // 函数末尾的 const 表示"这个函数不会修改对象的数据"。
    // 数据成员设成 private，外部只能通过 getter 读 —— 这就是封装。
    rank getrank() const;
    side getside() const;
    int  getx() const;
    int  gety() const;
    bool isalive() const;

    // ---------- setter（写访问器）----------
    void setpos(int x, int y);        // 改坐标
    void setalive(bool alive);        // 改存活状态

    // ==================================================
    // ---------- 写法 4：虚函数（多态的核心）----------
    // virtual 关键字让派生类可以"覆盖(override)"这个函数。
    // 通过基类指针调用时，会自动调用派生类自己的版本。
    // ==================================================

    // 纯虚函数：只声明不实现，写 "= 0"。
    // 含纯虚函数的类叫"抽象类"，不能直接 new，只能被继承。
    // 每个派生类都必须实现它（这里：返回自己的名字）。
    virtual std::string name() const = 0;

    // 普通虚函数 + 默认实现：按战力大小判断能不能吃。
    // 派生类可以覆盖（如鼠吃象），也可以直接用默认版本。
    virtual bool cancapture(const piece& other) const;

    // 能否下水：默认不能，只有鼠覆盖成 true。
    // 函数体直接写在类内，等价于"内联"。
    virtual bool canswim() const { return false; }

    // 能否跳河：默认不能，只有狮、虎覆盖成 true。
    virtual bool canjumpriver() const { return false; }

protected:
    // ---------- 写法 5：三种访问控制 ----------
    // public    : 谁都能访问
    // protected : 只有自己和派生类能访问（外部不能）
    // private   : 只有自己能访问
    // 数据成员放 protected，是为了让派生类（8 种兽）能直接读，
    // 同时又挡住外部乱改。成员变量用尾部下划线区分局部变量。
    rank rank_;
    side side_;
    int  x_;
    int  y_;
    bool alive_;
};

// ============================================================
// ---------- 写法 6：继承 ----------
// "class 子类 : public 父类" 表示公有继承（is-a：鼠是一种兽）。
// 只覆盖自己需要的虚函数，其余用基类默认实现。
// 末尾的 override 关键字是提醒编译器"我在覆盖基类的虚函数"，
// 写错了（比如函数名拼错）会直接编译报错，强烈建议加上。
// ============================================================

class mouse : public piece {
public:
    mouse(side s, int x, int y);
    std::string name() const override;                       // 纯虚函数，必须实现
    bool cancapture(const piece& other) const override;      // 覆盖：能吃象
    bool canswim() const override { return true; }           // 覆盖：能下水
};

class cat : public piece {
public:
    cat(side s, int x, int y);
    std::string name() const override;
    // cancapture / canswim / canjumpriver 都用基类默认，不用重写
};

class dog : public piece {
public:
    dog(side s, int x, int y);
    std::string name() const override;
};

class wolf : public piece {
public:
    wolf(side s, int x, int y);
    std::string name() const override;
};

class leopard : public piece {
public:
    leopard(side s, int x, int y);
    std::string name() const override;
};

class tiger : public piece {
public:
    tiger(side s, int x, int y);
    std::string name() const override;
    bool canjumpriver() const override { return true; }      // 覆盖：能跳河
};

class lion : public piece {
public:
    lion(side s, int x, int y);
    std::string name() const override;
    bool canjumpriver() const override { return true; }      // 覆盖：能跳河
};

class elephant : public piece {
public:
    elephant(side s, int x, int y);
    std::string name() const override;
    bool cancapture(const piece& other) const override;      // 覆盖：不能吃鼠
};

#endif  // piece_h   ← 和开头的 #ifndef 对应，收尾
