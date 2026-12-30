#ifndef MOVE_PROVIDER_H
#define MOVE_PROVIDER_H

// ============================================================
//  moveprovider —— 出招者抽象（Controller 层的策略模式）
//  人类（鼠标）和电脑（搜索 AI）都是"出招者"：每帧被问一次
//  nextmove()，准备好了就交出一手棋，没准备好返回 false。
//  Controller 不关心招法从哪来，只认这个接口 —— 新增一种玩家
//  （如第二 AI、联机对手）只需新增一个子类，零改动既有代码
//  （开闭原则）。所有实现都不直接改 Model 数据，只产出"一手棋"
//  或"一次技能施放"，由 Controller 的统一管道执行。
// ============================================================

class game;

class moveprovider {
public:
    virtual ~moveprovider() {}
    // 出一手棋：准备好返回 true 并通过引用带出 (fx,fy)->(tx,ty)；
    // 没准备好（人类还没点、AI 在冷却、不该自己出手）返回 false
    virtual bool nextmove(int& fx, int& fy, int& tx, int& ty) = 0;
    // 可选的"走子前技能"：人类走界面按钮，AI 在此给出技能决策；
    // 默认不施放，不影响人类策略。
    // [[maybe_unused]]：默认实现用不到这三个出参，但签名要固定给派生类覆盖
    virtual bool nextskill([[maybe_unused]] int& id,
                           [[maybe_unused]] int& x,
                           [[maybe_unused]] int& y) { return false; }
};

// ---------- 策略一：人类出招者 ----------
// 鼠标点击是"事件"，走子管道是"每帧轮询" —— humanpicker 把事件
// 存成一手待走的棋，下一帧被管道消费（60 帧下延迟 1 帧，不可感知）
class humanpicker : public moveprovider {
public:
    void offer(int fx, int fy, int tx, int ty);   // 鼠标路径投喂
    void clear();                                  // 悔棋/重开/读档后作废
    bool nextmove(int& fx, int& fy, int& tx, int& ty) override;
private:
    bool has_ = false;
    int  fx_ = 0, fy_ = 0, tx_ = 0, ty_ = 0;
};

// ---------- 策略二：电脑出招者（蓝方，Alpha-Beta 搜索 AI）----------
// 只读 Model 的公开接口，在内部值类型棋盘快照上做 Alpha-Beta 极小极大
// 搜索（深度 4 + 吃子排序剪枝），配合子力/推进/兽穴/陷阱/威胁评估；
// 技能模式下还会按收益评估金钟罩（保高价值受威胁兽）与神兵附体
// （打开吃子/强化进攻），交给 Controller 的 doTrySkill 统一执行。
// 出手节奏：轮到自己后冷却 THINK_FRAMES 帧再落子；施放技能后
// 额外等待 SKILL_PAUSE_FRAMES 帧，让玩家看清技能提示再走子。
class aigreedy : public moveprovider {
public:
    explicit aigreedy(const game& g);
    void reset();                                  // 重新开始冷却计时
    bool nextmove(int& fx, int& fy, int& tx, int& ty) override;
    bool nextskill(int& id, int& x, int& y) override;
private:
    static constexpr int THINK_FRAMES       = 45;  // 思考延迟（约 0.75s @60帧）
    static constexpr int SKILL_PAUSE_FRAMES = 24;  // 放技能后到走子的停顿
    static constexpr int SEARCH_DEPTH       = 4;   // Alpha-Beta 搜索深度
    const game& game_;
    int  cooldown_ = THINK_FRAMES;
    bool skilldone_ = false;                       // 本回合是否已做过技能决策
};

#endif // MOVE_PROVIDER_H
