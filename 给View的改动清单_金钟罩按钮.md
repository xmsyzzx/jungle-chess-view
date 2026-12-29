# 技能按钮实现记录（金钟罩 SHIELD + 神兵附体 POWER）

> **状态：已完成并上传。** 原《给 View 的改动清单》原本只覆盖金钟罩按钮；
> 因 View 与 Controller 现由同一人负责，已一次性把两个技能都做成右侧面板的鼠标按钮，
> 整体页面风格（配色、圆角卡片、布局）保持不变；界面文字已合并成员 B v24 的标准清晰英文字体（DrawText / MeasureText），水面涟漪也合并为成员 B 的 `assets/ripple.png` 贴图动画，圣诞版音频与皮肤资源完整保留。
> 对应代码：`Renderer.h` / `Renderer.cpp`（v22）+ `GameController.cpp`。

---

## 一、最终交付的两个按钮

右侧技能卡 `(618, 208, 284, 139)` 内，"SKILLS LEFT" 下方一行放两个按钮：

| 按钮 | 逻辑坐标 `(x, y, w, h)` | View 命中接口 | Controller 动作 |
|---|---|---|---|
| SHIELD（金钟罩） | `(628, 226, 128, 24)` | `renderer::hitShieldButton(px, py)` | `armShield()` → `armSkill(SKILL_SHIELD)` |
| POWER（神兵附体） | `(764, 226, 128, 24)` | `renderer::hitPowerButton(px, py)` | `armPower()` → `armSkill(SKILL_POWER)` |

- 按钮样式沿用状态面板五按钮（`drawButtonSkin` + 圆角阴影 / 白边 / `pixelTextCenter`），只改这一行内容，其余界面不动。
- 瞄准中（`skillArmed_ == 1 / 2`）对应按钮高亮；技能次数按「方 × 技能」独立计：红/蓝各有金钟罩 3 次、神兵附体 3 次（一局合计 12 次），因此只置灰该方该技能（`game.usesleft(game.getcurrentside(), SKILL_SHIELD/SKILL_POWER) <= 0`），按钮右上角显示 `x剩余`、R/B 区分别显示 `S3 P3`；悬停与按下有反馈；点击音效在 `updateButtonFeedback()` 中已接入。
- `skillMode_ == false`（CLASSIC 规则）时不画按钮，仍显示原来的 `CLASSIC RULES` 卡片。
- 底部提示更新为 `CLICK SHIELD / POWER +2`；`1` / `2` 键保留为等价快捷键，按钮与快捷键共用同一动作函数，不复制技能逻辑。

## 二、纯鼠标操作流程

1. 点右侧 `SHIELD` 或 `POWER` 按钮 → 进入瞄准（再点同一按钮取消，点另一个按钮直接切换）。
2. 点棋盘上己方一只活兽 → `game_.useskill(...)` 施放，记入 MOVE LOG 与 `moves.log`，次数减 1。
3. 点空格 / 敌兽 / 取消瞄准 → 自动解除且不消耗次数。
4. 经典模式或次数用尽 → 按钮不显示或置灰，点击无效。

## 三、整合说明

- 以 View 队友最后两个提交（`ce37c74`、`71f9029`，含离屏 `canvasFrame_` 全屏等比缩放修复与 `FLAG_WINDOW_UNDECORATED`）为底，把原单条通栏 SHIELD 按钮拆成 SHIELD / POWER 并排双按钮，保留其像素面板配色与状态文案风格。
- 命中矩形只定义在 `Renderer.cpp`（`SHIELD_BTN` / `POWER_BTN`），Controller 通过 `hitShieldButton` / `hitPowerButton` 调用，不重复定义坐标。
- 按钮名避开 `skill.h` 的 `SKILL_SHIELD` / `SKILL_POWER` 枚举。
- 本地 `build.bat` / `CMakeLists.txt` 同步为包含 `skill.cpp` 的版本；全量 MSVC `/std:c++17 /DRENDERER_USE_RAYLIB` 编译链接通过，生成最新 `jungle.exe`。
