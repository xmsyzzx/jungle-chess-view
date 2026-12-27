#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

// ============================================================
// GameController —— 成员 C（Controller：交互 + 调度）· v5
// 职责：做"桥梁"。接收输入 → 调 Model 改数据 → 让 View 刷新。
// 铁律：数据流单向，Controller 是 Model 和 View 之间唯一的连接点。
//
// v5 架构（设计说明书可写三层）：
//   1. 策略模式 —— 出招者抽象（见 moveprovider.h）：
//      humanpicker（人类/鼠标）与 aigreedy（电脑/贪心）可互换，
//      Controller 只问 nextmove()，不知道对面是谁；
//      新增一种玩家 = 新增一个子类，零改动既有代码（开闭原则）。
//   2. 数据驱动 —— 键位是 {按键, 动作函数} 查表；快捷键与动作函数
//      完全解耦，加快捷键 = 加一行。
//   3. 管道复用 —— 人类和电脑的棋走同一条 doTryMove 管道
//      （快照 → trymove → 入悔棋栈 → 记棋谱 → 判胜换边）。
//   4. 主循环四相 —— inputPhase / movePhase / uiPhase / viewPhase。
//   其余（悔棋快照 / 棋谱 / 状态机 / 高亮推送）沿用 v4，职责不变。
// ============================================================

#include <string>
#include <vector>
#include <utility>

#include "moveprovider.h"   // 出招者策略（Controller 自己的继承体系）

// 前向声明：头文件里只持有"引用"，不需要完整定义（低耦合）
class game;
class renderer;

class GameController {
public:
    // 通过引用持有两个对象（铁律 1：用引用/指针，不用全局变量）
    GameController(game& g, renderer& r);

    GameController(const GameController&) = delete;
    GameController& operator=(const GameController&) = delete;

    // 鼠标像素坐标 → [RESTART 按钮] → [棋盘] 的路由入口
    void handleClick(int mouseX, int mouseY);

    // 主循环四相：收输入 → 出招 → 推界面 → 渲染
    void run();

private:
    // ---- 主循环的四个相（每相只做一类事，run() 一眼看懂）----
    void inputPhase();    // 键盘查表 + 鼠标路由
    void movePhase();     // 问当前出招者要一手棋 → 统一管道
    void uiPhase();       // 把 Controller 拥有的界面状态推给 View
    void viewPhase();     // renderer_.render(game_)

    // ---- 内部状态机（Controller 管的只是"界面流转"，不代表棋局本身）----
    // PHASE_PLAYING：对局中，接受选子/走子
    // PHASE_OVER   ：棋局结束，棋盘冻结，只接受按钮/快捷键
    enum ctrlphase { PHASE_PLAYING, PHASE_OVER };
    ctrlphase phase_;

    game&     game_;          // Model：只调公开接口，绝不直接改棋盘数据
    renderer& renderer_;      // View：只调 push 系列和 render 让它刷新

    // ---- 出招者（策略模式：人类与电脑可互换）----
    humanpicker human_;       // 人类策略：缓存鼠标点出来的一手
    aigreedy    bot_;         // 电脑策略：贪心 AI，冷却内藏
    bool aimode_;             // 人机/人人（面板显示 + 选策略用）
    bool xmas_;               // 圣诞皮肤开关（B 约定：开关归 Controller）
    int  stuckframes_;        // 人机模式下电脑迟迟未出手的帧数（困死检测）

    // 选中态是 Controller 自己的状态（铁律 2：不塞进 Model）
    int  selx_, sely_;        // 当前选中的棋子坐标（列 0~6，行 0~8）
    bool hasselection_;       // 是否已选中

    // ---- 功能状态 ----
    std::vector<std::string> undostack_;           // 悔棋快照文件名栈（后进先出）
    std::vector<std::pair<int, int> > targets_;    // 选中兽的可走格（高亮）
    std::vector<std::pair<int, int> > caps_;       // 其中可吃格（橙色标记）
    std::vector<std::string> panellines_;          // MOVE LOG 行（ASCII，最多留 8 条）
    int step_;                                     // 步数（面板 STEP 显示用）

    // 选中后重算 targets_ / caps_（合法性全问 Model 的 islegalmove）
    void refreshTargets();

    // 人类的核心交互（未选中→选子；已选中→换选/走子/取消）
    void onCellClicked(int x, int y);

    // 走子管道：人类和 AI 共用（单向数据流的同一入口）
    // = 快照 → trymove → 入悔棋栈 → 记棋谱/面板行 → processTurn
    bool doTryMove(int fx, int fy, int tx, int ty);

    // 走完一步后：game_.checkwin() 判胜 → 结束则进 PHASE_OVER，否则 switchturn
    void processTurn();

    // ---- 动作函数（键位表的目标，共用不复制）----
    void restartRound();      // 再来一局（RESTART 按钮 / R 键）
    void doSave();            // 存档（S 键）
    void doLoad();            // 读档（L 键）
    void doUndo();            // 悔棋（U 键）；人机模式连电脑那步一起撤
    void toggleAi();          // 人机/人人切换（N 键）
    void toggleSkin();        // 圣诞皮肤切换（X 键）
};

#endif // GAME_CONTROLLER_H
