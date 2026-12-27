#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

// ============================================================
// GameController —— 成员 C（Controller：交互 + 调度）· v6
// 职责：做"桥梁"。接收输入 → 调 Model 改数据 → 让 View 刷新。
// 铁律：数据流单向，Controller 是 Model 和 View 之间唯一的连接点。
//
// v6：全面对接 A 的技能系统与 B 的菜单/商店/按钮（Renderer v17/v18）。
// Controller 拥有的三块新状态（View 只展示、Model 不知道）：
//   1. 菜单流 —— app 三态 SCREEN：MENU(标题页/模式页) / PLAYING / OVER。
//      菜单页与模式归属 Controller；菜单期间调 renderMenu() 替代 render()。
//   2. 技能释放 —— 1/2 键选技能进入瞄准，点己方活兽施放；
//      合法性/次数/重复挂 buff 全部由 Model 的 useskill 校验。
//   3. 圣诞商店 —— 积分（赢+3 / 输+1）、解锁（REDEEM 扣 6 分）、
//      装备（SKIN/菜单皮肤选择），每帧 setshopinfo 推送展示。
// 既有机制沿用 v5：策略模式出招者 / 统一走子管道 / 悔棋快照栈 /
// 键位指令表 / 四相主循环（详见下方与 moveprovider.h）。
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

    // 鼠标像素坐标的路由入口（菜单 / 面板按钮 / 商店 / 棋盘 按屏幕分流）
    void handleClick(int mouseX, int mouseY);

    // 主循环四相：收输入 → 出招 → 推界面 → 渲染
    void run();

private:
    // ---- 主循环的四个相 ----
    void inputPhase();    // ESC / 键位表 / 鼠标
    void movePhase();     // 仅对局中：出招者 → 统一管道
    void uiPhase();       // 推送商店/皮肤/选中/面板行
    void viewPhase();     // 菜单页 renderMenu(page)，对局页 render(game_, step_)

    // ---- 应用级状态机（Controller 拥有屏幕流转）----
    // PHASE_MENU   ：主菜单（menu_page_ 0=标题 1=选模式），不碰 Model
    // PHASE_PLAYING：对局中
    // PHASE_OVER   ：棋局结束，棋盘冻结，按钮/快捷键仍可用
    enum ctrlphase { PHASE_MENU, PHASE_PLAYING, PHASE_OVER };
    ctrlphase phase_;
    int  menu_page_;      // 菜单页（0=标题 1=选模式，值即 renderer::MenuPage）

    game&     game_;      // Model：只调公开接口，绝不直接改棋盘数据
    renderer& renderer_;  // View：只调 push 系列和 render/renderMenu 让它刷新

    // ---- 出招者（策略模式：人类与电脑可互换）----
    humanpicker human_;
    aigreedy    bot_;
    bool aimode_;         // 人机/人人（选模式时定，面板 AI 按钮可切）

    // ---- 技能释放（Controller 只管输入，校验全在 Model）----
    int skillarmed_;      // 已瞄准的技能（SKILL_SHIELD/SKILL_POWER，-1=无）

    // ---- 圣诞商店（积分规则归 Controller，View 只展示）----
    int  points_;         // 累计积分：赢一局 +3，输一局 +1
    bool unlocked_;       // 皮肤是否已兑换（REDEEM 扣 SHOP_COST 分）
    bool equipped_;       // 当前是否装备圣诞皮肤（驱动 setChristmasSkin）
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
    void handleMenuClick(int mouseX, int mouseY);  // 菜单页按钮路由
    void startRound(bool ai);                      // 从菜单进对局（定人机模式）
    void backToMenu();                             // ESC / 对局返回菜单
    void redeem();                                 // 兑换皮肤（扣积分）

    // 人类核心交互（技能瞄准优先，其次选子/换选/走子/取消）
    void onCellClicked(int x, int y);
    // 选中后重算可走/可吃格（合法性全问 Model 的 islegalmove）
    void refreshTargets();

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
    void armShield();         // 瞄准技能 1：金钟罩（免被吃 2 回合）
    void armPower();          // 瞄准技能 2：神兵附体（战力 +2，2 回合）
    void armSkill(int id);    // 上面的公共实现：再按取消，与选子互斥
};

#endif // GAME_CONTROLLER_H
