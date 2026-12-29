// ============================================================
//  skill.h —— 创新点模块声明（增益多态类族 + 风向跳河）
//  隔离设计：全部技能逻辑集中在本文件与 skill.cpp，
//  原有 piece / board 零改动，game 只留少量单行钩子和 friend。
//  命名规范：类名/函数名全小写连写，成员变量尾下划线，枚举值全大写。
// ============================================================
#ifndef skill_h
#define skill_h

#include "piece.h"
#include <iosfwd>   // std::ostream / std::istream 前向声明
#include <map>

class game;         // 前向声明，避免与 game.h 循环包含

// ---------- 技能编号 ----------
enum skillid {
    SKILL_SHIELD,   // 金钟罩：己方一兽本回合免被吃
    SKILL_POWER     // 神兵附体：己方一兽战力 +2
};

// ---------- 增益类型 ----------
enum buffkind {
    BUFF_SHIELD,
    BUFF_POWER
};

// ---------- 风向 ----------
enum winddir {
    WIND_CALM, WIND_NORTH, WIND_SOUTH, WIND_WEST, WIND_EAST
};
enum windside {
    WS_BOTH, WS_RED, WS_BLUE
};

// 风向状态：只影响狮虎跳河（36c 最简版）
struct windstate {
    winddir  dir_;        // 当前风向
    windside favor_;      // 受益方
    int      turnsleft_;  // 本阵风还剩几回合
};

// ============================================================
//  增益多态类族：抽象基类 + 两个派生类（答辩锚定继承与多态）
//  通过基类指针调用虚函数，game::caneat 不认识具体派生类。
// ============================================================
struct buff {
    virtual ~buff();
    virtual buffkind kind() const = 0;
    virtual int  powerbonus() const { return 0; }      // 战力加成，默认 0
    virtual bool immune()     const { return false; }  // 是否免被吃，默认否
    virtual int  turnsleft()  const = 0;
    virtual void tick()             = 0;               // 回合递减
};

// 金钟罩：免疫被吃
struct shieldbuff : public buff {
    explicit shieldbuff(int turns);
    buffkind kind()      const override;
    bool     immune()    const override;
    int      turnsleft() const override;
    void     tick()            override;
private:
    int turns_;
};

// 神兵附体：战力 +2
struct powerbuff : public buff {
    powerbuff(int bonus, int turns);
    buffkind kind()       const override;
    int      powerbonus() const override;
    int      turnsleft()  const override;
    void     tick()             override;
private:
    int bonus_;
    int turns_;
};

// ============================================================
//  skill —— 技能系统总控
//  friend of game：直接读写 board_ / owned_ / currentside_
// ============================================================
class skill {
public:
    explicit skill(game& g);
    ~skill();

    void reset();                                     // 重开时清空 buff、重置次数与风
    void onturn();                                    // 换边时调：递减 buff / 刷新风
    bool useskill(side s, int id, int x, int y);      // 放技能入口

    // 供 game.cpp 各钩子调用的只读判定
    bool immune(const piece& p) const;                // 该兽是否套了金钟罩
    int  bonus(const piece& p)  const;                // 该兽的战力加成
    bool effectivebeat(const piece& att, const piece& def) const; // 带加成的战力比较
    bool allowjump(const piece& p, int dx, int dy) const;  // 跳河是否符合风向

    const windstate& getwind() const;
    int usesleft(side s, int id) const;        // 该方某个技能的剩余次数
    int usesleft(side s) const;                // 该方两个技能的剩余总次数

    // 供 saveload.cpp 调用（V2 存档追加段）
    void serialize(std::ostream& f) const;
    bool deserialize(std::istream& f, const game& g);

private:
    void refreshwind();
    void clearbuffs();

    game& g_;
    windstate wind_;
    int usesleft_[2][2];                       // [side][skillid]：每方每种技能各 3 次
    std::map<const piece*, buff*> buffs_;      // 增益挂在兽上，不动 piece 类
};

#endif
