// ============================================================
// main.cpp —— 程序入口（成员 C）
// 创建 game、renderer、GameController 三个对象，调用 controller.run()
// 需要 B 交出 renderer.h 后才能编译（A 的头文件已就位）
// ============================================================
#include "game.h"           // A：class game
#include "renderer.h"       // B：class renderer（文件名/类名以 B 实际交付为准）
#include "GameController.h" // C：class GameController

#include <cstdlib>   // std::srand / std::rand
#include <ctime>     // std::time

int main() {
    // 随机数种子：技能模块的风向刷新与 AI 的等价着法挑选都用 std::rand()，
    // 不播种的话 C 标准保证每次运行的序列完全相同（风向会变成固定套路）。
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    game g;          // Model：数据 + 规则引擎（构造时 A 负责摆好初始棋盘）
    renderer view;   // View：只读数据、只画界面
    GameController controller(g, view);  // 桥梁：引用持有两者

    controller.run();   // 主循环：输入 → 更新 → 渲染
    return 0;
}
