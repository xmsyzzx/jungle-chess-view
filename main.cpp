// ============================================================
// main.cpp —— 程序入口（成员 C）
// 创建 game、renderer、GameController 三个对象，调用 controller.run()
// 需要 B 交出 renderer.h 后才能编译（A 的头文件已就位）
// ============================================================
#include "game.h"           // A：class game
#include "renderer.h"       // B：class renderer（文件名/类名以 B 实际交付为准）
#include "GameController.h" // C：class GameController

int main() {
    game g;          // Model：数据 + 规则引擎（构造时 A 负责摆好初始棋盘）
    renderer view;   // View：只读数据、只画界面
    GameController controller(g, view);  // 桥梁：引用持有两者

    controller.run();   // 主循环：输入 → 更新 → 渲染
    return 0;
}
