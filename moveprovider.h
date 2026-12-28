#ifndef MOVE_PROVIDER_H
#define MOVE_PROVIDER_H

// ============================================================
//  moveprovider —— 出招者抽象（Controller 层的策略模式）
//  人类（鼠标）和电脑（贪心AI）都是"出招者"：每帧被问一次
//  nextmove()，准备好了就交出一手棋，没准备好返回 false。
//  Controller 不关心招法从哪来，只认这个接口 —— 新增一种玩家
//  （如第二 AI、联机对手）只需新增一个子类，零改动既有代码
//  （开闭原则）。所有实现都不改 Model 数据，只产出"一手棋"。
// ============================================================

class game;

class moveprovider {
public:
    virtual ~moveprovider() {}
    // 出一手棋：准备好返回 true 并通过引用带出 (fx,fy)->(tx,ty)；
    // 没准备好（人类还没点、AI 在冷却、不该自己出手）返回 false
    virtual bool nextmove(int& fx, int& fy, int& tx, int& ty) = 0;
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

// ---------- 策略二：电脑出招者（蓝方）----------
// 贪心：能吃就吃最大的子；不能吃就从合法着法里随机挑一步。
// 出手节奏：轮到自己后先"思考" THINK_FRAMES 帧再落子；
// 每次出手后自动重新装填冷却，所以"你走一步 → 稍等 → 电脑再走"。
class aigreedy : public moveprovider {
public:
    explicit aigreedy(const game& g);
    void reset();                                  // 重新开始冷却计时
    bool nextmove(int& fx, int& fy, int& tx, int& ty) override;
private:
    static constexpr int THINK_FRAMES = 60;        // 思考延迟（约 1 秒 @60帧）
    const game& game_;
    int cooldown_ = THINK_FRAMES;                  // 出手倒计时（帧）
};

#endif // MOVE_PROVIDER_H
