# 斗兽棋 C++ 项目 —— 测试用例与演示说明 / Test Cases & Demo Notes

> 斗兽棋（Jungle Chess）C++ 项目｜测试用例集（对应课程必交项 Test Cases and Software Usage Screen Recording）
> 覆盖全部功能与分支：基础规则、吃子、水陆与跳河、风向、技能、胜负、文件 I/O、菜单/交互、操作限制。
> Jungle Chess C++ project | Test suite for the mandatory "Test Cases and Software Usage Screen Recording" deliverable. Covers all features and branches: core rules, capture, water/river jump, wind, skills, victory, file I/O, menus/interaction, and input restrictions.

---

## 1. 测试环境与方法 / Environment & Method

| 项 Item | 内容 Content |
|---|---|
| 语言 / 标准 Language | C++14 / C++17（CMake 设 C++14；本机以 `clang++ -std=c++14 -Wall` 验证） |
| 构建 Build | `build.bat`（MSVC + Raylib）或 `CMakeLists.txt`；9 个源文件 `main / GameController / moveprovider / Renderer / piece / board / game / saveload / skill` |
| 运行 Run | 从含 `assets/` 的目录启动 `jungle.exe`；逻辑窗口 1000×900，可最大化缩放 |
| 方法 Method | ① Model 层：以 V2 存档精确构造场景，自动化断言 `islegalmove / trymove / useskill / checkwin / save / load`（§2）；② 界面与交互层：按 §3 逐项手动走查并截图；③ 完整玩法录屏见 §5 |

> Model 层 §2 的 33 项断言已在本机用当前 `main` 源码实际编译运行并全部通过（`ALL PASSED: 33 checks`）；§3 的界面与交互项已在最终构建上逐项走查并归档截图（见 `screenshots/`），§5 的录屏与截图已提交。
> The 33 Model assertions in §2 were compiled and run against the current `main` sources (`ALL PASSED: 33 checks`). GUI/interaction cases (§3) were walked through on the final build with screenshots archived in `screenshots/`; the screen recording and screenshots are submitted (§5).

---

## 2. Model 层自动化测试（已实测通过）/ Model Automated Tests (Verified)

> 通过 V2 存档构造确定局面，逐条断言；表格「结果」列均为实测结果。
> Deterministic positions built via V2 save files; every "Result" below is an actual observed result.

| 编号 ID | 测试项 Test case | 前置 / 输入 Setup & input | 预期 Expected | 结果 Result |
|---|---|---|---|---|
| TC-01 | 初始局面 Initial state | 构造 `game` | 红先手、`RUNNING`、每方两技能各 3 次（共 6）、首回合无风、鼠(0,2)→(0,3) 合法、跨 2 格(0,2)→(0,0) 非法 | PASS |
| TC-02 | 边界与非法走子 Bounds & illegal move | 越界(-1,0)、原地(0,2)→(0,2)、非相邻跳 | 均判非法 | PASS |
| TC-03 | 吃子克制 Capture hierarchy | 鼠邻象、象邻鼠（陆地） | 鼠吃象合法；象不吃鼠 | PASS |
| TC-04 | 水陆规则 Water & land | 鼠在水中(1,3)、岸上猫(0,3) | 岸上猫不能吃水中鼠；鼠可在水中游到(1,4) | PASS |
| TC-05 | 跳河与风向 River jump & wind | 红狮(1,2) 对岸(1,6)；无风 / 南风受益红 / 南风受益蓝 / 落水格(1,4) | 无风可跳；南风+红可跳；南风+蓝不可跳；落水格非法 | PASS |
| TC-06 | 技能施放与次数 Skill & uses | 红狮套盾、同兽重复套盾、红猫神兵、非法坐标、`restart()` | 首次成功且次数 3→2；重复拒绝；非法坐标拒绝；重开次数复位 | PASS |
| TC-07 | 金钟罩免吃 Shield immunity | 蓝象(0,1) 邻红狮(0,0)，无盾 / 有盾 | 无盾可吃；有金钟罩则红狮免疫被吃 | PASS |
| TC-08 | 文件 I/O 与校验 File I/O | V2 存档 roundtrip、V1 旧档、错误魔法字坏档 | V2 恢复技能次数与金钟罩；V1 兼容读回；坏档拒绝 | PASS |
| TC-09 | 胜负判定 Victory | 红鼠(3,7)→蓝兽穴(3,8) 后 `checkwin()` | 走入合法、`state == RED_WIN` | PASS |

---

## 3. 界面与交互测试用例（现场走查 + 截图）/ GUI & Interaction Cases

> 预期结果均按当前代码核对；「截图」列给出归档文件名，全部截图已随本文件提交在 `screenshots/` 目录。
> Expected results match the current code; the "Screenshot" column gives the archive filename, and all screenshots are committed in the `screenshots/` directory.

| 编号 ID | 测试项 Test case | 操作步骤 Steps | 预期结果 Expected | 截图 Screenshot |
|---|---|---|---|---|
| UI-01 | 启动与主菜单 Launch & title | 双击 `运行.command` / `jungle.exe` | 标题页出现，`assets/` 贴图加载；缺资源退化为纯色不崩溃 | `shot_01_title.png` |
| UI-02 | 四页菜单 Menu flow | `START`→`CLASSIC`/`SKILLS`→`PVP`/`PVE`；`BACK` 逐级返回 | 每级按钮生效，返回路径正确 | `shot_02_menu.png` |
| UI-03 | 经典模式走子 Classic move | 选 `CLASSIC`→`PVP`→点己方兽→点高亮格 | 棋子移动、STEP+1、换边；不显示技能卡/风向 | `shot_03_classic.png` |
| UI-04 | 技能模式与风向显示 Skills & wind badge | 选 `SKILLS`→`PVE` | 右侧技能卡显示 SHIELD/POWER 按钮、双方剩余次数、风向徽章（方向+受益方+剩余回合）；河面涟漪随风向漂移 | `shot_04_skills_wind.png` |
| UI-05 | 金钟罩 SHIELD | 点 `SHIELD`（或按 `1`）→点己方活兽 | 进入瞄准提示，选中后挂盾、金钟罩次数-1；再点同按钮取消瞄准不消耗次数 | `shot_05_shield.png` |
| UI-06 | 神兵附体 POWER | 点 `POWER`（或按 `2`）→点己方活兽 | 战力+2 生效、次数-1；施放不换边、不判胜 | `shot_06_power.png` |
| UI-07 | 技能次数与置灰 Uses & grey-out | 反复施放至某技能 0 次；切非当前方回合 | 次数用尽或非当前方按钮置灰不响应；人机模式蓝方技能由 AI 操作、玩家不可点 | `shot_07_greyout.png` |
| UI-08 | 存档 / 读档 Save / Load | 按 `S` 存档→走数步→按 `L` 读档 | 棋盘、回合、技能次数、增益、风向完整还原 | `shot_08_load.png` |
| UI-09 | 悔棋 Undo | 吃子或施放技能后按 `U` | 回退一步（人机连电脑一步一起撤）、被吃兽复活、增益与风向一并回滚 | `shot_09_undo.png` |
| UI-10 | 切换 AI / 重开 AI toggle / Restart | 按 `N` 切换人机/双人；按 `R` 重开 | 电脑执蓝方并有思考冷却；重开回初始局面、次数与风复位 | `shot_10_restart.png` |
| UI-11 | 商店与圣诞皮肤 Shop & skins | 完成 3 局→`REDEEM`→`SKIN`/`X`；重启查看 `shop.txt` | 解锁后可切换圣诞棋盘/棋子/BGM，重启后进度保留 | `shot_11_xmas.png` |
| UI-12 | 暂停与音量 Pause & volume | 按 `ESC`→音量 `-/+`、静音→`RESUME`/`ESC` | 暂停页棋盘与 AI 全冻结、音量生效；继续后恢复 | `shot_12_pause.png` |
| UI-13 | 窗口最大化缩放 Resize | 点系统标题栏「最大化」→点棋子走子 | 棋盘等比缩放居中，点击/悬停不错位 | `shot_13_resize.png` |
| UI-14 | 胜利结算 Victory screen | 走入敌方兽穴或吃光对方 | 显示 `RED WINS`/`BLUE WINS`、结算演出；棋盘冻结，仅 `R`/`L`/`U`/`MENU` 可用 | `shot_14_win.png` |

---

## 4. 操作与输入限制验证 / Input Restriction Verification

> 与 `UserManual.md` §7 的限制矩阵一一对应；触发属设计约束，不是 bug。
> Matches the restriction matrix in `UserManual.md` §7; enforced behaviour is by design, not bugs.

| # | 限制 Restriction | 验证动作 Verification | 预期 Expected |
|---|---|---|---|
| 1 | 只选当前方活兽 | 点空格 / 对方兽 / 非当前方兽 | 无反应 |
| 2 | 仅合法落点生效 | 点非高亮格 | 不移动（高亮格 = `islegalmove()` 全集） |
| 3 | 坐标范围 x∈[0,6]、y∈[0,8] | 点棋盘外 | 忽略 |
| 4 | 不进自家兽穴 | 红往(3,0)、蓝往(3,8) | 非法 |
| 5 | 水陆与跳河 | 非鼠下水、水陆互吃、水面有鼠挡跳河 | 均拒绝 |
| 6 | 技能限制 | 经典模式、次数用尽、非当前方、重复挂增益、瞄准中点空格/敌兽 | 按钮置灰/拒绝；取消瞄准不消耗次数 |
| 7 | 风向限制 | 逆风或侧风时狮虎跳河 | 非法 |
| 8 | 棋局结束冻结 | 结束后走子/放技能 | 棋盘拒绝；仅 `R`/`L`/`U`/`MENU` 与面板按钮可用 |
| 9 | 暂停冻结 | 暂停时按 `R/S/L/U/N/X/1/2` | 全部无效 |
| 10 | 存读档输入 | 缺失或损坏 `save.txt` 时按 `L` | 静默无效，不崩溃 |
| 11 | 悔棋输入 | 快照栈空时按 `U` | 无效 |
| 12 | 人机模式 | 默认双人；`N`/`AI` 开启后玩家红方、电脑蓝方 | 电脑自动应手、有冷却 |
| 13 | 皮肤输入 | 未打满 3 局时 `REDEEM`/`SKIN`/`X` | 不生效 |
| 14 | 键位输入 | 长按快捷键 | 不连发，仅单键按下触发一次 |

### 4.1 键盘快捷键实测 / Keyboard Shortcut Verification

> 快捷键在**对局中与结束态**生效（`phase_ == PHASE_PLAYING || PHASE_OVER`），菜单页与暂停页一律忽略。
> 键位表为数据驱动结构（`GameController.cpp` 的 `HOTKEYS[]`，形如 `{按键, 成员函数指针}`），与面板按钮复用同一批动作函数，因此键位与按钮行为完全一致。

| 键 Key | 动作 Action | 实测结果 Verified Result | 截图 Screenshot |
|---|---|---|---|
| `R` | 重开本局 `restartRound` | 棋盘复位至初始布局、`STEP` 归 0、`TURN` 回到 `RED`、`MOVE LOG` 清空、`UNDO` 置灰 | `key_r_restart.png` |
| `S` | 存档 `doSave` | `save.txt` 被重写（文件修改时间更新） | — |
| `L` | 读档 `doLoad` | 恢复上次存档局面 | `shot_08b_demo_save.png` |
| `U` | 悔棋 `doUndo` | 回滚到上一手（技能增益与风向一并回滚） | `shot_09_undo.png` |
| `N` | 切换人机 `toggleAi` | 人机/双人模式切换 | — |
| `X` | 切换皮肤 `toggleSkin` | 圣诞皮肤开关（需先解锁） | `shot_11_xmas.png` |
| `1` / `2` | 技能瞄准 `armShield` / `armPower` | 右侧技能卡对应按钮高亮，进入选目标状态 | `shot_05_shield.png` |
| `ESC` | 暂停 / 继续 `openPause` / `resumeGame` | 暂停页弹出，棋盘与 AI 全部冻结；再按恢复 | `key_esc_pause.png` |

> 实测方式：以 Windows 硬件扫描码投递 `WM_KEYDOWN`（与真实键盘等价），并用「文件修改时间变化 / 界面状态变化」双重判定。
> 附注：raylib 的按键状态由窗口消息回调 `HandleKey()` 从 `WM_KEYDOWN` 的扫描码查表得出（`keyboardKeyFromScancode[]`），
> 因此**字符消息（`WM_CHAR`）不会触发快捷键**——这是引擎层的输入机制，与游戏逻辑无关。

---

## 5. 完整玩法演示录屏与截图归档 / Screen Recording & Screenshots

> 课程要求：为游戏软件描述测试内容并附截图，提交完整玩法录屏（视频文件或云链接），并准备答辩演示数据。
> Required: describe test content with screenshots, submit a complete gameplay screen recording (video file or cloud link), and prepare defense demo data.

**录屏流程建议 / Suggested recording script**（覆盖所有主要功能分支，约 2–3 分钟）：
1. 启动 → 主菜单 → `START` → `SKILLS` → `VS COMPUTER`（UI-01/02/04）
2. 点 `SHIELD`（或 `1`）给己方兽套盾 → 点 `POWER`（或 `2`）给另一兽加战力（UI-05/06）
3. 走子、吃子，展示风向徽章与顺/逆风跳河差异（TC-03/05、UI-04）
4. `S` 存档 → 走几步 → `L` 读档 → `U` 悔棋（含增益/风向回滚）（UI-08/09）
5. `N` 切 AI、`R` 重开；`ESC` 暂停调音量（UI-10/12）
6. 商店 `REDEEM` + `SKIN` 圣诞皮肤；点标题栏最大化按钮验证缩放（UI-11/13）
7. 走入敌方兽穴 → 胜利结算画面（UI-14）

**归档清单 / Archive checklist**：
- [x] 截图 `shot_01_title.png`…`shot_14_win.png`（§3 表格「截图」列，共 15 张）已放入 `screenshots/`；其中 `shot_08b_demo_save.png` 为答辩演示存档读档画面
- [x] 键盘快捷键实测截图 `key_r_restart.png`（`R` 重开复位）与 `key_esc_pause.png`（`ESC` 暂停）放入 `screenshots/`，对应 §4.1 快捷键验证表
- [x] 完整录屏 `demo_video.mp4`（短版）与 `JungleChess_Feature_Demo_Extended_2m30.mp4`（加长版）
- [x] 答辩演示数据：仓库内 `save.txt`（红鼠已推进到 (3,7)、风向 NORTH 剩 2 回合），与可执行文件同目录，现场按 `L` 直接读档即可展示技能 / 悔棋 / 胜负
- [x] 提交前清理其余测试残留（`undo_*.txt`、`moves.log`、`shop.txt`），仓库仅保留演示用 `save.txt`

---

## 6. 测试结论 / Conclusion

> Model 层 33 项自动化断言（§2）全部通过，覆盖走法合法性、吃子克制、水陆/跳河、风向跳河、金钟罩与神兵附体、V1/V2 文件 I/O 与胜负判定；界面与交互 14 项（§3）、输入限制 14 条（§4）按上表在最终构建上逐项走查并附截图与录屏（§5）。
> All 33 Model assertions (§2) pass, covering move legality, capture hierarchy, water/river jump, wind jump, shield/power buffs, V1/V2 file I/O and victory; the 14 GUI/interaction cases (§3) and 14 input restrictions (§4) are to be walked through on the final build with screenshots and the screen recording (§5).
