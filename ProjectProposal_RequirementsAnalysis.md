# 斗兽棋 C++ 项目 —— 立项与需求分析报告 / Project Proposal and Requirements Analysis Report

> 课程：C++ Programming Final Project｜对应提交项：Project Proposal and Requirements Analysis Report
> Course: C++ Programming Final Project | Deliverable: Project Proposal and Requirements Analysis Report
> 说明：本报告写明选题、分组与各自职责、功能与非功能需求、输入/操作约束，以及创新点与课程知识点的对应关系。
> This report states the topic, group members and their respective responsibilities, functional and non-functional requirements, input/operation constraints, and the mapping between innovations and course knowledge points.

> 版本：v1（2026-12-30，与当前交付代码 Controller v7 / Renderer v25 / Model 技能版一致）
> Version 1 (2026-12-30, consistent with the delivered code: Controller v7 / Renderer v25 / Model with skills)

---

## 一、项目概述 / 1. Project Overview

**中文**
- **选题**：斗兽棋（Jungle Chess / Dou Shou Qi）图形化对弈程序，支持双人热座与人机对战。
- **立项动机**：斗兽棋规则比课堂示例更丰富（八级战力、鼠吃象/象不吃鼠、河道与狮虎跳河、陷阱降战力、兽穴胜负），天然适合展示 C++ 的面向对象建模、继承多态与文件 I/O；叠加原创技能与风向机制后，可在功能与设计上做到"比课堂棋类更完善"。
- **项目目标**：
  1. 用规范的多文件 MVC 结构实现完整、可玩、可存档的斗兽棋；
  2. 满足课程 Mandatory 底线（类 + 文件 I/O + `.h`/`.cpp` 多文件结构）并覆盖 Optional 加分知识点（继承、多态、数组、模板等）；
  3. 加入两个规则简洁、能体现知识点的创新机制，兼顾答辩可讲解性；
  4. 三人分工清晰、接口先定死、可并行开发与合并。

**English**
- **Topic**: a graphical Jungle Chess (Dou Shou Qi) game supporting local two-player hot-seat and human-vs-computer play.
- **Motivation**: Jungle Chess has richer rules than the in-class chess example (eight ranks, Mouse-eats-Elephant / Elephant-cannot-eat-Mouse, river and Lion/Tiger jumps, traps, den victory), making it a natural showcase for C++ OOP, inheritance/polymorphism and file I/O. With original skills and wind mechanics, it aims to be "a better version" of the class chess game.
- **Goals**:
  1. Deliver a complete, playable, savable Jungle Chess in a clean multi-file MVC structure;
  2. Meet the Mandatory baseline (classes + file I/O + `.h`/`.cpp` structure) and cover Optional knowledge points (inheritance, polymorphism, arrays, templates, etc.);
  3. Add two concise, explainable innovations that naturally demonstrate those knowledge points;
  4. Keep responsibilities clear and interfaces fixed early so three members work and merge in parallel.

---

## 二、团队与职责分工 / 2. Team and Responsibilities

> 课程要求：小组成员须在立项报告中**明确各自职责**，且所有成员均须参加最终 Demo。
> Course requirement: group members **must specify their respective responsibilities** in the project proposal report, and all members must participate in the individual final Demo.

| 成员 / Member | 角色 / Role | 负责文件 / Files | 职责范围 / Responsibilities |
|---|---|---|---|
| 郑恩和 / Zheng Enhe | Model（数据 + 规则引擎） | `piece.h/.cpp`、`board.h/.cpp`、`game.h/.cpp`、`saveload.h/.cpp`、`skill.h/.cpp` | 定义棋子类族、棋盘、走法/吃子/胜负规则、存档格式，以及独立的技能与风向模块；不碰界面与交互 |
| 刘子沐 / Liu Zimu | View（界面渲染） | `Renderer.h/.cpp`、`assets/` | 只读 `game`/`board` 绘制棋盘、菜单、状态面板、技能按钮与圣诞皮肤；提供按钮命中矩形与坐标换算，不修改数据、不判规则 |
| 王柯宇 / Wang Keyu | Controller（交互 + 调度） | `GameController.h/.cpp`、`moveprovider.h/.cpp`、`main.cpp` | 连接 Model 与 View 的唯一桥梁：屏幕状态机、鼠标/快捷键路由、走子管道、悔棋快照、商店进度、人类/AI 出招策略 |

**中文**
- **协作方式**：第一天先把 Model 的公开接口（`piece.h`/`board.h`/`game.h`）定死，刘子沐（View）、王柯宇（Controller）据此并行开工；任何接口变更先在群内同步。
- **单向数据流**：`main → GameController → (humanpicker / aigreedy) → game.trymove → View 刷新`；Controller 不直接改棋盘，View 只读 `const&`。
- 项目后期 View 与 Controller 由刘子沐、王柯宇协同合并推进，界面与交互（含技能按钮、菜单、AI 决策）统一迭代；郑恩和专注 Model 规则与技能模块。
- **最终 Demo**：三人各自负责讲解并演示自己那一层（郑恩和讲规则与技能/风向，刘子沐讲界面与菜单，王柯宇讲交互、AI 与存读档/悔棋）。

**English**
- **Collaboration**: Model's public interfaces (`piece.h`/`board.h`/`game.h`) were frozen on day one so Liu Zimu (View) and Wang Keyu (Controller) could work in parallel; any interface change was announced to the group first.
- **Unidirectional data flow**: `main → GameController → (humanpicker / aigreedy) → game.trymove → View refresh`; Controller never mutates the board directly and View only reads `const&`.
- Later in the project, View and Controller were co-developed and merged by Liu Zimu and Wang Keyu (skill buttons, menus, AI decisions), while Zheng Enhe focused on the Model rules and skill module.
- **Final Demo**: each member explains and demonstrates their own layer (Zheng Enhe: rules, skills & wind; Liu Zimu: rendering & menus; Wang Keyu: interaction, AI, save/load & undo).

---

## 三、需求分析 / 3. Requirements Analysis

### 3.1 功能需求 / Functional Requirements

| 编号 / ID | 需求 / Requirement | 说明 / Description |
|---|---|---|
| FR-1 | 完整斗兽棋规则 | 8 级战力、鼠吃象/象不吃鼠/同类互吃、河道（仅鼠下水、水陆不互咬）、狮虎跳河、陷阱降战力、禁进自家兽穴、三种胜负判定 |
| FR-2 | 双人热座与人机对战 | 可选 `TWO PLAYERS` / `VS COMPUTER`；人机模式玩家执红、电脑执蓝，AI 用 Alpha-Beta 搜索（深度 4）走子并决策技能 |
| FR-3 | 图形界面与菜单 | 四页菜单（标题/规则/模式/暂停）、棋盘高亮合法落点、状态面板、走子记录、胜利结算与彩带、圣诞皮肤、窗口最大化等比缩放 |
| FR-4 | 创新机制：技能 | 金钟罩（免被吃 2 回合）、神兵附体（战力 +2 共 2 回合）；按"方 × 技能"各 3 次独立计数；鼠标按钮 + 快捷键 `1`/`2` 触发 |
| FR-5 | 创新机制：风向跳河 | 每 2 回合随机刷新风向与受益方；非无风时仅受益方狮虎可顺风跳河；首回合无风 |
| FR-6 | 文件 I/O | 手动存档/读档（`save.txt`）、快照式悔棋（`undo_N.txt`）、棋谱（`moves.log`）、商店进度（`shop.txt`） |
| FR-7 | 悔棋 | 按栈回退到本局起点；人机模式连同电脑一步一起撤；放技能前也拍快照，撤销时回滚增益 |
| FR-8 | 商店与皮肤 | 按完成局数累计积分，满 3 局可 `REDEEM` 解锁圣诞皮肤，`SKIN`/`X` 装备或卸下，跨重启保留 |

### 3.2 非功能需求 / Non-functional Requirements

**中文**
- **多文件结构**：`.h` 声明与 `.cpp` 实现一一对应，编译单元清晰，满足课程硬门槛。
- **低耦合与封装**：三层单向依赖；View 只读 `const&`；Controller 只调 Model 公开接口；技能模块 `skill.h/.cpp` 独立，对 `piece`/`board` 零改动；仅必要时使用全局/非常量引用。
- **可维护与可扩展**：三套继承多态（棋子类族、buff 类族、出招者策略族）；新增增益 = 加一个 `buff` 派生类，新增对手 = 加一个 `moveprovider` 派生类；技能校验集中在一处。
- **健壮性**：读档先完整校验格式与坐标，损坏则静默忽略不崩溃；`assets/` 缺失时静默降级为纯色/静音；棋盘越界点击忽略。
- **可移植**：源码按 C++14 兼容编写，Windows（`build.bat` / MSVC + Raylib）与 CMake 均可构建；Mac 可链接本机 arm64 `libraylib.a` 编译运行。

**English**
- **Multi-file structure**: one-to-one `.h`/`.cpp` pairs and clear compilation units, meeting the Mandatory baseline.
- **Low coupling & encapsulation**: strict one-way dependency among three layers; View reads only `const&`; Controller calls only public Model interfaces; the `skill.h/.cpp` module is self-contained with zero changes to `piece`/`board`; globals and non-const references are used only when necessary.
- **Maintainability & extensibility**: three inheritance/polymorphism hierarchies (pieces, buffs, move providers); adding a buff or an opponent means adding one derived class; skill validation is centralized.
- **Robustness**: load validates the whole format and coordinates before applying (corrupt saves are silently ignored); missing `assets/` degrade to flat colours/silence; out-of-board clicks are ignored.
- **Portability**: C++14-compatible source; buildable on Windows (`build.bat` / MSVC + Raylib) and via CMake; runs on macOS against a local arm64 `libraylib.a`.

### 3.3 操作与输入约束 / Operation and Input Constraints

> 与 `UserManual.md` 第 7 节一致；这些约束由程序强制执行，属于正常行为而非 bug。
> Consistent with Section 7 of `UserManual.md`; these constraints are enforced by design, not bugs.

1. 只能选当前回合方的活兽；仅 `islegalmove()` 判为合法的格子生效；坐标范围 `x∈[0,6]`、`y∈[0,8]`。
   Only a living piece of the side to move can be selected; only `islegalmove()`-legal cells accept a move; coordinates `x` in `0..6`, `y` in `0..8`.
2. 不得进自家兽穴；仅鼠能入水，水陆之间不可互吃；狮虎跳河须跨连续水面且落对岸第一块陆地、水面有兽则不可跳。
   No entering own den; only Mouse enters water with no cross-terrain capture; Lion/Tiger jump must be clear and land on the opposite bank.
3. 技能仅技能模式可用、仅对当前方活兽施放；非当前回合方按钮置灰不响应；人机模式蓝方技能由 AI 操作；瞄准中点空格/敌兽取消且不消耗次数。
   Skills only in Skills mode on a living own piece; buttons of the side not to move are greyed out/inert; Blue's skills are AI-controlled in vs-AI mode; aiming cancels without consuming a use on empty/enemy click.
4. 棋局结束冻结棋盘；暂停页冻结棋盘与 AI 且忽略快捷键；`save.txt` 文件名固定、无手动路径输入，缺失或损坏时读档静默无效；快照栈空时悔棋无效。
   Board freezes when the game is over; Pause freezes board and AI and ignores hotkeys; `save.txt` has a fixed filename with no manual path and a missing/corrupt file makes Load a silent no-op; Undo with an empty stack is a no-op.

---

## 四、创新点与知识点映射 / 4. Innovations and Knowledge-Point Mapping

> 筛选原则：规则一句话讲清（便于答辩），且实现机制本身对应课程 Optional 加分知识点。
> Selection rule: rule explainable in one sentence (defense-friendly), with the implementation itself demonstrating a course Optional knowledge point.

| 创新点 / Innovation | 一句话规则 / One-sentence rule | 对应知识点 / Knowledge point | 落地文件 / Files |
|---|---|---|---|
| 增益多态类族（金钟罩 / 神兵附体） | 给己方一兽套盾免被吃或加战力 2 回合 | Inheritance + Polymorphism（抽象基类 `buff` + `shieldbuff`/`powerbuff` 派生，基类指针调用） | `skill.h/.cpp` |
| 风向·只管跳河 | 每回合随机风向，只有受益方顺风狮虎能跳河 | Arrays（方向向量数组表驱动）+ 低耦合模块化（独立 `windstate` 与 `skill` 模块） | `skill.h/.cpp`、`game.cpp` 钩子 |

**中文**
- 保底项已满足：`piece` 8 派生类（继承多态）+ `saveload` 文件 I/O + 多文件结构；Mandatory 满分无需额外堆砌。
- 另在系统内部使用模板/数组等通用结构（如 `std::array` 棋盘、`vector` 快照栈），但答辩仅重点展示上述两个创新点，避免规则过复杂。

**English**
- Baseline is met: 8 derived piece classes (inheritance/polymorphism) + `saveload` file I/O + multi-file structure; no need to pile on extras for full Mandatory credit.
- Generic structures (`std::array` board, `vector` snapshot stack) are used internally, but the defense highlights only the two innovations above to keep the rules simple.

---

## 五、软件结构与模块划分 / 5. Software Structure and Module Division

```
                main.cpp
                   |
             GameController  (Controller: 状态机 / 路由 / 走子管道 / 悔棋 / 商店)
             /           |            \
   humanpicker     aigreedy            |
   (moveprovider 抽象基类 + 继承多态)    |
             \           |            /
                    game  (Model: 规则引擎)
                   /     |      \
              board   saveload   skill（增益多态类族 + 风向）
               |
             piece（8 派生类继承多态）
                    \
                  renderer (View: 只读 const& 绘制 + 按钮命中)
```

**中文**
- **Model**：`piece`（数据与多态吃子）→ `board`（网格地形与棋子指针）→ `game`（走法、吃子、胜负、回合、技能转发）→ `saveload`（V2 存档，兼容 V1）→ `skill`（增益类族、风向、序列化，独立隔离）。
- **View**：`renderer` 只读展示，提供 `pixelToCell` / `hit*Button` 等纯几何接口，不判规则。
- **Controller**：`GameController` 是唯一连接点，`doTryMove` 是全项目唯一调用 `trymove` 处；`moveprovider` 把"人类输入"与"电脑搜索"统一为同一抽象，共用一条走子管道。
- **技术难点与方案**：① 技能隔离且不改 `piece`/`board` → 用 `friend class skill` + `map<const piece*, buff*>` 外部增益表；② 悔棋要连技能一起回滚 → 走子/施放前用 `saveload` 拍快照入栈；③ 存档兼容 → MAGIC 升 `JUNGLE_SAVE_V2` 并兼容读 `V1`；④ AI 与人类同构 → 抽象 `moveprovider`；⑤ 窗口缩放不错位 → 逻辑坐标与像素坐标换算。

**English**
- **Model**: `piece` (data + polymorphic capture) → `board` (grid & piece pointers) → `game` (moves, captures, victory, turn, skill forwarding) → `saveload` (V2 save, V1-compatible) → `skill` (buff family, wind, serialization, isolated).
- **View**: `renderer` is read-only, exposes pure-geometry helpers (`pixelToCell`, `hit*Button`), and never judges rules.
- **Controller**: `GameController` is the sole connector; `doTryMove` is the only place calling `trymove`; `moveprovider` unifies human input and AI search behind one abstraction and one move pipeline.
- **Technical difficulties & solutions**: (1) isolate skills without touching `piece`/`board` → `friend class skill` + external `map<const piece*, buff*>`; (2) undo must roll back skills → snapshot via `saveload` before each move/cast; (3) save compatibility → bump MAGIC to `JUNGLE_SAVE_V2` while reading `V1`; (4) unify human and AI → abstract `moveprovider`; (5) resize without misalignment → logical-to-pixel coordinate conversion.

---

## 六、交付物与运行环境 / 6. Deliverables and Runtime Environment

| 交付物 / Deliverable | 说明 / Description |
|---|---|
| `ProjectProposal_RequirementsAnalysis.md` | 本报告 / This report |
| `DesignSpecification.md`（团队合并） | 类图、数据成员与函数成员说明 / Class diagram, data & function member descriptions |
| `UserManual.md` | 中英双语操作说明与第 7 节输入限制 / Bilingual controls and Section 7 restrictions |
| 源码（带注释） | 9 个 `.cpp` + 对应 `.h` + `assets/` / 9 `.cpp` + matching `.h` + `assets/` |
| `TestCases.md` | 测试用例与结果（附截图）/ Test cases and results (with screenshots) |
| `SummaryReport.md` | 项目经验、难点、收获与 AI 使用说明 / Experience, challenges, achievements and AI usage |

- **运行环境 / Environment**：C++14/17；Raylib（`RENDERER_USE_RAYLIB`）；Windows `build.bat` 或 CMake ≥ 3.20；`assets/` 须与可执行文件在同一工作目录。
- **仓库 / Repository**：`https://github.com/xmsyzzx/jungle-chess-view`（`main`）。

---

## 七、进度安排 / 7. Schedule

| 日期 / Date | 里程碑 / Milestone |
|---|---|
| Dec 10 | 提交选题与分组信息（腾讯文档） / Submit topic and group info |
| Day 1 | 定死 Model 公开接口，三人并行开工 / Freeze Model interfaces, start parallel work |
| Dec 24 | 期末考试；完成三层核心与联调 / Final exam; core three layers and integration |
| Dec 27–29 | 定稿两个创新点、技能模块隔离、UI/AI 升级、文档与合并推送 / Finalize innovations, isolate skill module, UI/AI upgrades, docs & merge |
| Dec 29 | 提交完整项目与全部文档 / Submit complete project and all documents |
| Dec 31 | Final Demo（三人分别参与） / Final Demo (all three members participate) |
