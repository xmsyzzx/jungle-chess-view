// ============================================================
// GameController.cpp —— 控制器实现（成员 C）· v5
// 数据流（唯一正确方向）：
//   输入(鼠标/键盘/电脑) → doTryMove → game_.trymove(改数据)
//                        → game_.checkwin / switchturn
//                        → renderer_.render(game_)（刷新显示）
// ============================================================
#include "GameController.h"

// .cpp 里需要完整定义，包含真实头文件
#include "game.h"       // game：trymove / islegalmove / caneat / checkwin / restart
#include "board.h"      // board：pieceat
#include "piece.h"      // piece：getside / isalive / getrank / name()（多态）
#include "saveload.h"   // saveload：save / load（文件 I/O：存读档 + 悔棋快照）
#include "renderer.h"   // B 的 renderer：init/render/pixelToCell/hitRestartButton/setctrlinfo...
#include "raylib.h"     // 仅输入轮询（窗口归 B 管）。注意：必须放在 renderer.h 之后，
                        // renderer.h 里已 #undef 掉 raylib 的 RED/BLUE/PI 宏，避免撞 A 的枚举
#include <fstream>      // 棋谱 moves.log

namespace {
    const char* const SAVE_PATH = "save.txt";   // 存档文件
    const char* const LOG_PATH  = "moves.log";  // 棋谱文件
    const char* const SHOP_PATH = "shop.txt";   // v5 商店积分/解锁/装备

    // 面板行用的等级代号（ASCII，B 的 MOVE LOG 不解析、只展示）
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
}

GameController::GameController(game& g, renderer& r)
    : phase_(PHASE_PLAYING), screen_(SCR_MENU), game_(g), renderer_(r),
      selx_(-1), sely_(-1), hasselection_(false),
      aimode_(false), aicooldown_(AI_DELAY_FRAMES), step_(0),
      shopPoints_(0), shopUnlocked_(false), shopSkinOn_(false),
      shopScoredThisRound_(false) {
    // 棋盘初始化（摆子）是 Model 的事，在 game 构造时完成，不归我管。
    loadShop();                       // 重启程序后积分/解锁状态不丢
    renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);  // 首帧即正确外观
}

// ------------------------------------------------------------
// 主循环：init → 快捷键/鼠标/AI → 推送界面状态 → 渲染 → shutdown
// 窗口、纹理、音频的创建与销毁全部只在 View（renderer）里，见其 init/shutdown。
// ------------------------------------------------------------
void GameController::run() {
    renderer_.init();
    bool quit = false;                 // 菜单 QUIT 按钮置位，正常走 shutdown
    while (!quit && !renderer_.shouldClose()) {
        // v6：菜单页只处理菜单输入，棋盘/快捷键/AI 全部暂停
        if (screen_ != SCR_GAME) {
            renderer_.setMousePos(GetMouseX(), GetMouseY());
            renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);
            if (IsKeyPressed(KEY_ESCAPE)) screen_ = SCR_MENU;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                const int mx = GetMouseX(), my = GetMouseY();
                if (screen_ == SCR_MENU && renderer::hitMenuQuit(mx, my)) {
                    quit = true;
                    continue;
                }
                menuClick(mx, my);
            }
            renderer_.renderMenu(screen_ == SCR_MENU ? renderer::MENU_TITLE
                                                     : renderer::MENU_MODE);
            continue;
        }

        // 快捷键 R/S/L/U/N —— 调和按钮完全相同的动作函数
        if (IsKeyPressed(KEY_R)) restartRound();
        if (IsKeyPressed(KEY_S)) doSave();
        if (IsKeyPressed(KEY_L)) doLoad();
        if (IsKeyPressed(KEY_U)) doUndo();
        if (IsKeyPressed(KEY_N)) toggleAi();
        if (IsKeyPressed(KEY_E)) doRedeem();   // v5 兑换（= REDEEM 按钮）
        if (IsKeyPressed(KEY_K)) toggleSkin(); // v5 换肤（= SKIN 按钮）
        if (IsKeyPressed(KEY_ESCAPE)) backToMenu();  // v6 回主菜单

        // 鼠标：像素坐标交给路由入口
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            handleClick(GetMouseX(), GetMouseY());
        }

        // 人机模式：轮到蓝方电脑，冷却走完由"自动输入源"出手
        if (aimode_ && phase_ == PHASE_PLAYING && game_.getcurrentside() == BLUE) {
            if (aicooldown_ > 0) --aicooldown_;
            else aiMove();
        } else {
            aicooldown_ = AI_DELAY_FRAMES;   // 轮到人类时重置冷却
        }

        pushFrameUI();                       // 推送选中/高亮/面板行/模式/悔棋可用
        renderer_.render(game_, step_);      // 刷新显示（View 只读 game_）
    }
    renderer_.shutdown();                    // 析构里也会兜底调用（幂等）
}

// ------------------------------------------------------------
// 每帧推送：把 Controller 拥有的界面状态喂给 View
// （View 不知道 Controller 存在，Controller 主动推、View 只读）
// ------------------------------------------------------------
void GameController::pushFrameUI() {
    renderer_.setMousePos(GetMouseX(), GetMouseY());     // 按钮悬停反馈
    renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);  // v5 商店显示副本
    renderer_.setctrlinfo(hasselection_, selx_, sely_,
                          aimode_, !undostack_.empty());
    if (hasselection_) {
        renderer_.setSelection(selx_, sely_, targets_);  // 软绿框：可走
        renderer_.setCaptureTargets(caps_);              // 橙色双圈：可吃
    }
    renderer_.setMoveLog(panellines_);                   // MOVE LOG 面板
}

// ------------------------------------------------------------
// 输入路由：商店按钮 → 状态面板按钮 → 棋盘
// ------------------------------------------------------------
void GameController::handleClick(int mouseX, int mouseY) {
    // —— 第 0 层：底部商店条的 REDEEM / SKIN（v5，View 只报命中）——
    if (renderer::hitRedeemButton(mouseX, mouseY)) { doRedeem();   return; }
    if (renderer::hitSkinButton(mouseX, mouseY))   { toggleSkin(); return; }

    // —— 第 1 层：状态面板五个按钮（任何阶段都可用，数据驱动查表命中）——
    for (int i = BTN_SAVE; i <= BTN_AI; ++i) {
        if (hitbutton(i, mouseX, mouseY)) {
            switch (i) {
                case BTN_SAVE:    doSave();       break;
                case BTN_LOAD:    doLoad();       break;
                case BTN_RESTART: restartRound(); break;
                case BTN_UNDO:    doUndo();       break;
                case BTN_AI:      toggleAi();     break;
            }
            return;
        }
    }

    // —— 第 2 层：棋盘（棋局结束后冻结，只留给按钮/快捷键处理）——
    if (phase_ == PHASE_OVER) return;

    // —— 第 3 层：像素 → 格子（B 的静态换算：CELL=72，棋盘偏移 60,60）——
    int gx, gy;
    if (!renderer::pixelToCell(mouseX, mouseY, gx, gy)) return;  // 棋盘外忽略

    onCellClicked(gx, gy);
}

// ------------------------------------------------------------
// 人类的核心交互（开工清单第四节定死的流程）：
//   未选中 → 只选"当前回合那方"的兽
//   已选中 → 点自己另一只兽=改选；点目标格=走子；点已选兽=取消
// ------------------------------------------------------------
void GameController::onCellClicked(int x, int y) {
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

    // 点的是目标格（空格或敌兽）→ 走统一走子管道（成败都收尾）
    doTryMove(selx_, sely_, x, y);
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
// 走子管道：人类和 AI 共用，单向数据流的同一入口
//   快照 → trymove → 入悔棋栈 → 记棋谱/面板行 → processTurn
// ------------------------------------------------------------
bool GameController::doTryMove(int fx, int fy, int tx, int ty) {
    piece* victim = game_.getboard().pieceat(tx, ty);    // 走之前先记下目标格的兽

    // 1. 走子前拍快照：悔棋 = 回滚到这个文件（复用 A 的存档接口，零新增规则）
    //    文件名按栈深编号：悔棋弹栈后同名文件会被下次快照覆盖，不积累垃圾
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
        // v5 计分：一局只在"首次判出胜负"时 +1 分。
        // shopScoredThisRound_ 保证悔棋把输局救回来再赢不会重复刷分；
        // 已解锁或已达 3 分后不再累加，界面 POINTS 永远是 0..3。
        if (!shopScoredThisRound_) {
            shopScoredThisRound_ = true;
            if (!shopUnlocked_ && shopPoints_ < SHOP_COST) {
                ++shopPoints_;
                saveShop();
            }
        }
        phase_ = PHASE_OVER;     // 状态机切换：棋盘冻结，等"再来一局"/读档/悔棋
        // 谁赢不用我画 —— B 的状态面板读 game_.getstate()/getwinner() 显示
    } else {
        game_.switchturn();      // 换边
    }
}

// ------------------------------------------------------------
// 动作 1：再来一局（RESTART 按钮 + R 键共用）
// game::restart() 在 game.h 的临时补丁块里声明、game.cpp 里实现
// ------------------------------------------------------------
void GameController::restartRound() {
    game_.restart();             // 重置数据是 Model 的职责，我只发指令
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    undostack_.clear();          // 棋局重开，旧快照全部作废
    panellines_.clear();
    step_ = 0;
    shopScoredThisRound_ = false; // 新的一局可以再计 1 分（积分本身不清空）
    phase_ = PHASE_PLAYING;

    std::ofstream log(LOG_PATH); // 截断重写棋谱，标记新对局
    log << "===== new game =====\n";
}

// ------------------------------------------------------------
// 动作 2：存档（S 键）—— 文件 I/O 硬门槛
// ------------------------------------------------------------
void GameController::doSave() {
    saveload::save(game_, SAVE_PATH);
}

// ------------------------------------------------------------
// 动作 3：读档（L 键）—— 读进来的可能是一个已结束的局
// ------------------------------------------------------------
void GameController::doLoad() {
    if (saveload::load(game_, SAVE_PATH)) {
        hasselection_ = false;
        targets_.clear(); caps_.clear();
        undostack_.clear();      // 读进的局面与旧快照无关
        panellines_.clear();
        step_ = 0;
        shopScoredThisRound_ = game_.isover(); // 读进已结束的档不重复计分
        phase_ = game_.isover() ? PHASE_OVER : PHASE_PLAYING;

        std::ofstream log(LOG_PATH);
        log << "===== load save =====\n";
    }
    // 读档失败（文件不存在/损坏）：交给 View 提示，我不弹窗不阻塞
}

// ------------------------------------------------------------
// 动作 4：悔棋（U 键）—— 多步回滚
// 人机模式下连电脑那步一起撤，退回到"轮到红方"再停
// ------------------------------------------------------------
void GameController::doUndo() {
    while (!undostack_.empty()) {
        std::string f = undostack_.back();
        undostack_.pop_back();
        if (!saveload::load(game_, f)) break;   // 快照文件读不出来就停
        if (!(aimode_ && game_.getcurrentside() == BLUE)) break;
    }
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    phase_ = game_.isover() ? PHASE_OVER : PHASE_PLAYING;   // 输了也能悔棋复活
}

// ------------------------------------------------------------
// 动作 5：人机/人人切换（N 键）
// ------------------------------------------------------------
void GameController::toggleAi() {
    aimode_ = !aimode_;
    aicooldown_ = AI_DELAY_FRAMES;
}

// ------------------------------------------------------------
// 电脑走一步（蓝方）：AI 是"自动输入源"，不是规则引擎 ——
// 合法性、吃子判定全部询问 Model 的公开接口，AI 不自己发明规则。
// 策略：贪心 —— 能吃就吃最大的子；不能吃就从合法着法里随机挑一步。
// ------------------------------------------------------------
void GameController::aiMove() {
    struct cand { int fx, fy, tx, ty; int score; };   // 一个候选着法
    std::vector<cand> cs;

    // 收集全部合法着法（含跳河/下水，合法性由 islegalmove 一手包办）
    for (int fx = 0; fx < renderer::COLS; ++fx) {
        for (int fy = 0; fy < renderer::ROWS; ++fy) {
            piece* p = game_.getboard().pieceat(fx, fy);
            if (p == nullptr || !p->isalive() || p->getside() != game_.getcurrentside())
                continue;

            for (int tx = 0; tx < renderer::COLS; ++tx) {
                for (int ty = 0; ty < renderer::ROWS; ++ty) {
                    if (!game_.islegalmove(fx, fy, tx, ty)) continue;
                    int sc = 0;
                    piece* d = game_.getboard().pieceat(tx, ty);
                    if (d != nullptr && d->isalive() && d->getside() != p->getside()
                        && game_.caneat(*p, *d)) {
                        sc = 10 + static_cast<int>(d->getrank());  // 吃大子分高
                    }
                    cand c = { fx, fy, tx, ty, sc };
                    cs.push_back(c);
                }
            }
        }
    }

    if (cs.empty()) {          // 被困死：交给 Model 判，避免死循环
        game_.checkwin();
        return;
    }

    // 找最高分（吃子），同分里随机挑一个，避免每局走法一模一样
    int best = 0;
    for (size_t i = 0; i < cs.size(); ++i)
        if (cs[i].score > best) best = cs[i].score;

    std::vector<cand> top;
    for (size_t i = 0; i < cs.size(); ++i)
        if (cs[i].score == best) top.push_back(cs[i]);

    const cand& mv = top[GetRandomValue(0, static_cast<int>(top.size()) - 1)];
    doTryMove(mv.fx, mv.fy, mv.tx, mv.ty);
}

// ------------------------------------------------------------
// 按钮命中检测：一套代码测状态面板所有按钮（矩形区域）
// ------------------------------------------------------------
bool GameController::hitbutton(int btn, int mouseX, int mouseY) const {
    const button& b = BUTTONS[btn];
    return mouseX >= b.x && mouseX < b.x + b.w &&
           mouseY >= b.y && mouseY < b.y + b.h;
}

// ------------------------------------------------------------
// v5 积分制商店：完成 3 局 → 兑换圣诞皮肤（雪地 / 冰河 / 圣诞帽）
// 边界：计分、解锁、兑换、持久化全在 Controller；View 只画商店条，
//       A 的 Model 完全不用为商店改代码。
// shop.txt 三个整数：points unlocked skinOn（ASCII，无 BOM）
// ------------------------------------------------------------
void GameController::loadShop() {
    std::ifstream in(SHOP_PATH);
    int p = 0, u = 0, s = 0;
    if (in >> p >> u >> s) {
        shopPoints_   = (p < 0) ? 0 : (p > SHOP_COST ? SHOP_COST : p);
        shopUnlocked_ = (u != 0);
        shopSkinOn_   = (s != 0) && shopUnlocked_;   // 没解锁不允许装备
    }
    // 读不到 / 格式坏：保持构造函数里的默认值（0 / false / false）
}

void GameController::saveShop() {
    std::ofstream out(SHOP_PATH, std::ios::trunc);
    if (out) {
        out << shopPoints_ << ' ' << (shopUnlocked_ ? 1 : 0) << ' '
            << (shopSkinOn_ ? 1 : 0) << '\n';
    }
}

void GameController::doRedeem() {
    if (shopUnlocked_ || shopPoints_ < SHOP_COST) return;  // 条件不足，静默忽略
    shopPoints_   -= SHOP_COST;      // 消耗 3 分
    shopUnlocked_  = true;
    shopSkinOn_    = true;           // 兑换完立刻穿上，不用再点一次
    saveShop();
    renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);  // 当帧即生效
}

void GameController::toggleSkin() {
    if (!shopUnlocked_) return;
    shopSkinOn_ = !shopSkinOn_;
    saveShop();
    renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);  // 当帧即生效
}

// ------------------------------------------------------------
// v6 主菜单：标题页（换肤 / START / QUIT）与模式选择页
// 模式选择只是给 aimode_ 赋值再开新局，规则零新增；
// 皮肤与商店共用同一份状态，菜单换肤会立刻写回 shop.txt。
// ------------------------------------------------------------
void GameController::menuClick(int mouseX, int mouseY) {
    if (screen_ == SCR_MENU) {
        if (renderer::hitMenuStart(mouseX, mouseY)) { screen_ = SCR_MODE; return; }
        if (renderer::hitMenuSkinNormal(mouseX, mouseY)) { setSkin(false); return; }
        if (renderer::hitMenuSkinXmas(mouseX, mouseY))   { setSkin(true);  return; }
        // QUIT 由 run() 直接处理（需要置退出标记）
    } else if (screen_ == SCR_MODE) {
        if (renderer::hitMenuPvp(mouseX, mouseY))  { startGame(false); return; }
        if (renderer::hitMenuPve(mouseX, mouseY))  { startGame(true);  return; }
        if (renderer::hitMenuBack(mouseX, mouseY)) { screen_ = SCR_MENU; return; }
    }
}

void GameController::startGame(bool ai) {
    aimode_ = ai;                  // 双人 = 人人，VS COMPUTER = 蓝方电脑
    restartRound();                // 清选中/快照栈/棋谱/步数，重置 Model，回 PLAYING
    screen_ = SCR_GAME;
}

void GameController::setSkin(bool xmas) {
    if (xmas && !shopUnlocked_) return;   // 没兑换不能穿，按钮也画成 LOCKED
    shopSkinOn_ = xmas;
    saveShop();
    renderer_.setshopinfo(shopPoints_, shopUnlocked_, shopSkinOn_);
}

void GameController::backToMenu() {
    // 不 restart：保留当前局，玩家从菜单重新 START 才会开新局；
    // 但返回菜单后本局不再推进（AI/快捷键在菜单页全部暂停）。
    hasselection_ = false;
    targets_.clear(); caps_.clear();
    screen_ = SCR_MENU;
}
