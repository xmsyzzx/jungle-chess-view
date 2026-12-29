#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

// ============================================================
// GameController —— 成员 C（Controller：交互 + 调度）· v7
// 职责：做"桥梁"。接收输入 → 调 Model 改数据 → 让 View 刷新。
// 铁律：数据流单向，Controller 是 Model 和 View 之间唯一的连接点。
//
// v7：全面对接 B 的 Renderer v20（菜单 v17/v18 + 规则页 + 暂停页 + 技能 UI）
//     与 A 的技能系统（skill.h / useskill）。
//
// 【Controller 拥有的三块状态，View 只展示、Model 不感知】
//   1. 屏幕流转（四页菜单 + 对局 + 暂停）
//        MENU_TITLE → MENU_RULE(CLASSIC/SKILLS) → MENU_MODE(PVP/PVE) → 对局
//        对局中按 ESC 或点 MENU → MENU_PAUSE（继续 / 回主菜单 / 音量 / 静音）
//   2. 规则与技能：skillmode_（经典/技能）决定技能是否可用；
//        skillarmed_（瞄准中）每帧推给 View（setskillarmed：-1/1/2），
//        View 据此高亮右侧技能卡的 SHIELD / POWER 按钮与己方可选兽；
//        两个鼠标按钮与 1/2 键共用 armShield/armPower，不复制技能逻辑
//   3. 商店与皮肤：积分 / 解锁 / 装备，每帧 setshopinfo 推送
//
// 【沿用 v5/v6 的机制】
//   · 策略模式出招者（moveprovider.h）：人类 / 电脑可互换
//   · 统一走子管道 doTryMove：快照 → trymove → 入栈 → 记谱 → 判胜换边
//   · 悔棋快照栈（复用 A 的存档接口，含技能状态）
//   · 键位指令表（数据驱动）
//   · 四相主循环：inputPhase → movePhase → uiPhase → viewPhase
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

    // 鼠标像素坐标的路由入口（菜单 / 对局按钮 / 暂停页 / 商店 / 棋盘）
    void handleClick(int mouseX, int mouseY);

    // 主循环四相：收输入 → 出招 → 推界面 → 渲染
    void run();

private:
    // ---- 主循环的四个相 ----
    void inputPhase();    // ESC / 键位表 / 鼠标
    void movePhase();     // 仅对局中：出招者 → 统一管道（暂停时完全冻结）
    void uiPhase();       // 推送商店/技能/选中/面板行
    void viewPhase();     // 菜单页 renderMenu(page)，对局页 render(game_, step_)

    // ---- 应用级状态机（Controller 拥有屏幕流转）----
    // PHASE_MENU   ：菜单（menu_page_ 取 renderer::MenuPage）
    // PHASE_PLAYING：对局中
    // PHASE_OVER   ：棋局已结束 —— 仍渲染棋盘，让 View 的胜利画面
    //                （彩带 + 胜利音乐 + 结算卡）能正常播放；
    //                此时棋盘不接受走子，但面板按钮（再来一局/悔棋/读档）可用
    // PHASE_PAUSED ：暂停/菜单（棋盘冻结，AI 不走子）
    enum ctrlphase { PHASE_MENU, PHASE_PLAYING, PHASE_OVER, PHASE_PAUSED };
    ctrlphase phase_;
    int  menu_page_;      // 菜单页：0 标题 / 1 规则 / 2 模式 / 3 暂停

    game&     game_;      // Model：只调公开接口，绝不直接改棋盘数据
    renderer& renderer_;  // View：只调 push 系列和 render/renderMenu 让它刷新

    // ---- 出招者（策略模式：人类与电脑可互换）----
    humanpicker human_;
    aigreedy    bot_;
    bool aimode_;         // 人机/人人

    // ---- 规则与技能（Controller 自己管规则开关，Model 无此接口）----
    bool skillmode_;      // false=经典（无技能）/ true=技能模式（含风向）
    int  skillarmed_;     // 瞄准中的技能：A 的 skillid(0/1)，-1=无

    // ---- 商店与皮肤 ----
    // 兑换规则（严格按 B 的 View 语义）：打完 3 局即可兑换圣诞皮肤。
    // View 文案 "PLAY 3 GAMES TO UNLOCK THE CHRISTMAS SKIN"，画 3 个进度点、
    // 显示 "POINTS x / 3"。points_ 即"已玩局数"，0..3 封顶后不再增长；
    // 兑换不消耗进度（解锁后保持 3/3）。
    int  points_;         // 已玩局数（显示用，0..3）
    bool unlocked_;       // 皮肤是否已兑换
    bool equipped_;       // 是否装备圣诞皮肤
    bool quit_;           // 菜单 QUIT → 退出主循环

    // 选中态（铁律 2：不塞进 Model）
    int  selx_, sely_;
    bool hasselection_;

    // ---- 功能状态 ----
    std::vector<std::string> undostack_;           // 悔棋快照文件名栈
    std::vector<std::pair<int, int> > targets_;    // 选中兽的可走格
    std::vector<std::pair<int, int> > caps_;       // 其中可吃格
    std::vector<std::string> panellines_;          // MOVE LOG 行（ASCII，最多 8 条）
    int step_;                                     // 步数
    int stuckframes_;                              // 电脑困死看门狗计数

    // ---- 屏幕与对局流转 ----
    void handleMenuClick(int mouseX, int mouseY);  // 菜单页按钮路由（含暂停页）
    void startRound(bool ai);                      // 从模式页进对局
    void backToMenu();                             // 回主菜单（标题页）
    void openPause();                              // ESC / MENU 按钮 → 暂停页
    void resumeGame();                             // 继续游戏
    void redeem();                                 // 兑换皮肤（连赢满 3 局才可）
    void loadShopState();                          // 读回连胜进度/解锁（shop.txt）
    void saveShopState();                          // 写回连胜进度/解锁（shop.txt）

    // 人类核心交互（技能瞄准优先，其次选子/换选/走子/取消）
    void onCellClicked(int x, int y);
    // 选中后重算可走/可吃格（合法性全问 Model 的 islegalmove）
    void refreshTargets();

    // 技能管道：人类按钮/快捷键与 AI 决策共用
    // = 快照 → useskill → 入悔棋栈 → 记棋谱/面板行（技能不换边）
    bool doTrySkill(int id, int x, int y);
    // 走子管道：人类和 AI 共用（单向数据流的同一入口）
    // = 快照 → trymove → 入悔棋栈 → 记棋谱/面板行 → processTurn
    bool doTryMove(int fx, int fy, int tx, int ty);
    // 走完一步后：checkwin 判胜 → 结束进 PHASE_OVER 并记积分，否则 switchturn
    void processTurn();
    // ---- 动作函数（键位表与面板按钮共用）----
    void restartRound();      // 再来一局（RESTART / R）
    void doSave();            // 存档（SAVE / S）
    void doLoad();            // 读档（LOAD / L）
    void doUndo();            // 悔棋（UNDO / U）；人机模式连电脑那步一起撤
    void toggleAi();          // 人机/人人切换（AI / N）
    void toggleSkin();        // 装备/卸下皮肤（SKIN / X，需已解锁）
    void equipSkin(bool on);  // 皮肤 equip 公共实现（菜单选择器 / 商店 / X 键）
    void armShield();         // 瞄准技能 1：金钟罩（右侧 SHIELD 按钮 / 1 键共用）
    void armPower();          // 瞄准技能 2：神兵附体（右侧 POWER 按钮 / 2 键共用）
    void armSkill(int id);    // 上面的公共实现：再按取消，与选子互斥
    void armSkillFor(int side, int id); // 指定方的技能瞄准（人机仅红方、人人按当前方）
};

#endif // GAME_CONTROLLER_H
