#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

// ============================================================
// GameController —— 成员 C（Controller：交互 + 调度）· v4
// 职责：做"桥梁"。接收输入 → 调 Model 改数据 → 让 View 刷新。
// 铁律：数据流单向，Controller 是 Model 和 View 之间唯一的连接点。
//
// v4：按 B 实际交付的 renderer.h 对齐（Renderer 仓库 v14）：
//   - 坐标换算 / 棋盘尺寸 全部改用 B 的静态常量与 pixelToCell（单一事实来源）
//   - "再来一局"改用 B 状态面板上画好的 RESTART 按钮（hitRestartButton）
//     （B 的 v8 已移除画出来的存/读档按钮 → 存/读/悔棋/人机切换走键盘 S/L/U/N）
//   - 生命周期改走 renderer 的 init()/shouldClose()/shutdown()
//   - 接入 B 的高亮：setSelection(可走格) + setCaptureTargets(可吃格)
//   - 接入 B 的 MOVE LOG 面板：setMoveLog(每步一行 ASCII)
//   - 其余（悔棋/人机/棋谱/状态机/动作复用）沿用 v3，详见下
// ============================================================

#include <string>
#include <vector>
#include <utility>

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

    // 主循环：init → 快捷键/鼠标/AI → 推送界面状态 → render → shutdown
    void run();

private:
    // ---- 内部状态机（Controller 管的只是"界面流转"，不代表棋局本身）----
    // PHASE_PLAYING：对局中，接受选子/走子
    // PHASE_OVER   ：棋局结束，棋盘冻结，只接受按钮/快捷键
    enum ctrlphase { PHASE_PLAYING, PHASE_OVER };
    ctrlphase phase_;

    game&     game_;          // Model：只调公开接口，绝不直接改棋盘数据
    renderer& renderer_;      // View：只调 push 系列和 render 让它刷新

    // 选中态是 Controller 自己的状态（铁律 2：不塞进 Model）
    int  selx_, sely_;        // 当前选中的棋子坐标（列 0~6，行 0~8）
    bool hasselection_;       // 是否已选中

    // ---- 功能状态（v3）----
    bool aimode_;                        // true=人机（蓝方电脑），false=人人
    int  aicooldown_;                    // AI 出手倒计时（帧）
    std::vector<std::string> undostack_; // 悔棋快照文件名栈（后进先出）

    // ---- v4 新增：喂给 B 状态面板的展示数据 ----
    std::vector<std::pair<int, int> > targets_;    // 选中兽的可走格（高亮）
    std::vector<std::pair<int, int> > caps_;       // 其中可吃格（橙色标记）
    std::vector<std::string> panellines_;          // MOVE LOG 行（ASCII，最多留 8 条）
    int step_;                                     // 步数（面板 STEP 显示用）

    // 选中后重算 targets_ / caps_（合法性全问 Model 的 islegalmove）
    void refreshTargets();

    // 每帧把 Controller 拥有的界面状态推给 View（View 只读，不回传）
    void pushFrameUI();

    // ---- 走子管道：人类和 AI 共用（单向数据流的同一入口）----
    // = 快照 → trymove → 入悔棋栈 → 记棋谱/面板行 → processTurn
    bool doTryMove(int fx, int fy, int tx, int ty);

    // 人类选子/走子核心逻辑（未选中→选子；已选中→换选/走子/取消）
    void onCellClicked(int x, int y);

    // 走完一步后：game_.checkwin() 判胜 → 结束则进 PHASE_OVER，否则 switchturn
    void processTurn();

    // ---- 动作函数：按钮和快捷键共用（不写两份逻辑）----
    void restartRound();      // 再来一局：game_.restart() + 清选中/快照栈 + 回 PLAYING
    void doSave();            // 存档：saveload::save（S 键）
    void doLoad();            // 读档：saveload::load + 同步 phase_ + 清快照栈（L 键）
    void doUndo();            // 悔棋：回滚快照；人机模式连电脑那步一起撤（U 键）
    void toggleAi();          // 人机/人人切换（N 键）
    void aiMove();            // 电脑走一步：贪心吃大子，否则随机走

    static constexpr int AI_DELAY_FRAMES = 45;  // AI 思考延迟（约 0.75 秒 @60帧）
};

#endif // GAME_CONTROLLER_H
