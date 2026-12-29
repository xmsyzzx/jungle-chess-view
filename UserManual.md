# 斗兽棋 C++ 项目 —— 用户手册 / User Manual

> 课程：C++ Programming｜对应评分项：User Manual（20 分）
> 要求：说明如何正确操作程序，并**明确列出所有操作与输入限制**；说明不足会扣分，答辩时因未声明限制导致的不合理测试会进一步扣分。
> Course: C++ Programming | Deliverable: User Manual (20 points)
> Read Section 7 before testing — all operation and input restrictions are stated there. Undocumented restrictions are penalized in the defense.

> 版本：v3（中英双语，对应最新 Controller / Renderer / Model 技能版；人机技能按钮一对、双人两对；AI 搜索深度 4）
> Version 3 (bilingual, matches the latest Controller / Renderer / Model with skills; one skill-button pair in vs-AI, two pairs in two-player; Alpha-Beta depth 4)

---

## 一、运行环境与启动 / 1. Getting Started

**中文**
- 语言：C++17（`CMakeLists.txt` 设为 C++14，源码按 C++14 兼容编写）。
- 图形库：Raylib（需定义宏 `RENDERER_USE_RAYLIB`；未定义时退化为单帧控制台预览，不可游玩）。
- 构建：Windows 双击 `build.bat`（MSVC + Raylib）生成 `jungle.exe`；或用 Visual Studio「打开文件夹」读取 `CMakeLists.txt`（CMake ≥ 3.20）。
- 需编译全部 9 个源文件：`main.cpp`、`GameController.cpp`、`moveprovider.cpp`、`Renderer.cpp`、`piece.cpp`、`board.cpp`、`game.cpp`、`saveload.cpp`、`skill.cpp`。
- **工作目录（重要）**：脚本、贴图、音效均通过相对路径读取（`assets/` 及其子目录）。必须从「含有 `assets/` 的目录」启动可执行文件，否则素材加载失败；程序不会崩溃，会退化为纯色与静音。
- 启动后进入标题菜单；关闭窗口退出，或在标题页点 `QUIT`。窗口为 1000×900 逻辑尺寸，可用系统标题栏最大化按钮缩放，坐标自动换算。

**English**
- Language: C++17 (CMakeLists sets C++14; source stays C++14-compatible).
- Graphics: Raylib (define `RENDERER_USE_RAYLIB`; without it the program degrades to a one-frame console preview, not playable).
- Build: on Windows run `build.bat` (MSVC + Raylib) to produce `jungle.exe`, or open the folder in Visual Studio via `CMakeLists.txt` (CMake >= 3.20).
- Compile all 9 `.cpp` files: `main.cpp`, `GameController.cpp`, `moveprovider.cpp`, `Renderer.cpp`, `piece.cpp`, `board.cpp`, `game.cpp`, `saveload.cpp`, `skill.cpp`.
- **Working directory (important)**: textures and audio are loaded via relative paths under `assets/`. Always launch from the folder containing `assets/`; otherwise assets fail to load and the program falls back to flat colours and silence (it does not crash).
- The program opens on the title menu. Close the window to quit, or click `QUIT` on the title page. Logical window size is 1000×900; use the OS maximize button to resize (coordinates rescale automatically).

---

## 二、菜单流程与界面布局 / 2. Menus and Screen Layout

**中文**
启动后依次经过四页菜单，再进入对局：

| 页面 | 按钮 | 作用 |
|---|---|---|
| 标题页 TITLE | `START GAME` / `NORMAL` / `CHRISTMAS` / `QUIT` | 开始；选普通/圣诞皮肤（圣诞需解锁）；退出 |
| 规则页 RULE | `CLASSIC` / `SKILLS` / `BACK` | 经典规则（无技能按钮、无风向效果）/ 技能规则（含技能与风向）/ 返回 |
| 模式页 MODE | `TWO PLAYERS` / `VS COMPUTER` / `BACK` | 双人热座 / 人机对战 / 返回 |
| 暂停页 PAUSE | `RESUME` / `MAIN MENU` / 音量 `-` `+` / `MUTE MUSIC` | 继续 / 回主菜单 / 调节或静音音乐 |

- 对局中按 `ESC` 或点右上角 `MENU` 按钮进入暂停页（棋盘与 AI 完全冻结）；暂停页再按 `ESC` 或点 `RESUME` 继续。
- 棋盘：7 列 × 9 行，每格 72 像素，坐标 `x=0..6`（左→右）、`y=0..8`（上→下）。红方在上（`y=0..2`），蓝方在下（`y=6..8`），河在 `y=3..5`。
- 右侧状态面板：`TURN`（当前方）、`STEP`（步数）、`STATE`（`RUNNING` / `RED_WIN` / `BLUE_WIN` / `DRAW`）、技能卡（仅技能模式显示，按钮随模式而异：**人机对战**仅显示人类红方一对 `SHIELD` / `POWER` 按钮 + 双方剩余次数紧凑计数；**双人热座**则红、蓝双方各有一对 `SHIELD` / `POWER` 按钮，各自标剩余次数）、`SELECTED` / `LAST MOVE` / `MOVE LOG`（走子记录）、五个功能按钮（`SAVE` / `LOAD` / `UNDO` / `AI` / `RESTART`）。
- 底部圣诞商店条：`CHRISTMAS SHOP`、`POINTS x / 3`、`REDEEM`、`SKIN`。
- 等级代号：`M` 鼠、`C` 猫、`D` 狗、`W` 狼、`P` 豹、`T` 虎、`L` 狮、`E` 象。走子记录如 `1 R-M (0,2)->(0,3)`，`x B-C` 表示吃子；技能记录如 `R SHIELD @ (2,1)`。

**English**
After launch, move through four menu pages before a match:

| Page | Buttons | Purpose |
|---|---|---|
| Title | `START GAME` / `NORMAL` / `CHRISTMAS` / `QUIT` | Start; pick normal/Christmas skin (Christmas requires unlock); quit |
| Rule | `CLASSIC` / `SKILLS` / `BACK` | Classic rules (no skill buttons, no wind effects) / Skills rules (skills + wind) / Back |
| Mode | `TWO PLAYERS` / `VS COMPUTER` / `BACK` | Hot-seat two player / vs computer / Back |
| Pause | `RESUME` / `MAIN MENU` / volume `-` `+` / `MUTE MUSIC` | Resume / main menu / adjust or mute music |

- During a match press `ESC` or click the top-right `MENU` button to open Pause (the board and AI are fully frozen); press `ESC` or click `RESUME` to return.
- Board: 7 columns × 9 rows, 72 px per cell, coordinates `x=0..6` (left→right), `y=0..8` (top→bottom). Red is on top (`y=0..2`), Blue on bottom (`y=6..8`), river at `y=3..5`.
- Right status panel: `TURN`, `STEP`, `STATE` (`RUNNING` / `RED_WIN` / `BLUE_WIN` / `DRAW`), skill card (shown only in Skills mode; buttons depend on mode: **vs Computer** shows only the human Red pair `SHIELD` / `POWER` plus a compact count of both sides' uses; **Two Players** gives Red and Blue each their own `SHIELD` / `POWER` pair with individual counts), `SELECTED` / `LAST MOVE` / `MOVE LOG`, and five function buttons (`SAVE` / `LOAD` / `UNDO` / `AI` / `RESTART`).
- Bottom Christmas shop strip: `CHRISTMAS SHOP`, `POINTS x / 3`, `REDEEM`, `SKIN`.
- Rank codes: `M` Mouse, `C` Cat, `D` Dog, `W` Wolf, `P` Leopard, `T` Tiger, `L` Lion, `E` Elephant. Example move `1 R-M (0,2)->(0,3)`; `x B-C` marks a capture; skill entry e.g. `R SHIELD @ (2,1)`.

---

## 三、操作说明 / 3. Controls

### 3.1 鼠标 / Mouse

**中文**
- 选子与走子（两步）：先点「当前回合方」的一只活兽，合法落点高亮——软绿框＝可走，橙色双圈＝可吃；再点高亮目标格完成走子或吃子。
- 已选中时：点另一只己方兽＝改选；点已选兽本身＝取消选中。
- 对局面板五按钮均可鼠标点击：`SAVE` 存档、`LOAD` 读档、`UNDO` 悔棋、`AI` 切换人机、`RESTART` 重开（保持当前模式）。
- 商店条：`REDEEM` 兑换圣诞皮肤（满 3 局）、`SKIN` 装备/卸下圣诞皮肤（需已解锁）。
- 棋盘外点击忽略；棋局结束后棋盘冻结，仅面板按钮、快捷键与 `MENU` 可用。

**English**
- Two-click move: click one living piece of the side to move; legal destinations highlight — soft green frame = move, orange double ring = capture. Click a highlighted cell to execute.
- While selected: click another own piece to switch selection; click the selected piece again to deselect.
- All five status-panel buttons are mouse-operable: `SAVE`, `LOAD`, `UNDO`, `AI` (toggle human/AI), `RESTART` (restart in the current mode).
- Shop strip: `REDEEM` to unlock the Christmas skin (at 3 points), `SKIN` to equip/unequip it (requires unlock).
- Clicks outside the board are ignored. When the game is over the board freezes; only panel buttons, hotkeys, and `MENU` remain active.

### 3.2 技能释放（仅技能模式）/ Casting Skills (Skills mode only)

**中文**
- 两种方式进入瞄准：点右侧技能卡的 `SHIELD`（金钟罩）或 `POWER`（神兵附体）按钮，或按 `1` / `2` 键。再按一次同一技能＝取消瞄准。
- 按钮按对局模式区分：**人机对战**只显示并响应人类（红方）的一对按钮；**双人热座**红、蓝双方各有一对按钮，各自标出剩余次数。**非当前回合方的按钮置灰且不响应**；人机模式下也不允许玩家操作蓝方技能。
- 次数按「方 × 技能」独立计算：每方每种技能各 3 次（即金钟罩、神兵附体各自独立 3 次，互不占用）。
- 进入瞄准后点「己方一只活兽」施放；点空格/敌兽或施放成功都会自动解除瞄准。
- 金钟罩：该兽 2 回合内免疫被吃；神兵附体：该兽 2 回合内战力 +2。
- 技能不换边、不判胜，施放后仍轮到己方走子；施放前会拍快照，悔棋可连同增益一起撤销。
- 技能模式下人机对战，电脑（蓝方）也会用 Alpha-Beta 搜索（深度 4）决策走子与施放技能。

**English**
- Enter aiming by clicking the `SHIELD` or `POWER` button on the right skill card, or pressing `1` / `2`. Press the same skill again to cancel aiming.
- Buttons depend on mode: **vs Computer** shows and responds only to the human (Red) pair; **Two Players** gives Red and Blue each their own pair, each with its own remaining count. **Buttons of the side not to move are greyed out and inert**; in vs-AI mode the player cannot operate Blue's skills.
- Uses are counted per side × per skill: 3 uses for each skill of each side (Shield and Power are independent, 3 each, not shared).
- While aiming, click one living own piece to cast. Clicking an empty/enemy cell or a successful cast clears aiming.
- `SHIELD` (Golden Bell): the piece is immune to capture for 2 turns. `POWER` (Divine Power): +2 strength for 2 turns.
- A skill does not pass the turn or check victory; the same side still moves afterward. A snapshot is taken before casting so Undo rolls back the buff too.
- In Skills vs-computer mode, the AI (Blue) also uses Alpha-Beta search (depth 4) to decide moves and skill casting.

### 3.3 快捷键 / Keyboard Shortcuts

| 键 / Key | 中文作用 | English |
|---|---|---|
| `R` | 重开当前对局 | Restart current round |
| `S` | 存档到 `save.txt` | Save to `save.txt` |
| `L` | 从 `save.txt` 读档 | Load from `save.txt` |
| `U` | 悔棋 | Undo |
| `N` | 切换人机 / 人人 | Toggle AI / two-player |
| `X` | 装备/卸下圣诞皮肤（需已解锁） | Equip/unequip Christmas skin (requires unlock) |
| `1` | 瞄准金钟罩（技能模式） | Aim Shield (Skills mode) |
| `2` | 瞄准神兵附体（技能模式） | Aim Power (Skills mode) |
| `ESC` | 对局中→暂停；暂停中→继续 | In game → Pause; in Pause → Resume |

快捷键与对应面板按钮/技能按钮共用同一动作逻辑，仅在对局中与棋局结束态生效；菜单页、暂停页忽略 `R/S/L/U/N/X/1/2`。

Shortcuts share the same action logic as their buttons and work only during play and the game-over state; menu and pause pages ignore `R/S/L/U/N/X/1/2`.

---

## 四、游戏规则 / 4. Rules of Jungle Chess

**中文**
- 等级由低到高：鼠(1) < 猫(2) < 狗(3) < 狼(4) < 豹(5) < 虎(6) < 狮(7) < 象(8)；红方先走，轮流走子。
- 基本走法：沿上下左右走一格到陆地、陷阱或对方兽穴。
- 吃子：可吃等级 ≤ 自己的敌兽；两条特例——**鼠吃象**（也能吃同级鼠，不能吃猫~狮），**象不吃鼠**（能吃其余所有等级）。
- 河道：列 `1,2` 与 `4,5`、行 `3,4,5` 的两块 2×3 水域，第 3 列是陆桥。
  - **只有鼠能下水**，其余兽不能踏入水面。
  - **隔地形不互咬**：水里的鼠与岸上的兽不能互相吃。
- 狮虎跳河：从陆地沿直线跨越连续水面，正好落在对岸第一块陆地；水面有兽（鼠）挡路则不能跳，落水非法。技能模式下跳河另受风向限制（见第五节）。
- 陷阱：红方陷阱 `(2,0),(4,0),(3,1)`，蓝方陷阱 `(2,8),(4,8),(3,7)`。敌兽站在「攻方陷阱」内战力视为 0，任意兽可吃。
- 兽穴：红穴 `(3,0)`、蓝穴 `(3,8)`；**不得进入自家兽穴**，进入对方兽穴立即获胜。
- 胜负（每步后判定）：进对方兽穴／吃光对方全部兽／当前方无合法走法（被困死）判对方胜；双方均无兽为平局。

**English**
- Ranks low→high: Mouse(1) < Cat(2) < Dog(3) < Wolf(4) < Leopard(5) < Tiger(6) < Lion(7) < Elephant(8). Red moves first; sides alternate.
- Basic move: one orthogonal step onto land, a trap, or the opponent's den.
- Capture: capture an enemy of equal or lower rank, with two exceptions — **Mouse eats Elephant** (and same-rank Mouse; cannot take Cat..Lion), **Elephant cannot eat Mouse** (takes all other ranks).
- River: two 2×3 water blocks at columns `1,2` and `4,5`, rows `3,4,5`; column `3` is a land bridge.
  - **Only the Mouse may enter water**; all other pieces are forbidden from stepping onto water.
  - **No cross-terrain capture**: a Mouse in water and a piece on land cannot capture each other.
- River jump (Lion/Tiger): from land, jump in a straight line across consecutive water to the first land cell on the opposite bank; blocked if any piece (e.g. a Mouse) is on the water, and landing in water is illegal. In Skills mode jumps are also wind-restricted (Section 5).
- Traps: Red `(2,0),(4,0),(3,1)`, Blue `(2,8),(4,8),(3,7)`. An enemy standing **in the attacker's trap** has strength 0 and can be captured by any piece.
- Dens: Red `(3,0)`, Blue `(3,8)`. A piece **may not enter its own den**; entering the opponent's den wins immediately.
- Victory (checked after each move): enter the opponent's den / capture all enemy pieces / leave the opponent with no legal move. Both sides empty is a draw.

---

## 五、创新机制：技能与风向 / 5. Innovative Mechanics: Skills and Wind

**中文**
技能系统独立在 `skill.h` / `skill.cpp`，未改动 `piece` / `board`。
- **增益多态类族**：抽象基类 `buff` + 派生类 `shieldbuff`（金钟罩，免被吃）、`powerbuff`（神兵附体，战力 +2）；每方每种技能各 3 次，增益持续 2 回合，同兽不可重复挂同类增益。
- **风向跳河**：每 2 回合随机刷新风向（北/南/西/东/无风）与受益方（红/蓝/双方）。非无风时，只有受益方的狮/虎可**沿风向**跳河，逆风或侧风不能跳；无风时回归标准跳河规则。首回合为无风。

**English**
The skill system lives in `skill.h` / `skill.cpp`; `piece` and `board` are unchanged.
- **Polymorphic buff family**: abstract base `buff` with derived `shieldbuff` (Golden Bell, immune to capture) and `powerbuff` (Divine Power, +2 strength). 3 uses per side per skill, each buff lasts 2 turns, and the same piece cannot receive the same buff twice.
- **Wind-controlled river jump**: every 2 turns the wind refreshes randomly with a direction (North/South/West/East/Calm) and a favoured side (Red/Blue/Both). When not Calm, only the favoured side's Lion/Tiger may jump **along the wind direction**; jumping against or across the wind is illegal. Calm restores the standard jump rule. The first turn starts Calm.

---

## 六、文件读写 / 6. File I/O

所有文件为工作目录下的纯文本。

| 文件 / File | 说明 / Description |
|---|---|
| `save.txt` | 手动存档（`S`/`SAVE`、`L`/`LOAD`）；格式 `JUNGLE_SAVE_V2`（兼容读 `V1`）：魔法行 + 当前方与状态 + 16 行兽数据 + 技能/风向段 |
| `undo_N.txt` | 悔棋快照，每次走子或放技能前按栈深编号拍一份；V2 含技能状态，撤销时一并回滚 |
| `moves.log` | 棋谱，逐步追加；重开/读档时截断并写 `===== new game =====` / `===== load save =====` |
| `shop.txt` | 商店进度（`points <n>` / `unlocked <0\|1>`），跨程序重启保留，满 3 局可兑换圣诞皮肤 |

**中文**
- 读档会先完整校验格式与坐标，失败则静默忽略、不弹窗、不阻塞；读进来的可能是已结束的对局。
- 悔棋 `U`：人机模式下连电脑那一步一起撤，退回「轮到红方」才停；可无限回退到本局起点，输了也能悔棋复活。`RESTART` 与 `L` 清空快照栈。
- 商店进度按「打完的局数」计（不论胜负平），累计不归零、兑换不消耗进度；满 3 局点 `REDEEM` 解锁圣诞皮肤，`SKIN` / `X` 装备或卸下。

**English**
- Load validates the whole format and coordinates first; on failure it silently does nothing (no dialog, no blocking). A loaded save may be a finished game.
- Undo `U`: in vs-AI mode it rolls back both the AI's reply and the human move, stopping when it is Red's turn again. Unlimited within the round; also works after a loss. `RESTART` and `L` clear the snapshot stack.
- Shop progress counts **completed games** (win/loss/draw alike), never resets and is not consumed on redeem. At 3 points click `REDEEM` to unlock the Christmas skin; `SKIN` / `X` equips or unequips it.

---

## 七、操作与输入限制（评分重点）/ 7. Operation and Input Restrictions

> 以下限制由程序强制执行，触发时属于正常行为，**不是 bug**。
> The following are enforced by design — triggering them is expected behaviour, **not a bug**.

1. **选子限制**：只能选「当前回合方」的活兽；点空格、对方兽或非当前方兽在未选中时无反应。
   **Selection**: only a living piece of the side to move can be selected.
2. **合法落点限制**：仅在 `islegalmove()` 判为合法的格子生效（见第四节 + 第五节风向）；高亮格即全部合法落点，点其他格不移动。
   **Legal targets only**: a move executes only on `islegalmove()`-legal cells (Section 4 + wind); highlighted cells are the complete legal set.
3. **坐标范围**：`x∈[0,6]`、`y∈[0,8]`；棋盘外点击忽略，越界走法拒绝。
   **Coordinate bounds**: `x` in `0..6`, `y` in `0..8`; outside clicks ignored, out-of-bounds moves rejected.
4. **不得进自家兽穴**：红不得入 `(3,0)`，蓝不得入 `(3,8)`。
   **No entering own den**: Red `(3,0)`, Blue `(3,8)`.
5. **下水与吃子限制**：仅鼠能入水；水陆之间不可互吃；狮虎跳河须跨连续水面并落在对岸第一块陆地，水面有兽挡路则不可跳。
   **Water & capture**: only Mouse enters water; no cross-terrain capture; Lion/Tiger jump must be clear and land on the opposite bank.
6. **技能限制**：仅技能模式可用；仅能对当前方活兽施放；每方每种技能各 3 次（金钟罩、神兵附体独立计）；同兽不可重复挂同类增益；**非当前回合方的按钮置灰且不响应**，人机模式下蓝方技能由 AI 操作、玩家不可点；次数用尽或经典模式下按钮置灰/无效；瞄准中点空格或敌兽会取消且不消耗次数。
   **Skills**: Skills mode only; only on a living own piece; 3 uses/side/skill (Shield and Power counted independently); no duplicate buff of the same kind on one piece; **buttons of the side not to move are greyed out and inert**, and in vs-AI mode Blue's skills are AI-controlled and not clickable; buttons greyed out / inert in Classic mode or at 0 uses; clicking empty/enemy while aiming cancels without consuming a use.
7. **风向限制**：非无风时仅受益方狮虎可顺风跳河（技能模式相关）。
   **Wind**: when not Calm, only the favoured side's Lion/Tiger may jump along the wind (Skills-related).
8. **棋局结束冻结**：`STATE` 为 `RED_WIN`/`BLUE_WIN`/`DRAW` 时棋盘不接受走子/技能，仅 `RESTART`/`R`、`L`、`U`、`MENU` 及面板按钮可用。
   **Frozen when finished**: on `RED_WIN`/`BLUE_WIN`/`DRAW` the board stops accepting moves/skills; use `RESTART`/`R`, `L`, `U`, `MENU`, or panel buttons.
9. **暂停冻结**：暂停页棋盘与 AI 全部冻结，快捷键 `R/S/L/U/N/X/1/2` 无效。
   **Pause freeze**: in Pause, board and AI are frozen and hotkeys `R/S/L/U/N/X/1/2` are ignored.
10. **存读档输入**：`save.txt` 须为合法 V1/V2 文本，文件名固定、无手动路径输入；文件缺失或损坏时 `L` 静默无效。
    **Save/load input**: `save.txt` must be valid V1/V2 text; fixed filename, no manual path; missing/corrupt file makes `L` a silent no-op.
11. **悔棋输入**：快照栈空时 `U` 无效。
    **Undo input**: `U` with an empty stack is a no-op.
12. **人机模式**：默认双人热座；`N` 或 `AI` 开启后电脑执**蓝方**，玩家始终执**红方**，电脑有思考冷却。
    **AI mode**: default two-player; when on (`N`/`AI`) the computer plays **Blue**, the human always plays **Red**, with a think delay.
13. **皮肤输入**：圣诞皮肤须先打满 3 局并 `REDEEM` 解锁；未解锁时 `CHRISTMAS`、`SKIN`、`X` 不生效。
    **Skin input**: Christmas skin requires 3 completed games + `REDEEM`; until unlocked, `CHRISTMAS`/`SKIN`/`X` have no effect.
14. **键位输入**：仅识别上述单键按下，长按不连发；其余键无效。
    **Keyboard**: only the listed single-key presses are bound; no key-repeat, all other keys inert.

---

## 八、已知说明 / 8. Notes

- 音效需编译时定义 `RENDERER_AUDIO_ON`；默认构建脚本只定义 `RENDERER_USE_RAYLIB`，因此默认无音效，但暂停页的音量/静音按钮仍可操作音乐音量。
  Audio requires `RENDERER_AUDIO_ON` at compile time; the default build scripts only define `RENDERER_USE_RAYLIB`, so audio is off by default, while the Pause page volume/mute buttons still adjust music volume.
- 风向状态由 Model 引擎随回合刷新并影响狮虎跳河；经典（CLASSIC）规则界面不显示技能按钮与风向，技能施放在经典规则下不可用。
  Wind is refreshed by the Model engine each turn and affects Lion/Tiger jumps; the Classic rules UI hides skill buttons and wind, and skills cannot be cast in Classic mode.
- 素材缺失时退化为纯色/静音，不会崩溃；运行前请确认 `assets/` 与可执行文件在同一工作目录。
  Missing assets degrade to flat colours/silence without crashing; ensure `assets/` sits in the working directory alongside the executable.
