# 斗兽棋 C++ 项目 —— 总结报告 / Summary Report

> 课程：C++ Programming Final Project｜对应提交项：Summary Report（必交，不计分；缺失或不合理扣 1–5 分）
> Course: C++ Programming Final Project | Deliverable: Summary Report (mandatory, no score; 1–5 point deduction if missing or unreasonable)
> 另含课程第 7 条 AI Usage Description（过度依赖且无修改/优化扣 1–15 分）。
> Also covers Grading Item 7 (AI Usage Description; 1–15 point deduction for over-reliance without modification or optimization).

> 版本：v1（2026-12-30，中英双语，中文在前）
> Version 1 (2026-12-30, bilingual, Chinese first)

---

## 一、项目回顾 / 1. Project Overview

**中文**
三人小组（成员 A Model、成员 B View、成员 C Controller）在约三周内从零完成了一个基于 Raylib 的图形化斗兽棋对弈程序，支持双人热座与人机对战、完整斗兽棋规则、两个原创创新机制（增益多态技能 + 风向跳河）、四页菜单、Alpha-Beta AI、存档/读档/悔棋/棋谱与圣诞皮肤商店。全部源码按 MVC 分层、多文件结构、带注释，托管于 GitHub `main` 分支，三人协同推进并各自参与最终 Demo。

**English**
A three-member team (A: Model, B: View, C: Controller) built from scratch, in about three weeks, a Raylib-based graphical Jungle Chess game supporting local two-player and human-vs-computer play, full Jungle Chess rules, two original innovations (polymorphic buff skills + wind-controlled river jump), a four-page menu, Alpha-Beta AI, save/load/undo/move-log, and a Christmas skin shop. All source is MVC-layered, multi-file, commented, and hosted on GitHub `main`, developed collaboratively with all three members taking part in the final Demo.

---

## 二、成果与收获 / 2. Achievements and Takeaways

**中文**
- **功能成果**：完整规则引擎（8 级战力、鼠吃象/象不吃鼠、河道与狮虎跳河、陷阱、兽穴胜负）；技能模式下金钟罩/神兵附体各 3 次、风向跳河；双人/人机、四页菜单、窗口等比缩放、商店与皮肤、存读档/悔棋/棋谱全部跑通。
- **设计成果**：三套继承多态体系（8 个动物类、buff 类族、出招者策略族）；单向数据流与唯一走子管道；技能模块 `skill.h/.cpp` 独立隔离，对 `piece`/`board` 零改动；V2 存档兼容 V1。
- **课程知识点落地**：Mandatory（类、文件 I/O、`.h`/`.cpp` 多文件）全部满足；Optional 覆盖 Inheritance / Polymorphism / Arrays，并以低耦合模块划分与封装支撑。
- **个人收获**：
  - 成员 A：掌握了抽象基类 + 虚函数实现吃子多态、用外部表隔离横切功能以控制耦合、以及"接口先定死"对多人协作的意义；
  - 成员 B：掌握了只读渲染、逻辑/像素坐标换算以保证窗口缩放不错位、以及 UI 状态与业务状态分离；
  - 成员 C：掌握了屏幕状态机、把人类与 AI 统一为同一抽象的策略模式、快照式悔棋与 Alpha-Beta 搜索。
- **协作收获**：学会用 Git 分支/合并与接口约定并行开发，遇到队友覆盖时以最新远端为基底逐文件比对、只恢复自己负责的部分、不覆盖他人改动。

**English**
- **Functional outcomes**: complete rules engine (8 ranks, Mouse-eats-Elephant / Elephant-cannot-eat-Mouse, river and Lion/Tiger jumps, traps, den victory); Shield/Power skills (3 uses each) and wind-controlled jumps in Skills mode; two-player/AI, four-page menu, proportional window scaling, shop & skin, save/load/undo/move-log all working.
- **Design outcomes**: three inheritance/polymorphism hierarchies (8 animal classes, buff family, move-provider family); unidirectional data flow and a single move pipeline; isolated `skill.h/.cpp` with zero changes to `piece`/`board`; V2 save compatible with V1.
- **Course knowledge points**: Mandatory (classes, file I/O, `.h`/`.cpp` structure) fully met; Optional covers Inheritance / Polymorphism / Arrays, backed by low-coupling modular division and encapsulation.
- **Personal takeaways**:
  - Member A: abstract base + virtual functions for polymorphic capture, isolating cross-cutting features via an external table to control coupling, and why freezing interfaces early matters for teamwork;
  - Member B: read-only rendering, logical-to-pixel conversion for resize correctness, and separating UI state from business state;
  - Member C: screen state machines, the strategy pattern unifying human and AI, snapshot-based undo, and Alpha-Beta search.
- **Collaboration takeaways**: parallel development via Git and interface contracts; on conflicting pushes, compare file-by-file against the latest remote, restore only one's own files, and never overwrite teammates' work.

---

## 三、遇到的难点与解决办法 / 3. Challenges and Solutions

| 难点 / Challenge | 解决办法 / Solution |
|---|---|
| 技能要影响走子、吃子、存档，又不想大改已有代码 | 新增独立 `skill.h/.cpp`，`game` 持 `unique_ptr<skill>` 并 `friend class skill`，增益以 `map<const piece*, buff*>` 外挂，`piece`/`board` 零改动，仅留约 6 处单行钩子 |
| 答辩规则不能太复杂，还要绑定课程知识点 | 从 35 个创意中筛出 2 个：增益多态类族（继承多态）+ 风向跳河（数组表驱动 + 低耦合），每条规则一句话讲清 |
| 悔棋要连同技能增益一起回滚 | 每次走子/放技能前用 `saveload::save` 拍快照入 `undostack_`，撤销时整体 `load` 恢复 |
| 存档升级后旧档作废 | MAGIC 升 `JUNGLE_SAVE_V2`，追加技能/风向段，读档分支同时兼容 `V1` |
| 人类点击与 AI 搜索不同构 | 抽象 `moveprovider` 基类，`humanpicker`/`aigreedy` 两派生类共用 `doTryMove` 走子管道 |
| 队友把正式版 4 个 Model cpp 覆盖成临时实现 | 以队友最新提交为基底，恢复正式版 4 cpp 与技能模块，完整保留队友 Controller/View/moveprovider，构建脚本只追加 `skill.cpp` 一行 |
| 读档反序列化两遍读流导致失败 | 改为先读入临时容器校验、再统一应用，避免流读到末尾 |
| Mac 本地无 Homebrew raylib，构建脚本写死 Windows 路径 | 找到本机现成 arm64 `libraylib.a`，在 `/tmp` 独立目录复制源码编译并补 Metal/QuartzCore 框架，仓库一个字不动 |

---

## 四、AI 使用说明 / 4. AI Usage Description

> 对应课程第 5 条与第 7 条：写明 AI 完成了哪些任务、如何迭代改进、遇到并解决了什么问题，以及自身理解程度；不能只贴 AI 输出，须体现人工修改与优化。
> Covers Grading Items 5 & 7: state what AI did, iterative improvements, problems solved, and our own level of understanding; not raw AI output — human modification and optimization must be evident.

### 4.1 AI 完成的任务 / Tasks Completed with AI

**中文**
- **需求与规划阶段**：辅助解读评分 PDF（提取 Mandatory/Optional 知识点与各项分值）、整理 MVC 三人分工、生成文件级/类级/函数级开工清单与头文件清单，帮助 Team 在 Day 1 快速统一接口。
- **实现阶段**：示范 `piece.h` 写法、编写 Model 四个 cpp 及规则逻辑初稿、协助定位编译错误与运行期 bug（下标、内存泄漏、跳河、陷阱、读档）、编写 `skill.h/.cpp` 技能与风向模块骨架。
- **调试与验证阶段**：编写独立测试程序覆盖普通走子、吃子特例、跳河、存档/读档、悔棋等分支，协助分析测试失败根因（如反序列化两遍读流）。
- **集成与文档阶段**：协助逐文件比对队友提交并制定合并策略；编写与更新中英双语 User Manual、立项与需求分析报告、本总结报告。

**English**
- **Planning**: helped extract Mandatory/Optional knowledge points and grading weights from the PDF, drafted the MVC three-way division and file/class/function-level kickoff checklists, enabling the team to align interfaces on Day 1.
- **Implementation**: demonstrated `piece.h` conventions, drafted the four Model `.cpp` files and rule logic, helped locate compile errors and runtime bugs (indices, memory leaks, river jumps, traps, load), and scaffolded `skill.h/.cpp`.
- **Testing**: wrote standalone tests covering normal moves, capture exceptions, jumps, save/load, and undo, and helped diagnose failures (e.g. the dual-pass deserialization bug).
- **Integration & docs**: helped compare teammate commits file-by-file and plan merges; authored and updated the bilingual User Manual, this Proposal/Requirements report, and the Summary Report.

### 4.2 人工修改、优化与决策 / Human Modification, Optimization and Decisions

**中文**
- **命名规范**：AI 初稿曾使用驼峰/首字母大写，成员 A 明确要求改为"类名/函数名全小写连写、成员变量尾下划线、枚举全大写、文件名全小写"，随后全量重写并同步三份开工清单，非简单照搬。
- **接口取舍**：面对队友接口（2 参 `istrap/isden`、`owned_`、`restart()`、存档 MAGIC 格式），选择"Model 迁就队友、保留队友接口与存档格式，移植正式版规则逻辑"，而非直接套用 AI 生成的独立版本。
- **创新点收敛**：AI 一次性给出 35 个技能设想，团队按"一句话讲清 + 绑定 Optional 知识点"自行筛选，砍掉抽卡与多数主动技，最终只保留 2 个，并决定把风向只作用于跳河（36c 最简版）。
- **架构拍板**：采用 `friend class skill` + 外部 buff 表实现隔离，是在权衡"零改动"与"封装松紧"后由团队确认；技能次数由"每方 3 次"结合实际 UI 与代码修正为"每方每种技能各 3 次"。
- **合并与边界**：严格按"改 Model 不动队友 Controller/View/构建脚本、先查改动再覆盖"执行，AI 给出的"一键全量推送"建议被拒绝，改为逐文件比对 + rebase。
- **文档校对**：User Manual 随队友三次 UI 更新（按钮、AI 深度、技能次数）逐版人工核对代码后修订，未沿用已过时的旧描述。

**English**
- **Naming convention**: AI's first draft used CamelCase; member A required all-lowercase identifiers, trailing-`_` members, UPPERCASE enums, and lowercase filenames. Everything was rewritten and all three kickoff checklists synced — not copied verbatim.
- **Interface decisions**: when facing teammates' interfaces (2-arg `istrap/isden`, `owned_`, `restart()`, save MAGIC), the team chose to adapt Model to teammates' interfaces and save format while porting the formal rule logic, instead of dropping in AI's standalone version.
- **Innovation convergence**: AI proposed 35 skills at once; the team filtered by "one-sentence rule + Optional knowledge point", dropped card-drawing and most actives, and kept only 2, restricting wind to river jumps (the simplest 36c variant).
- **Architecture sign-off**: `friend class skill` + external buff table was confirmed after weighing "zero changes" against encapsulation; skill uses were corrected from "3 per side" to "3 per side per skill" to match code and UI.
- **Merge boundaries**: the rule "never touch teammates' Controller/View/build scripts; check diffs before overwriting" was strictly enforced; AI's suggestion to force-push was rejected in favour of file-by-file comparison and rebase.
- **Doc verification**: the User Manual was manually re-checked against code across three UI updates (buttons, AI depth, skill uses) rather than reusing stale descriptions.

### 4.3 遇到的问题与解决 / Problems Encountered and Solved

**中文**
- `rank` 与 `std::rank` 命名冲突 → 加 `::rank` 限定；`istrap/isden` 2 参/3 参接口冲突 → 统一为队友 2 参版。
- `deserialize` 分两遍读流导致校验后读不到数据 → 改为先校验临时容器、再统一应用。
- 跳河循环起点/方向/空指针/落水格、全局下标、内存泄漏等一批规则与内存 bug → 逐一修正并用测试覆盖。
- Git 推送遇 HTTP2 framing 错误与无 HTTPS 凭据 → 改用本机 `~/.ssh/id_ed25519` 走 SSH，并将 `origin` 切为 SSH；偶发 `.git` 陈旧锁 → 清理后重试。
- 队友覆盖正式版 4 cpp → 以队友最新提交为基底恢复正式版并完整保留队友其余改动。

**English**
- `rank` collided with `std::rank` → qualified as `::rank`; 2-arg vs 3-arg `istrap/isden` conflict → unified to teammates' 2-arg version.
- `deserialize` read the stream twice so validation consumed the data → switched to validating a temporary container before applying.
- A batch of rule/memory bugs (jump loop start/direction/null pointer/water landing, out-of-range indices, leaks) → fixed one by one and covered by tests.
- Git push hit HTTP2 framing errors and no HTTPS credentials → switched to SSH via `~/.ssh/id_ed25519` and changed `origin` to SSH; stale `.git` locks → cleared and retried.
- Teammates overwrote the formal 4 `.cpp` files → restored them on top of teammates' latest commit while preserving all other teammate changes.

### 4.4 自身理解程度 / Our Level of Understanding

**中文**
团队成员能够独立解释并修改核心实现：吃子多态与陷阱降战力的判定顺序、跳河的水面阻断与落点合法性、增益类族如何经 `caneat` 参与战力计算、快照式悔棋与 V1/V2 存档兼容、Alpha-Beta 搜索与技能收益评估、以及三层单向数据流与唯一走子管道。对 AI 产出的代码均经人工审阅、按统一命名与队友接口重写后再合并，并针对评分项（低耦合、封装、继承多态、代码风格）主动做了重构与说明，避免未经验证直接采用。

**English**
Team members can independently explain and modify the core implementation: the order of polymorphic capture and trap strength reduction, water blocking and landing legality in river jumps, how the buff family affects strength via `caneat`, snapshot undo and V1/V2 save compatibility, Alpha-Beta search with skill-value evaluation, and the three-layer unidirectional data flow with a single move pipeline. All AI-generated code was reviewed, rewritten to our naming convention and teammates' interfaces, and merged only after verification; we proactively refactored and documented against the grading criteria (low coupling, encapsulation, inheritance/polymorphism, code style) rather than adopting output blindly.

---

## 五、已知局限与改进方向 / 5. Known Limitations and Future Improvements

**中文**
- `GameController.cpp` 与 `Renderer.cpp` 偏长，可进一步拆分菜单/商店/技能 UI 为独立模块以降低单文件规模。
- AI 搜索内部为求值重复了部分简化规则（根节点仍严格调用 Model 的 `islegalmove`），后续可让 AI 完全复用 Model 查询以消除重复逻辑。
- 评估函数权重（子力/推进/兽穴距离/陷阱/威胁）可继续用对局数据调优。
- 音效默认构建未启用（`RENDERER_AUDIO_ON` 需手动定义），可在构建脚本中统一开启。

**English**
- `GameController.cpp` and `Renderer.cpp` are fairly long; menu/shop/skill UI could be split into separate modules to reduce file size.
- The AI search duplicates some simplified rules for evaluation (the root node still strictly calls Model's `islegalmove`); future work can have the AI reuse Model queries entirely.
- Evaluation weights (material/advance/den distance/trap/threat) can be tuned with more play data.
- Audio is off in the default build (`RENDERER_AUDIO_ON` must be defined manually); build scripts could enable it consistently.

---

## 六、总结 / 6. Conclusion

**中文**
本项目在三人分工协作下交付了一个功能完整、结构清晰、可扩展的斗兽棋对弈程序，既满足课程 Mandatory 与多项 Optional 要求，又通过增益多态技能与风向跳河两个简洁创新点提升了可玩性与答辩表现力。过程中在接口约定、模块隔离、版本兼容、多人合并与 AI 辅助边界等方面积累了宝贵工程经验；AI 作为效率工具承担了初稿与调试辅助，但架构决策、接口对齐、命名规范、创新筛选与合并把关均由团队自主完成并反复验证。

**English**
Through three-member collaboration, this project delivered a feature-complete, well-structured, extensible Jungle Chess program that meets all Mandatory and several Optional requirements, with two concise innovations (polymorphic buff skills and wind-controlled jumps) enhancing playability and defense impact. Along the way the team gained practical engineering experience in interface contracts, module isolation, version compatibility, multi-person merges, and the boundaries of AI assistance. AI served as an efficiency tool for drafting and debugging, while architecture decisions, interface alignment, naming conventions, innovation selection, and merge review were all made and verified by the team itself.
