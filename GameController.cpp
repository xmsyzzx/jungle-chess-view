// ============================================================
// GameController.cpp —— 控制器实现（成员 C）· v7
// 数据流（唯一正确方向）：
//   菜单：鼠标 → handleMenuClick → startRound(定人机模式)
//   对局：出招者(人类/电脑) → movePhase → doTryMove → game_.trymove(改数据)
//         → game_.checkwin / switchturn → renderer_.render(game_)（刷新）
//   技能：右侧 SHIELD / POWER 按钮（或 1、2 键）瞄准 → 点己方兽 → game_.useskill
//   暂停：冻结棋盘与 AI → renderMenu(MENU_PAUSE) → 继续/回主菜单/音量
// ============================================================
#include "GameController.h"

// .cpp 里需要完整定义，包含真实头文件
#include "game.h"       // game：trymove/islegalmove/caneat/checkwin/restart/useskill/usesleft
#include "board.h"      // board：pieceat
#include "piece.h"      // piece：getside / isalive / getrank / name()（多态）
#include "skill.h"      // skillid：SKILL_SHIELD / SKILL_POWER
#include "saveload.h"   // saveload：save / load（存读档 + 悔棋快照，V2 格式含技能状态）
#include "renderer.h"   // B 的 renderer：render/renderMenu/hit*Button/setctrlinfo/setshopinfo...
#include "raylib.h"     // 输入轮询与 SetExitKey（窗口归 B 管）。必须放 renderer.h 之后：
                        // renderer.h 已 #undef raylib 的 RED/BLUE/PI 宏，避免撞 A 的枚举
#include <fstream>      // 棋谱 moves.log

namespace {
    const char* const SAVE_PATH = "save.txt";   // 存档文件
    const char* const LOG_PATH  = "moves.log";  // 棋谱文件

    // 面板行用的等级代号（ASCII，B 的 MOVE LOG 只展示不解析）
    // 参数写 ::rank：A 的 saveload.h 里有 using namespace std，裸写 rank 会
    // 和 std::rank（<type_traits>）撞名（MSVC C2872）
    const char* rankCode(::rank r) {
        switch (r) {
            case MOUSE:    return "M";  case CAT:      return "C";
            case DOG:      return "D";  case WOLF:     return "W";
            case LEOPARD:  return "P";  case TIGER:    return "T";
            case LION:     return "L";  default:       return "E";
        }
    }

    // ---- Controller 自有的商店规则（严格按 B 的 View 语义）----
    // View 的文案是 "PLAY 3 GAMES TO UNLOCK THE CHRISTMAS SKIN" / "REDEEM AT
    // 3 POINTS"，画 3 个进度点、显示 "POINTS x / 3"，SHOP_COST = 3。
    // 因此这里的积分语义 = 打完的局数：每完成一局（不论胜负平局）+1，
    // 攒够 3 局可兑换圣诞皮肤；进度累计不归零，兑换也不消耗进度。
    const int SHOP_COST = 3;   // 与 View 的 SHOP_COST 一致（进度点个数 / 兑换门槛）

    // 商店状态文件：连胜进度与解锁跨程序重启保留（文件 I/O 评分点）
    const char* const SHOP_PATH = "shop.txt";

    // 电脑"困死"看门狗阈值：2 × AI 思考冷却(60 帧) = 120 帧仍不出手 → 判负
    const int STUCK_LIMIT_FRAMES = 120;
}

GameController::GameController(game& g, renderer& r)
    : phase_(PHASE_MENU), menu_page_(renderer::MENU_TITLE),
      game_(g), renderer_(r),
      human_(), bot_(g), aimode_(false),
      skillmode_(false), skillarmed_(-1),
      points_(0), unlocked_(false), equipped_(false), quit_(false),
      selx_(-1), sely_(-1), hasselection_(false),
      step_(0), stuckframes_(0) {
    // 棋盘初始化（摆子）是 Model 的事，在 game 构造时完成，不归我管。
    loadShopState();   // 读回上次的积分与解锁状态（跨程序重启保留进度）
}

// ------------------------------------------------------------
// 商店状态持久化（文件 I/O）
//   shop.txt 格式：两行 ASCII —— "points <n>" / "unlocked <0|1>"
//   points 存的是"已玩局数"，满 3 局可兑换圣诞皮肤
// ------------------------------------------------------------
void GameController::loadShopState() {
    std::ifstream f(SHOP_PATH);
    if (!f) return;                       // 首次运行没有该文件，正常
    std::string tag;
    int v = 0;
    while (f >> tag >> v) {
        if (tag == "points")   points_ = (v < 0) ? 0 : v;
        else if (tag == "unlocked") unlocked_ = (v != 0);
    }
}

void GameController::saveShopState() {
    std::ofstream f(SHOP_PATH);
    if (!f) return;
    f << "points " << points_ << "\n";
    f << "unlocked " << (unlocked_ ? 1 : 0) << "\n";
}

// ============================================================
//  主循环四相
// ============================================================
void GameController::run() {
    renderer_.init();
    // raylib 默认按 ESC 直接关窗，而 B 的 v17 约定"ESC 返回菜单"——
    // 输入归 Controller 管，这里关掉默认退出键，ESC 改由 inputPhase 处理。
    // （B 后续可挪进 renderer::init，届时此行删除即可）
    SetExitKey(0);

    while (!renderer_.shouldClose() && !quit_) {
        inputPhase();    // 1. 收输入
        movePhase();     // 2. 出招 → 统一走子管道（暂停/菜单时完全冻结）
        uiPhase();       // 3. 推送界面状态
        viewPhase();     // 4. 渲染（菜单页 / 对局页）
    }
    renderer_.shutdown();    // 析构里也会兜底调用（幂等）
}

// ------------------------------------------------------------
// 相 1：收输入。
//   ESC：对局中 → 暂停页；暂停中 → 继续；菜单中 → 无操作
//   键位表：只在对局页生效（暂停页音量按钮由鼠标点，键位不干扰）
//   鼠标：交路由入口按屏幕分流
// ------------------------------------------------------------
void GameController::inputPhase() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (phase_ == PHASE_PLAYING || phase_ == PHASE_OVER) openPause();
        else if (phase_ == PHASE_PAUSED)   resumeGame();
        return;   // 菜单页 ESC 不做处理（B 的菜单没有 ESC 约定）
    }

    // 全屏/最大化交给系统窗口右上角的最大化按钮，不再占用 F11：
    // View 以 FLAG_WINDOW_RESIZABLE 建窗，raylib 随系统缩放同步窗口尺寸，
    // hit*Button / pixelToCell 与 windowToLogical 自动保持逻辑坐标对齐。

    // 数据驱动的键位表：{按键, 动作函数}——加快捷键 = 加一行
    static const struct hotkey { int key; void (GameController::*fn)(); } HOTKEYS[] = {
        { KEY_R,     &GameController::restartRound },
        { KEY_S,     &GameController::doSave       },
        { KEY_L,     &GameController::doLoad       },
        { KEY_U,     &GameController::doUndo       },
        { KEY_N,     &GameController::toggleAi     },
        { KEY_X,     &GameController::toggleSkin   },
        { KEY_ONE,   &GameController::armShield    },   // 技能 1：金钟罩
        { KEY_TWO,   &GameController::armPower     },   // 技能 2：神兵附体
    };
    // 对局中与结束态都接受键位（结束后仍可 R 再来一局 / U 悔棋复活）
    if (phase_ == PHASE_PLAYING || phase_ == PHASE_OVER) {
        for (const hotkey& h : HOTKEYS)
            if (IsKeyPressed(h.key)) (this->*h.fn)();
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        // 全屏下窗口尺寸变化，但 View 的 hit*Button 与 pixelToCell 仍使用
        // 1000x900 逻辑坐标：先做窗口→逻辑换算，再交点击路由入口。
        int lx = 0, ly = 0;
        renderer_.windowToLogical(GetMouseX(), GetMouseY(), lx, ly);
        handleClick(lx, ly);
    }
}

// ------------------------------------------------------------
// 相 2：出招。Controller 不关心对面是人还是电脑——
// 按模式与当前回合选出招者，问它要一手棋，交给统一管道。
// 暂停时直接返回：棋盘与 AI 全部冻结。
// ------------------------------------------------------------
void GameController::movePhase() {
    if (phase_ != PHASE_PLAYING) { human_.clear(); return; }
    moveprovider& p = (aimode_ && game_.getcurrentside() == BLUE)
                        ? static_cast<moveprovider&>(bot_)
                        : static_cast<moveprovider&>(human_);

    // 技能规则下先问 AI 要不要放技能：与人类按钮/快捷键走同一条 doTrySkill 管道，
    // 技能不换边，所以本帧随后照常问一手走子（放完技能 AI 会自行短暂停顿）。
    if (skillmode_ && aimode_ && game_.getcurrentside() == BLUE) {
        int id = -1, sx = 0, sy = 0;
        if (bot_.nextskill(id, sx, sy)) doTrySkill(id, sx, sy);
    }

    int fx, fy, tx, ty;
    if (p.nextmove(fx, fy, tx, ty)) {
        doTryMove(fx, fy, tx, ty);           // 人类和电脑走同一条管道
        stuckframes_ = 0;
        return;
    }

    // 人机模式下电脑迟迟不出手（理论上只在"蓝方被困死"发生）
    // → 请 Model 判胜负（Provider 只产棋不判胜负，分工如此）
    // 阈值 = 2 × AI 思考冷却(60 帧)：超过两倍冷却仍无棋可走，判定为困死
    if (aimode_ && game_.getcurrentside() == BLUE && ++stuckframes_ > STUCK_LIMIT_FRAMES) {
        game_.checkwin();
        stuckframes_ = 0;
        if (game_.isover()) {
            hasselection_ = false;
            targets_.clear(); caps_.clear();
            phase_ = PHASE_OVER;   // 停在棋盘，让 View 播胜利画面
        }
    }
}

// ------------------------------------------------------------
// 相 3：推送界面状态。Controller 主动推、View 只读不回传。
// ------------------------------------------------------------
void GameController::uiPhase() {
    // 传原始窗口坐标：新版 renderer::setMousePos 内部已调用 windowToLogical，
    // 此处不可提前换算，否则悬停坐标会被转换两次。
    renderer_.setMousePos(GetMouseX(), GetMouseY());      // 按钮悬停/按下反馈
    renderer_.setshopinfo(points_, unlocked_, equipped_);  // 商店条（v16）
    renderer_.setChristmasSkin(equipped_);                 // 皮肤开关归 Controller

    // 技能模式与瞄准状态（B 的 v19/v20 约定）：
    //   setskillmode(true/false) —— 经典/技能规则，View 决定画不画技能 UI
    //   setskillarmed(id) —— A 的 skillid 是 0/1，View 要的是可见热键号 1/2，
    //                        -1 表示未瞄准（B 的注释明确要求 +1 转换）
    renderer_.setskillmode(skillmode_);
    renderer_.setskillarmed(skillarmed_ < 0 ? -1 : skillarmed_ + 1);

    if (phase_ == PHASE_PLAYING || phase_ == PHASE_OVER || phase_ == PHASE_PAUSED) {
        renderer_.setctrlinfo(hasselection_, selx_, sely_,
                              aimode_, !undostack_.empty());
        if (hasselection_) {
            renderer_.setSelection(selx_, sely_, targets_);   // 软绿框：可走
            renderer_.setCaptureTargets(caps_);               // 橙色双圈：可吃
        }
        renderer_.setMoveLog(panellines_);                    // MOVE LOG 面板
    }
}

// ------------------------------------------------------------
// 相 4：渲染。菜单页调 renderMenu 替代 render（B 的 v17 约定）。
// ------------------------------------------------------------
void GameController::viewPhase() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) {
        renderer_.renderMenu(menu_page_);
    } else {
        // PHASE_PLAYING 与 PHASE_OVER 都渲染棋盘：
        // 结束态必须继续调 render(game_)，View 才能触发胜利画面与胜利音乐
        renderer_.render(game_, step_);
    }
}

// ============================================================
//  输入路由：菜单页 / 暂停页 / 对局按钮 / 商店 / 棋盘
// ============================================================
void GameController::handleClick(int mouseX, int mouseY) {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) {
        handleMenuClick(mouseX, mouseY);
        return;
    }

    // —— 对局画面对局 MENU 入口（v20）：进暂停页 ——
    if (renderer::hitGameMenu(mouseX, mouseY)) { openPause(); return; }

    // —— 状态面板五按钮（v15，命中检测归 B，动作归我）——
    if (renderer::hitSaveButton(mouseX, mouseY))    { doSave();       return; }
    if (renderer::hitLoadButton(mouseX, mouseY))    { doLoad();       return; }
    if (renderer::hitUndoButton(mouseX, mouseY))    { doUndo();       return; }
    if (renderer::hitAiButton(mouseX, mouseY))      { toggleAi();     return; }
    if (renderer::hitRestartButton(mouseX, mouseY)) { restartRound(); return; }

    // —— 商店条两按钮（v16）：REDEEM 兑换 / SKIN 装备切换 ——
    if (renderer::hitRedeemButton(mouseX, mouseY))  { redeem();       return; }
    if (renderer::hitSkinButton(mouseX, mouseY))    { toggleSkin();   return; }

    // —— 棋盘（棋局结束后冻结，只留给按钮/快捷键处理）——
    if (phase_ != PHASE_PLAYING) return;

    // —— 棋盘右侧技能卡的可视化按钮：点一下 = 进入对应技能瞄准 ——
    // 命中矩形归 View 管，动作归我；命中后 return，避免穿透到棋盘逻辑。
    // 人机模式只显示/响应人类（RED）那一对按钮；人人模式两方各自有按钮。
    if (aimode_) {
        if (renderer::hitShieldButton(mouseX, mouseY)) { armSkillFor(RED, SKILL_SHIELD); return; }
        if (renderer::hitPowerButton(mouseX, mouseY))  { armSkillFor(RED, SKILL_POWER);  return; }
    } else {
        if (renderer::hitRedShieldButton(mouseX, mouseY))  { armSkillFor(RED,  SKILL_SHIELD); return; }
        if (renderer::hitRedPowerButton(mouseX, mouseY))   { armSkillFor(RED,  SKILL_POWER);  return; }
        if (renderer::hitBlueShieldButton(mouseX, mouseY)) { armSkillFor(BLUE, SKILL_SHIELD); return; }
        if (renderer::hitBluePowerButton(mouseX, mouseY))  { armSkillFor(BLUE, SKILL_POWER);  return; }
    }

    int gx, gy;
    if (!renderer::pixelToCell(mouseX, mouseY, gx, gy)) return;  // 棋盘外忽略

    onCellClicked(gx, gy);
}

// ------------------------------------------------------------
// 菜单页 + 暂停页按钮路由（Controller 拥有页面与模式，View 只画只报命中）
// ------------------------------------------------------------
void GameController::handleMenuClick(int mouseX, int mouseY) {
    if (menu_page_ == renderer::MENU_TITLE) {
        if (renderer::hitMenuStart(mouseX, mouseY))       { menu_page_ = renderer::MENU_RULE; return; }
        if (renderer::hitMenuSkinNormal(mouseX, mouseY))  { equipSkin(false); return; }
        if (renderer::hitMenuSkinXmas(mouseX, mouseY))    { equipSkin(true);  return; }  // 未解锁则忽略
        if (renderer::hitMenuQuit(mouseX, mouseY))        { quit_ = true;     return; }
        return;
    }

    if (menu_page_ == renderer::MENU_RULE) {
        // 规则选择：CLASSIC（无技能）/ SKILLS（含技能与风向）
        if (renderer::hitRuleClassic(mouseX, mouseY))  { skillmode_ = false; menu_page_ = renderer::MENU_MODE; return; }
        if (renderer::hitRuleSkills(mouseX, mouseY))   { skillmode_ = true;  menu_page_ = renderer::MENU_MODE; return; }
        if (renderer::hitRuleBack(mouseX, mouseY))     { menu_page_ = renderer::MENU_TITLE; return; }
        return;
    }

    if (menu_page_ == renderer::MENU_MODE) {
        if (renderer::hitMenuPvp(mouseX, mouseY))      { startRound(false); return; }  // 双人热座
        if (renderer::hitMenuPve(mouseX, mouseY))      { startRound(true);  return; }  // 人机对战
        if (renderer::hitModeBack(mouseX, mouseY))     { menu_page_ = renderer::MENU_RULE; return; }
        return;
    }

    if (menu_page_ == renderer::MENU_PAUSE) {
        // 暂停页：继续 / 回主菜单 / 音量 -  + / 静音
        // 音量与静音由 View 自己实现（adjustMusicVolume / toggleMusic），
        // Controller 只负责转发命中（职责在 View，状态不落 Model）
        if (renderer::hitPauseResume(mouseX, mouseY))  { resumeGame(); return; }
        if (renderer::hitPauseHome(mouseX, mouseY))    { backToMenu(); return; }
        if (renderer::hitVolumeDown(mouseX, mouseY))   { renderer_.adjustMusicVolume(-10); return; }
        if (renderer::hitVolumeUp(mouseX, mouseY))     { renderer_.adjustMusicVolume(+10); return; }
        if (renderer::hitMusicMute(mouseX, mouseY))    { renderer_.toggleMusic(); return; }
        return;
    }
}

// ============================================================
//  技能释放：右侧 SHIELD / POWER 按钮（或 1、2 键）瞄准，点己方活兽施放
//  合法性 / 次数 / 同兽重复挂同类 buff 的校验全部在 Model（useskill），
//  Controller 只负责把"用户的意图"送到，失败了静默解除瞄准。
// ============================================================
void GameController::armShield() { armSkill(SKILL_SHIELD); }
void GameController::armPower()  { armSkill(SKILL_POWER); }

void GameController::armSkill(int id) {
    armSkillFor(game_.getcurrentside(), id);
}

void GameController::armSkillFor(int who, int id) {
    if (phase_ != PHASE_PLAYING) return;                  // 结束/菜单/暂停下不能放技能
    if (!skillmode_) return;                                  // 经典模式没有技能
    if (who != game_.getcurrentside()) return;                // 非当前回合方的按钮不响应
    if (aimode_ && who != RED) return;                        // 人机模式只允许人类（红方）施放
    // 次数按「方 × 技能」独立计：该方该技能用完不影响另一个技能与对手
    if (game_.usesleft(static_cast<side>(who), id) <= 0) return;
    skillarmed_ = (skillarmed_ == id) ? -1 : id;              // 再按一次 = 取消
    hasselection_ = false;                                    // 与选子互斥
    targets_.clear(); caps_.clear();
    human_.clear();
}

// ------------------------------------------------------------
// 人类的核心交互：先处理技能瞄准，再走选子/换选/走子流程
// ------------------------------------------------------------
void GameController::onCellClicked(int x, int y) {
    // —— 技能瞄准模式：点己方活兽 → 统一管道施放（成败都解除瞄准，不卡死）——
    if (skillarmed_ >= 0) {
        piece* p = game_.getboard().pieceat(x, y);
        if (p != nullptr && p->isalive() && p->getside() == game_.getcurrentside())
            doTrySkill(skillarmed_, x, y);
        skillarmed_ = -1;    // 点空格/敌兽/成功施放都解除瞄准
        return;
    }

    piece* p = game_.getboard().pieceat(x, y);   // 这格站着的兽（可能为空）

    if (!hasselection_) {
        // —— 情况 1：还没选中 —— 只选当前回合那方的活兽
        if (p != nullptr && p->isalive() && p->getside() == game_.getcurrentside()) {
            selx_ = x;
            sely_ = y;
            hasselection_ = true;
            refreshTargets();            // 立刻算好可走/可吃，供 B 高亮
        }
        return;   // 点到空格或对方的兽 → 忽略
    }

    // —— 情况 2：已选中 ——
    if (x == selx_ && y == sely_) {
        hasselection_ = false;           // 点已选中的兽本身 → 取消选中
        targets_.clear(); caps_.clear();
        return;
    }

    if (p != nullptr && p->isalive() && p->getside() == game_.getcurrentside()) {
        selx_ = x;                       // 点自己的另一只兽 → 改选它
        sely_ = y;
        refreshTargets();
        return;
    }

    // 点的是目标格（空格或敌兽）→ 投喂给出招者，下一帧由统一管道执行
    human_.offer(selx_, sely_, x, y);
    hasselection_ = false;
    targets_.clear(); caps_.clear();
}

// ------------------------------------------------------------
// 选中后重算可走/可吃格：合法性全问 Model（islegalmove），
// 目标格上有敌兽 = 可吃（islegalmove 已保证能走进去 = 能吃）
// ------------------------------------------------------------
void GameController::refreshTargets() {
    targets_.clear();
    caps_.clear();
    for (int tx = 0; tx < renderer::COLS; ++tx) {
        for (int ty = 0; ty < renderer::ROWS; ++ty) {
            if (!game_.islegalmove(selx_, sely_, tx, ty)) continue;
            targets_.push_back(std::make_pair(tx, ty));
            piece* d = game_.getboard().pieceat(tx, ty);
            if (d != nullptr && d->isalive() && d->getside() != game_.getcurrentside())
                caps_.push_back(std::make_pair(tx, ty));
        }
    }
}

// ------------------------------------------------------------
// 技能管道：人类按钮/快捷键与 AI 决策共用
//   快照 → useskill → 入悔棋栈 → 记棋谱/面板行（技能不换边）
// ------------------------------------------------------------
bool GameController::doTrySkill(int id, int x, int y) {
    piece* p = game_.getboard().pieceat(x, y);
    if (p == nullptr || !p->isalive() || p->getside() != game_.getcurrentside()) return false;

    // 1. 施放前拍快照：悔棋连技能 buff 一起回滚
    std::string snap = std::string("undo_") + std::to_string(undostack_.size()) + ".txt";
    saveload::save(game_, snap);

    // 2. 合法性与执行全在 Model
    if (!game_.useskill(id, x, y)) return false;

    // 3. 入悔棋栈 + 记面板行与棋谱
    undostack_.push_back(snap);
    const char* sk = (id == SKILL_SHIELD) ? "SHIELD" : "POWER";
    std::string line = std::string(game_.getcurrentside() == RED ? "R " : "B ")
                     + sk + " @ (" + std::to_string(x) + "," + std::to_string(y) + ")";
    panellines_.push_back(line);
    if (panellines_.size() > 8) panellines_.erase(panellines_.begin());
    std::ofstream log(LOG_PATH, std::ios::app);
    if (log) log << (game_.getcurrentside() == RED ? "RED " : "BLUE ")
                 << "uses " << sk << " on (" << x << ',' << y << ")\n";
    return true;   // 技能不换边、不判胜，故不调 processTurn
}

// ------------------------------------------------------------
// 走子管道：人类和 AI 共用，单向数据流的同一入口
//   快照 → trymove → 入悔棋栈 → 记棋谱/面板行 → processTurn
// ------------------------------------------------------------
bool GameController::doTryMove(int fx, int fy, int tx, int ty) {
    piece* victim = game_.getboard().pieceat(tx, ty);    // 走之前先记下目标格的兽

    // 1. 走子前拍快照：悔棋 = 回滚到这个文件（复用 A 的存档接口，零新增规则）
    //    文件名按栈深编号：悔棋弹栈后同名文件会被下次快照覆盖，不积累垃圾
    //    A 的 V2 存档把技能状态（buff/风向）也序列化了 → 悔棋连增益一起回滚
    std::string snap = std::string("undo_") + std::to_string(undostack_.size()) + ".txt";
    saveload::save(game_, snap);

    // 2. 合法性与执行全在 Model
    if (!game_.trymove(fx, fy, tx, ty)) return false;

    // 3. 成功才入悔棋栈
    undostack_.push_back(snap);
    ++step_;

    // 4. 记棋谱（文件）+ 面板行（ASCII）
    //    兽名经基类指针调 name() —— 多态在 Controller 层的实际应用
    piece* m = game_.getboard().pieceat(tx, ty);
    std::ofstream log(LOG_PATH, std::ios::app);
    if (log && m != nullptr) {
        std::string cap;
        if (victim != nullptr) {
            cap = std::string(" x ") + (victim->getside() == RED ? "R-" : "B-")
                + rankCode(victim->getrank());
        }
        std::string line = std::to_string(step_) + " "
            + (m->getside() == RED ? "R-" : "B-") + rankCode(m->getrank())
            + " (" + std::to_string(fx) + "," + std::to_string(fy)
            + ")->(" + std::to_string(tx) + "," + std::to_string(ty) + ")" + cap;
        panellines_.push_back(line);
        if (panellines_.size() > 8) panellines_.erase(panellines_.begin());

        log << (m->getside() == RED ? "RED " : "BLUE ") << m->name()
            << " (" << fx << ',' << fy << ")->(" << tx << ',' << ty << ")"
            << cap << "\n";
    }

    // 5. 统一收尾：判胜 → 换边 / 切 OVER
    processTurn();
    return true;
}

// ------------------------------------------------------------
// 走完一步后：判胜负 → 未结束则换边
// ------------------------------------------------------------
void GameController::processTurn() {
    game_.checkwin();            // 判胜负（Model 的事，我不自己判）

    if (game_.isover()) {
        hasselection_ = false;
        targets_.clear(); caps_.clear();
        skillarmed_ = -1;
        // 结束态停在棋盘上（不切到暂停页）：View 的胜利画面（结算卡 + 彩带 +
        // 胜利音乐）是靠 render(game_) 里检测 isover() 触发的，切走就没了。
        // 玩家按 ESC / 点 MENU 才进暂停页（那里有 MAIN MENU 等出口）。
        phase_ = PHASE_OVER;
        // 商店规则（严格按 B 的 View 语义）："PLAY 3 GAMES TO UNLOCK" ——
        // 每打完一局（不论胜负平局）算 1 局，攒够 3 局可兑换圣诞皮肤。
        // points_ 是给 View 显示的进度副本（0..3 封顶，View 画 3 个进度点）。
        // 进度累计不归零（不是连胜制），兑换也不消耗进度。
        if (points_ < SHOP_COST) ++points_;
        saveShopState();            // 立刻落盘，重启也不丢进度
        // 谁赢不用我画 —— B 的胜利画面读 game_.getstate()/getwinner() 显示
    } else {
        game_.switchturn();      // 换边（Model 内部会顺带跑技能回合钩子）
    }
}

// ============================================================
//  屏幕流转：菜单 → 对局 → 暂停 → 菜单
// ============================================================
void GameController::startRound(bool ai) {
    aimode_ = ai;
    game_.restart();             // 重置数据是 Model 的职责，我只发指令
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    undostack_.clear();          // 棋局重开，旧快照全部作废
    panellines_.clear();
    step_ = 0;
    stuckframes_ = 0;
    skillarmed_ = -1;
    human_.clear();              // 没走出去的旧投喂作废
    bot_.reset();                // 电脑重新开始冷却计时
    phase_ = PHASE_PLAYING;

    std::ofstream log(LOG_PATH); // 截断重写棋谱，标记新对局
    log << "===== new game =====\n";
}

// 暂停：棋盘与 AI 全部冻结（movePhase 在 PHASE_PAUSED 下直接返回）
void GameController::openPause() {
    phase_ = PHASE_PAUSED;
    menu_page_ = renderer::MENU_PAUSE;
    skillarmed_ = -1;
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    human_.clear();
}

// 继续：回到对局；AI 重新装填思考冷却（不会一恢复就秒走）
// 若棋局本已结束（从结束态进的暂停页），则回到结束态继续显示胜利画面
void GameController::resumeGame() {
    phase_ = game_.isover() ? PHASE_OVER : PHASE_PLAYING;
    bot_.reset();
    human_.clear();
}

// 回主菜单：标题页（积分/解锁/皮肤这些跨局状态保留）
void GameController::backToMenu() {
    phase_ = PHASE_MENU;
    menu_page_ = renderer::MENU_TITLE;
    skillarmed_ = -1;
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    human_.clear();
}

// ------------------------------------------------------------
// 动作 1：再来一局（RESTART 按钮 + R 键共用）——保持当前模式重开
// game::restart() 是 A 正式版接口（含技能复位）
// ------------------------------------------------------------
void GameController::restartRound() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) return;  // 菜单/暂停页里 R 无意义
    startRound(aimode_);
}

// ------------------------------------------------------------
// 动作 2：存档（SAVE 按钮 + S 键）—— 文件 I/O 硬门槛
// ------------------------------------------------------------
void GameController::doSave() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) return;
    saveload::save(game_, SAVE_PATH);
}

// ------------------------------------------------------------
// 动作 3：读档（LOAD 按钮 + L 键）—— 读进来的可能是一个已结束的局
// ------------------------------------------------------------
void GameController::doLoad() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) return;
    if (saveload::load(game_, SAVE_PATH)) {
        hasselection_ = false;
        targets_.clear(); caps_.clear();
        undostack_.clear();      // 读进的局面与旧快照无关
        panellines_.clear();
        step_ = 0;
        stuckframes_ = 0;
        skillarmed_ = -1;
        human_.clear();
        bot_.reset();
        phase_ = game_.isover() ? PHASE_OVER : PHASE_PLAYING;

        std::ofstream log(LOG_PATH);
        log << "===== load save =====\n";
    }
    // 读档失败（文件不存在/损坏）：交给 View 提示，我不弹窗不阻塞
}

// ------------------------------------------------------------
// 动作 4：悔棋（UNDO 按钮 + U 键）—— 多步回滚
// 人机模式下连电脑那步一起撤，退回到"轮到红方"再停
// A 的 V2 存档含技能状态 → 撤销时增益/风向一起回滚
// ------------------------------------------------------------
void GameController::doUndo() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) return;
    while (!undostack_.empty()) {
        std::string f = undostack_.back();
        undostack_.pop_back();
        if (!saveload::load(game_, f)) break;   // 快照文件读不出来就停
        if (!(aimode_ && game_.getcurrentside() == BLUE)) break;
    }
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    skillarmed_ = -1;
    human_.clear();
    // 悔棋后棋局可能复活（输了也能救回来），状态按棋局实况定
    phase_ = game_.isover() ? PHASE_OVER : PHASE_PLAYING;
}

// ------------------------------------------------------------
// 动作 5：人机/人人切换（AI 按钮 + N 键）——只换策略，不写走子逻辑
// ------------------------------------------------------------
void GameController::toggleAi() {
    if (phase_ == PHASE_MENU || phase_ == PHASE_PAUSED) return;
    aimode_ = !aimode_;
    bot_.reset();
}

// ------------------------------------------------------------
// 动作 6：装备/卸下圣诞皮肤（SKIN 按钮 + X 键）——需已解锁
// ------------------------------------------------------------
void GameController::toggleSkin() {
    if (unlocked_) equipped_ = !equipped_;
}
// ---- 皮肤 equip 的公共实现：NORMAL 永远可换，XMAS 需已解锁 ----
void GameController::equipSkin(bool on) {
    if (on && !unlocked_) return;
    equipped_ = on;
}

// ------------------------------------------------------------
// 动作 7：兑换皮肤（REDEEM 按钮）——积分够才成功
// ------------------------------------------------------------
void GameController::redeem() {
    if (unlocked_) return;             // 已兑换，无效果
    if (points_ < SHOP_COST) return;   // 局数不足 3，无效果（门槛与 View 一致）
    // 兑换不消耗进度：points_ 是"已玩局数"的显示，不是可花费的货币，
    // 解锁后保持 3/3（View 显示 "POINTS 3 / 3" + "UNLOCKED - TOGGLE WITH SKIN"）
    unlocked_ = true;
    saveShopState();                   // 解锁状态落盘，重启不丢
}
