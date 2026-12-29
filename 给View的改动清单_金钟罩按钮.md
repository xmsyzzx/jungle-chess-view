# 给 View（成员 B）的改动清单：金钟罩可视化按钮

> 对应 Controller 提交：`908ed12` — `成员C: 增加棋盘右侧金钟罩按钮点击入口`
> 仓库：`https://github.com/xmsyzzx/jungle-chess-view`（`main`）
> 本清单只涉及 `Renderer.h` / `Renderer.cpp`；Controller 已完成点击命中与动作路由，View 只需把按钮画出来并给出反馈。

---

## 一、Controller 已经做了什么（无需再改）

| 位置 | 内容 |
|---|---|
| `GameController.cpp` 匿名命名空间 | 定义按钮矩形 `SHIELD_BTN = (628, 222, 264, 32)`（1000×900 逻辑坐标）与 `hitShieldButton(px, py)` |
| `GameController::handleClick()` | 棋盘点击前先判 `if (hitShieldButton(mouseX, mouseY)) { armShield(); return; }` |
| `GameController::armSkill()` | 沿用原有校验：仅 `PHASE_PLAYING` + `skillmode_` + `usesleft(currentside) > 0`；再点一次取消瞄准，与选子互斥 |
| `GameController::uiPhase()` | 每帧推送 `setskillarmed(skillarmed_ < 0 ? -1 : skillarmed_ + 1)`，即 `-1` 未瞄准 / `1` 金钟罩 / `2` 神兵附体 |
| `GameController::inputPhase()` | 已把原始窗口坐标经 `windowToLogical()` 转换后再传给 `handleClick`，全屏下按钮自动对齐 |

**交互流程**：点按钮 → `skillarmed_ = SKILL_SHIELD` → View 高亮按钮与己方兽 → 点己方一只活兽 → `game_.useskill(SKILL_SHIELD, x, y)` → 记棋谱、解除瞄准。

---

## 二、View 必做（3 项）

### 1. 在 `Renderer.cpp::drawSkillStatus()` 中画出按钮

- 当前技能卡：`x = PANEL_X + 18 = 618`，`y = BOARD_Y + 148 = 208`，`w = PANEL_W - 36 = 284`，`h = 139`（即 `618..902, 208..347`）。
- 把第 1916 行附近的提示文字 `"1 SHIELD / 2 POWER"` 替换成可点击按钮，**矩形必须与 Controller 完全一致**：
  ```cpp
  const StatusButton SHIELD_BTN = { 628, 222, 264, 32, "SHIELD" };  // 建议放到文件顶部布局常量区
  ```
- 样式沿用 `drawStatusButtons()` 的写法：`inButton(b, mouseX_, mouseY_)` 判悬停、`drawButtonSkin(...)` 贴图、`pixelTextCenter(...)` 写字（View 全英文文案，建议 `SHIELD` 或 `GOLDEN BELL - SHIELD`；提示行仍可保留 `"1 SHIELD / 2 POWER +2"`，但那行现在不是按钮的一部分）。
- 注意：只在 `skillMode_` 为 `true` 时绘制；经典模式继续画原来的 `"CLASSIC RULES"` 卡片。

### 2. 用现有状态给按钮做视觉反馈（不需要新增接口）

| 状态 | 读法 | 表现建议 |
|---|---|---|
| 瞄准中 | `skillArmed_ == 1` | 按钮高亮/按下质感，配合现有 `"SHIELD: PICK YOUR PIECE"` 提示条 |
| 次数用完 | `game.usesleft(game.getcurrentside()) <= 0` | 按钮置灰（参考 `drawStatusButtons()` 中 UNDO 的 disabled 写法） |
| 悬停 / 按下 | `inButton(SHIELD_BTN, mouseX_, mouseY_)` + `IsMouseButtonDown(MOUSE_LEFT_BUTTON)` | 与其余按钮一致的 hover / pressOffset |

`mouseX_ / mouseY_` 由 `setMousePos()` 写入，内部已做 `windowToLogical()`，这里是 1000×900 逻辑坐标，**不要再次换算**。

### 3. （推荐）把按钮纳入点击音效判定

在 `Renderer.cpp::updateButtonFeedback()` 的 `page == -1` 分支中补一句，让点击按钮也有 `playButtonSound()` 反馈：

```cpp
button = button || inButton(SHIELD_BTN, mouseX_, mouseY_);
```

---

## 三、可选（架构对齐，不急）

如果希望"命中检测归 View、动作归 Controller"的惯例与其他按钮一致，可在 `Renderer.h` 增加：

```cpp
static bool hitShieldButton(int px, int py);   // 与 SHIELD_BTN 矩形一致
```

在 `Renderer.cpp` 实现后通知 C，我把 `handleClick()` 里那一行改成 `renderer::hitShieldButton(mouseX, mouseY)` 即可（一行切换，不影响行为）。

---

## 四、验收标准

1. 技能模式开局，点右侧「SHIELD」按钮 → 进入瞄准，按钮高亮，出现 `SHIELD: PICK YOUR PIECE`，己方活兽出现瞄准框。
2. 再点一次同一按钮 → 取消瞄准（也可点棋盘空格取消）。
3. 瞄准中点己方活兽 → 出现金色护盾（`drawShieldShell`），MOVE LOG 与 `moves.log` 多一行 `SHIELD` 记录，技能次数减 1。
4. 次数为 0 或经典模式下点按钮 → 无效果，按钮置灰/不绘制。
5. F11 全屏后点按钮 → 命中位置不错位。
6. 不改变 `setskillarmed()` 的语义（仍为 `-1 / 1 / 2` 的可见热键号，Controller 负责 `skillid + 1` 转换）。
