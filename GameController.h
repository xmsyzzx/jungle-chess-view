#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

// ============================================================
// GameController —— 成员 C（Controller：交互 + 调度）· v3
// 职责：做"桥梁"。接收输入 → 调 Model 改数据 → 让 View 刷新。
// 铁律：数据流单向，Controller 是 Model 和 View 之间唯一的连接点。
//
// v3 功能包（全部只用 A/B 已有接口实现，一行 Model/View 接口都不用改）：
//   1. 悔棋（多步）：走子前把棋局快照存成文件，悔棋 = 读回上一个快照
//      —— 复用 A 的 saveload::save / load，文件 I/O 评分点二次命中
//   2. 人机对战：蓝方电脑 = 一个"自动输入源"，和鼠标共用同一条走子管道
//      —— 只用 game 的公开查询（islegalmove / caneat / pieceat）+ trymove
//   3. 棋谱记录：每步追加进 moves.log，兽名经基类指针调 name() 取得
//      —— 继承多态评分点在 Controller 层露脸
//   4. 人机/人人一键切换（按钮 + N 键）
//   （v2 的状态机 / 数据驱动按钮 / 快捷键与按钮共用动作，全部保留）
// ============================================================

#include <string>
#include <vector>

// 前向声明：头文件里只持有"引用"，不需要完整定义（低耦合）
class game;
class renderer;   // ⚠️ 按全组小写风格假设 B 的类名是 renderer；若实际用 Renderer，改 2 处

class GameController {
public:
    // 通过引用持有两个对象（铁律 1：用引用/指针，不用全局变量）
    GameController(game& g, renderer& r);

    GameController(const GameController&) = delete;
    GameController& operator=(const GameController&) = delete;

    // 鼠标像素坐标 → [按钮层] → [棋盘层] 的路由入口
    void handleClick(int mouseX, int mouseY);

    // 主循环：快捷键 → 鼠标 → AI 回合 → 推送界面状态 → render 刷新
    void run();

private:
    // ---- 内部状态机（Controller 管的只是"界面流转"，不代表棋局本身）----
    // PHASE_PLAYING：对局中，接受选子/走子
    // PHASE_OVER   ：棋局结束，棋盘冻结，只接受按钮/快捷键
    // 同步点：processTurn 判出胜负后置 OVER；重开 / 读档 / 悔棋后按棋局实况同步
    enum ctrlphase { PHASE_PLAYING, PHASE_OVER };
    ctrlphase phase_;

    game&     game_;          // Model：只调公开接口，绝不直接改棋盘数据
    renderer& renderer_;      // View：只调 setctrlinfo / render 让它刷新

    // 选中态是 Controller 自己的状态（铁律 2：不塞进 Model）
    int  selx_, sely_;        // 当前选中的棋子坐标（列 0~6，行 0~8）
    bool hasselection_;       // 是否已选中

    // ---- 新功能状态 ----
    bool aimode_;                        // true=人机（蓝方电脑），false=人人
    int  aicooldown_;                    // AI 出手倒计时（帧），让人看清电脑走的哪步
    std::vector<std::string> undostack_; // 悔棋快照文件名栈（后进先出）

    // ---- 数据驱动的按钮表：加按钮 = 加一行 ----
    // 已和 B 的 Renderer.cpp / STATUS_BTNS 完全对齐（英文标签，全大写）。
    // 顺序必须和下面的 btnid 枚举一致；改动时两边一起改。
    struct button { int x, y, w, h; const char* label; };
    static constexpr button BUTTONS[] = {
        { 620, 612,  68, 40, "SAVE"    },
        { 696, 612,  68, 40, "LOAD"    },
        { 696, 660, 144, 40, "RESTART" },
        { 772, 612,  68, 40, "UNDO"    },
        { 620, 660,  68, 40, "AI"      },
    };
    enum btnid { BTN_SAVE = 0, BTN_LOAD, BTN_RESTART, BTN_UNDO, BTN_AI };
    bool hitbutton(int btn, int mouseX, int mouseY) const;

    // ---- 走子管道：人类和 AI 共用（单向数据流的同一入口）----
    // = 快照 → trymove → 入悔棋栈 → 记棋谱 → processTurn
    bool doTryMove(int fx, int fy, int tx, int ty);

    // 人类选子/走子核心逻辑（未选中→选子；已选中→换选/走子/取消）
    void onCellClicked(int x, int y);

    // 走完一步后：game_.checkwin() 判胜 → 结束则进 PHASE_OVER，否则 switchturn
    void processTurn();

    // ---- 动作函数：按钮和快捷键共用（不写两份逻辑）----
    void restartRound();      // 再来一局：game_.restart() + 清选中/快照栈 + 回 PLAYING
    void doSave();            // 存档：saveload::save
    void doLoad();            // 读档：saveload::load + 同步 phase_ + 清快照栈
    void doUndo();            // 悔棋：回滚快照；人机模式连电脑那步一起撤
    void toggleAi();          // 人机/人人切换
    void aiMove();            // 电脑走一步：贪心吃大子，否则随机走

    // ---- 常量 ----
    // 已和 B 的 renderer::CELL / BOARD_X / BOARD_Y 对齐（否则点格子会整体错位）
    static constexpr int CELL_SIZE      = 72;   // renderer::CELL
    static constexpr int BOARD_OFFSET_X = 60;   // renderer::BOARD_X
    static constexpr int BOARD_OFFSET_Y = 60;   // renderer::BOARD_Y
    static constexpr int COLS = 7;              // 列数：x ∈ [0, 6]
    static constexpr int ROWS = 9;              // 行数：y ∈ [0, 8]
    static constexpr int AI_DELAY_FRAMES = 45;  // AI 思考延迟（约 0.75 秒 @60帧）
};

#endif // GAME_CONTROLLER_H
