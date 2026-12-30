# 斗兽棋 C++ 项目 —— 用户手册 / User Manual

> 课程：C++ Programming｜对应评分项：User Manual（20 分）｜版本 v4（精炼版，对应最新技能版代码）
> **阅读路线**：普通用户读 §1–§3 即可上手；**测试与答辩前必读 §7**——所有操作与输入限制集中在该节，程序行为均为设计约束，触发属正常表现，不是 bug。
> Course deliverable: User Manual (20 pts). Regular users only need §1–§3; **read §7 before testing** — all operation/input restrictions live there. Enforced behaviour is by design, not bugs.

---

## 1. 运行与启动 / Getting Started

- 环境：C++17（CMake 按 C++14 编译）+ Raylib（须定义 `RENDERER_USE_RAYLIB`；未定义则退化为单帧控制台预览，不可游玩）。
- 构建：双击 `build.bat`（MSVC + Raylib）生成 `jungle.exe`；或 VS「打开文件夹」读 `CMakeLists.txt`（CMake ≥ 3.20）。共 9 个源文件：`main / GameController / moveprovider / Renderer / piece / board / game / saveload / skill`。
- **工作目录**：素材经相对路径读取 `assets/`，必须从含 `assets/` 的目录启动；缺失时不崩溃，退化为纯色与静音。
- 启动进标题菜单；关闭窗口或点 `QUIT` 退出。窗口逻辑尺寸 1000×900，可最大化缩放，坐标自动换算。

## 2. 菜单流程与界面 / Menus & Layout

启动后依次经过四页菜单进入对局（ESC 或右上 `MENU` 随时暂停，棋盘与 AI 全冻结；再按 ESC 或 `RESUME` 继续）：

| 页面 Page | 按钮 Buttons | 作用 Purpose |
|---|---|---|
| 标题 Title | `START GAME` / `NORMAL` / `CHRISTMAS` / `QUIT` | 开始；选普通/圣诞皮肤（圣诞需解锁）；退出 |
| 规则 Rule | `CLASSIC` / `SKILLS` / `BACK` | 经典（无技能、无风向）/ 技能（含两者）/ 返回 |
| 模式 Mode | `TWO PLAYERS` / `VS COMPUTER` / `BACK` | 双人热座 / 人机 / 返回 |
| 暂停 Pause | `RESUME` / `MAIN MENU` / 音量 `-` `+` / `MUTE MUSIC` | 继续 / 回主菜单 / 调节音乐 |

界面事实：棋盘 7 列 × 9 行、每格 72px，`x=0..6`（左→右）、`y=0..8`（上→下）；红方在上 `y=0..2`，蓝方在下 `y=6..8`，河 `y=3..5`。右侧面板：`TURN` / `STEP` / `STATE`（`RUNNING`/`RED_WIN`/`BLUE_WIN`/`DRAW`）/ 技能卡（仅技能模式；人机只显示人类红方一对 `SHIELD`/`POWER` + 双方剩余计数，双人则红蓝各一对、各标次数）/ `SELECTED` / `LAST MOVE` / `MOVE LOG` / 五按钮 `SAVE·LOAD·UNDO·AI·RESTART`。底部商店条：`CHRISTMAS SHOP`、`POINTS x/3`、`REDEEM`、`SKIN`。兽类代号 `M C D W P T L E`（鼠→象）；棋谱如 `1 R-M (0,2)->(0,3)`，`x B-C` 表吃子，技能如 `R SHIELD @ (2,1)`。

## 3. 操作说明 / Controls

**鼠标（两步走子）**：点当前回合方的一只活兽 → 合法落点高亮（软绿框＝可走，橙色双圈＝可吃）→ 点高亮格执行。已选中时：点另一只己方兽＝改选，点已选兽本身＝取消。棋盘外点击忽略；棋局结束后棋盘冻结，仅面板按钮、快捷键与 `MENU` 可用。
**技能瞄准（仅技能模式）**：点技能卡按钮或按 `1`/`2` 进入瞄准（再按同一技能取消）→ 点己方活兽施放；点空格/敌兽或施放成功均自动解除。按钮按模式区分，**非当前回合方的按钮置灰且不响应**。金钟罩＝2 回合免被吃；神兵附体＝2 回合战力 +2；每方每种各 3 次、独立计数。技能不换边、不判胜，施放前自动拍快照，悔棋可连同增益回滚。人机模式下 AI（蓝方）同样以深度 4 的 Alpha-Beta 决策走子与施放。

| 键 Key | 作用 Action | 键 Key | 作用 Action |
|---|---|---|---|
| `R` | 重开当前对局 Restart | `N` | 切换人机/双人 Toggle AI |
| `S` | 存档到 `save.txt` Save | `X` | 装备/卸下圣诞皮肤（需解锁）Skin |
| `L` | 从 `save.txt` 读档 Load | `1` / `2` | 瞄准金钟罩/神兵附体 Aim skills |
| `U` | 悔棋 Undo | `ESC` | 对局→暂停；暂停→继续 Pause/Resume |

快捷键与对应面板按钮共用同一动作逻辑，仅在对局中与棋局结束态生效；菜单页、暂停页忽略 `R/S/L/U/N/X/1/2`。
Shortcuts share the panel buttons' action logic, work only in play and game-over states; menu/pause pages ignore them.

## 4. 游戏规则 / Rules

- 等级 鼠(1)<猫(2)<狗(3)<狼(4)<豹(5)<虎(6)<狮(7)<象(8)；红先，轮流沿上下左右走一格（陆地/陷阱/对方兽穴）。
- 吃子：可吃等级 ≤ 自己的敌兽，两条特例——**鼠吃象**（也可吃同级鼠，不能吃猫~狮），**象不吃鼠**（能吃其余全部）。
- 河道：列 `1,2` 与 `4,5`、行 `3,4,5` 两块 2×3 水域，第 3 列是陆桥。**只有鼠能下水**；**水陆之间不可互吃**。
- 狮虎跳河：从陆地沿直线跨连续水面，落在对岸第一块陆地；水面有兽（鼠）挡路则不能跳，落水非法。技能模式下另受风向限制（§5）。
- 陷阱：红 `(2,0),(4,0),(3,1)`，蓝 `(2,8),(4,8),(3,7)`；敌兽在攻方陷阱内战力视为 0，任意兽可吃。
- 兽穴：红 `(3,0)`、蓝 `(3,8)`；**不得进自家兽穴**，进入对方兽穴立即获胜。
- 胜负（每步后判定）：进对方兽穴 / 吃光对方 / 当前方无合法走法（困死）判对方胜；双方均无兽为平局。

## 5. 创新机制 / Innovation: Skills & Wind

- **增益多态类族**：抽象基类 `buff` + 派生 `shieldbuff`（金钟罩）/ `powerbuff`（神兵附体），以虚函数多态实现不同增益效果；独立于 `skill.h/skill.cpp`，未改动 `piece`/`board`。
- **风向跳河**：每 2 回合随机刷新风向（北/南/西/东/无风）与受益方（红/蓝/双方）。非无风时仅受益方的狮/虎可**沿风向**跳河，逆风/侧风非法；无风回归标准规则。首回合为无风，风向由 Model 引擎刷新，View 仅展示。

## 6. 文件读写 / File I/O

均为工作目录下的纯文本：

| 文件 File | 说明 Description |
|---|---|
| `save.txt` | 手动存档（`S`/`L`）；格式 `JUNGLE_SAVE_V2`，兼容读 `V1`：魔法行 + 当前方与状态 + 16 行兽数据 + 技能/风向段 |
| `undo_N.txt` | 悔棋快照，每次走子/施放技能前按栈深编号拍一份；V2 含技能状态，撤销一并回滚 |
| `moves.log` | 棋谱逐步追加；重开/读档时截断并写 `===== new game =====` / `===== load save =====` |
| `shop.txt` | 商店进度（`points <n>` / `unlocked <0|1>`），跨重启保留 |

- 读档先完整校验格式与坐标，失败则**静默忽略**（无弹窗、不阻塞）；读进来的可能是已结束的对局。
- 悔棋 `U`：人机模式连电脑那步一起撤，退回「轮到红方」才停；可无限回退到本局起点，输了也能悔棋复活。`RESTART` 与 `L` 清空快照栈。
- 商店按「打完的局数」计（不分胜负平），累计不归零、兑换不消耗；满 3 局点 `REDEEM` 解锁，`SKIN`/`X` 装备或卸下。

## 7. 操作与输入限制（评分重点）/ Operation & Input Restrictions

> 以下限制由程序强制执行，触发时属正常行为，**不是 bug**。「强制点」列给出承担校验的模块——规则全部收敛在 Model，Controller 只做分发，View 只做展示，与设计说明书一致。
> All restrictions are enforced by design. "Enforced by" names the module that owns each check — rule validation is centralized in the Model; the Controller only dispatches and the View only displays (matches the Design Specification).

| # | 限制 / Restriction | 触发表现 / Behaviour | 强制点 / Enforced by |
|---|---|---|---|
| 1 | 只能选「当前回合方」的活兽 Selection: living pieces of the side to move only | 未选中时点空格、对方兽、非当前方兽均无反应 No-op | `GameController` 点击分发 |
| 2 | 仅合法落点生效 Legal targets only | 高亮格即 `islegalmove()` 全集（§4+§5 风向），点其他格不移动 | `game::islegalmove` / `game::caneat` |
| 3 | 坐标范围 `x∈[0,6]`、`y∈[0,8]` Bounds | 棋盘外点击忽略，越界走法拒绝 | `game::islegalmove` |
| 4 | 不得进自家兽穴 No own den | 红不入 `(3,0)`，蓝不入 `(3,8)` | `game::islegalmove` |
| 5 | 水陆与跳河 Water & jump | 仅鼠入水（`canswim`）；水陆不互吃；狮虎跳河须跨连续水面落对岸，水面有兽挡路不可跳（`canjumpriver` + 阻挡检查） | `piece` 虚函数族 + `game::islegalmove` |
| 6 | 技能限制 Skills | 仅技能模式；仅当前方活兽；每方每种 3 次独立计；同兽不可重复挂同类增益；**非当前回合方按钮置灰不响应**，人机模式蓝方技能由 AI 操作、玩家不可点；经典模式或次数用尽置灰；瞄准中点空格/敌兽取消且不消耗次数 | `game::useskill`（Model 校验合法性/次数/重复）+ `skill` |
| 7 | 风向限制 Wind | 非无风时仅受益方狮虎可顺风跳河，逆/侧风非法 | Model 风向引擎（`windstate`） |
| 8 | 棋局结束冻结 Game-over freeze | `STATE` 为 `*_WIN`/`DRAW` 时棋盘不接受走子/技能；仅 `RESTART`/`R`、`L`、`U`、`MENU` 与面板按钮可用 | `GameController` 状态判断 |
| 9 | 暂停冻结 Pause freeze | 暂停页棋盘与 AI 全冻结，`R/S/L/U/N/X/1/2` 无效 | `GameController` 页面状态机 |
| 10 | 存读档输入 Save/load input | `save.txt` 须为合法 V1/V2 文本，文件名固定、无手动路径输入；缺失或损坏时 `L` 静默无效 | `saveload` 全量格式校验 |
| 11 | 悔棋输入 Undo input | 快照栈空时 `U` 无效 | 悔棋快照栈 |
| 12 | 人机模式 AI mode | 默认双人热座；`N`/`AI` 开启后电脑执**蓝方**、玩家始终执**红方**，电脑有思考冷却 | `GameController` + `moveprovider` |
| 13 | 皮肤输入 Skin input | 圣诞皮肤须打满 3 局并 `REDEEM` 解锁；未解锁时 `CHRISTMAS`/`SKIN`/`X` 不生效 | `shop.txt` 进度校验 |
| 14 | 键位输入 Keyboard | 仅识别已绑定单键按下，长按不连发，其余键无效 | `GameController` 键盘分发 |

## 8. 已知说明 / Notes

- 音效需编译期定义 `RENDERER_AUDIO_ON`；默认构建脚本只定义 `RENDERER_USE_RAYLIB`，故默认无音效，暂停页音量/静音按钮仍可操作。
  Audio needs `RENDERER_AUDIO_ON` at compile time; default builds are silent while the Pause volume/mute buttons remain operable.
- 经典（CLASSIC）规则不显示技能按钮与风向，技能施放不可用；技能/风向仅在 SKILLS 规则生效。
  Classic mode hides skill buttons and wind; skills/wind apply in SKILLS mode only.
- 素材缺失退化为纯色/静音，不崩溃；运行前确认 `assets/` 与可执行文件同目录。
  Missing assets degrade gracefully (flat colours, silence); keep `assets/` next to the executable.
