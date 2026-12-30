// ============================================================
//  skill.cpp —— 创新点模块实现（对应 skill.h）
//  包含两块内容：
//    1. 增益多态类族：buff 抽象基类 + shieldbuff / powerbuff 派生类
//    2. 风向跳河：windstate 表驱动，只有受益方顺风的狮虎能跳河
//  隔离设计：本文件是技能逻辑的唯一所在地，原有 piece/board 零改动，
//  game 只留 friend 与少量单行钩子，saveload 追加一段序列化。
//  依赖：friend class skill 可直接读写 game 的 board_ / owned_ / currentside_。
// ============================================================
#include "skill.h"
#include "game.h"
#include <cstdlib>   // std::rand
#include <ostream>
#include <istream>
#include <sstream>
#include <string>
#include <vector>

// ---------- 增益多态类族 ----------
buff::~buff() {}

shieldbuff::shieldbuff(int turns) : turns_(turns) {}
buffkind shieldbuff::kind()      const { return BUFF_SHIELD; }
bool     shieldbuff::immune()    const { return true; }
int      shieldbuff::turnsleft() const { return turns_; }
void     shieldbuff::tick()            { if (turns_ > 0) --turns_; }

powerbuff::powerbuff(int bonus, int turns) : bonus_(bonus), turns_(turns) {}
buffkind powerbuff::kind()       const { return BUFF_POWER; }
int      powerbuff::powerbonus() const { return bonus_; }
int      powerbuff::turnsleft()  const { return turns_; }
void     powerbuff::tick()             { if (turns_ > 0) --turns_; }

namespace {
    const int USES_PER_SKILL = 3;   // 每方每种技能每局各 3 次（红/蓝、SHIELD/POWER 独立）
    const int BUFF_TURNS     = 2;   // 增益持续回合
    const int WIND_TURNS     = 2;   // 每阵风持续回合
    const int POWER_BONUS    = 2;   // 神兵附体战力加成

    // 方向向量表（表驱动，对应 NORTH / SOUTH / WEST / EAST）
    // WIND_CALM 不占表项，所以索引 = dir_ - 1
    const int DX[4] = { 0, 0, -1, 1 };
    const int DY[4] = { -1, 1, 0, 0 };

    int sgn(int v) { return (v > 0) ? 1 : ((v < 0) ? -1 : 0); }
}

// ---------- 构造 / 重开 ----------
skill::skill(game& g) : g_(g) {
    reset();
}

skill::~skill() {
    clearbuffs();
}

void skill::clearbuffs() {
    for (std::map<const piece*, buff*>::iterator it = buffs_.begin(); it != buffs_.end(); ++it)
        delete it->second;
    buffs_.clear();
}

void skill::reset() {
    clearbuffs();
    for (int s = RED; s <= BLUE; ++s)
        for (int id = SKILL_SHIELD; id <= SKILL_POWER; ++id)
            usesleft_[s][id] = USES_PER_SKILL;
    wind_.dir_       = WIND_CALM;    // 首回合无风，回归标准规则
    wind_.favor_     = WS_BOTH;
    wind_.turnsleft_ = 0;
}

// ---------- 随机刷新风向 ----------
void skill::refreshwind() {
    wind_.dir_       = (winddir)(std::rand() % 5);   // 0~4，含 CALM
    wind_.favor_     = (windside)(std::rand() % 3);  // BOTH / RED / BLUE
    wind_.turnsleft_ = WIND_TURNS;
}

// ---------- 换边时调：递减增益、刷新风 ----------
void skill::onturn() {
    for (std::map<const piece*, buff*>::iterator it = buffs_.begin(); it != buffs_.end(); ) {
        it->second->tick();
        if (it->second->turnsleft() <= 0) {
            delete it->second;
            buffs_.erase(it++);
        } else {
            ++it;
        }
    }
    if (wind_.turnsleft_ > 0) --wind_.turnsleft_;
    if (wind_.turnsleft_ <= 0) refreshwind();
}

// ---------- 放技能入口 ----------
// 只允许对"当前方存活的兽"施放，且同一兽不重复挂同类增益
bool skill::useskill(side s, int id, int x, int y) {
    if (s != g_.currentside_ || g_.state_ != RUNNING) return false;
    if (s != RED && s != BLUE) return false;
    if (id != SKILL_SHIELD && id != SKILL_POWER) return false;
    if (usesleft_[s][id] <= 0) return false;

    const piece* p = g_.board_.pieceat(x, y);
    if (p == nullptr || !p->isalive() || p->getside() != s) return false;

    buffkind want = (id == SKILL_SHIELD) ? BUFF_SHIELD : BUFF_POWER;
    for (std::map<const piece*, buff*>::iterator it = buffs_.begin(); it != buffs_.end(); ++it)
        if (it->first == p && it->second->kind() == want) return false;

    // 一只兽在 buffs_ 中只占一个槽位：先释放旧增益再挂新的，
    // 否则「先 POWER 后 SHIELD」会覆盖指针而不 delete（内存泄漏）。
    std::map<const piece*, buff*>::iterator old = buffs_.find(p);
    if (old != buffs_.end()) {
        delete old->second;
        buffs_.erase(old);
    }

    if (id == SKILL_SHIELD) buffs_[p] = new shieldbuff(BUFF_TURNS);
    else                    buffs_[p] = new powerbuff(POWER_BONUS, BUFF_TURNS);

    --usesleft_[s][id];
    return true;
}

// ---------- 供 game 钩子调用的只读判定 ----------
bool skill::immune(const piece& p) const {
    std::map<const piece*, buff*>::const_iterator it = buffs_.find(&p);
    return it != buffs_.end() && it->second->immune();
}

int skill::bonus(const piece& p) const {
    std::map<const piece*, buff*>::const_iterator it = buffs_.find(&p);
    return (it != buffs_.end()) ? it->second->powerbonus() : 0;
}

// 带加成的战力比较：保留鼠吃象 / 象不吃鼠的绝对克制，其余按有效战力
bool skill::effectivebeat(const piece& att, const piece& def) const {
    int ar = (int)att.getrank() + bonus(att);
    int dr = (int)def.getrank() + bonus(def);
    if (att.getrank() == MOUSE)    return def.getrank() == ELEPHANT || ar >= dr;
    if (att.getrank() == ELEPHANT) return def.getrank() != MOUSE && ar >= dr;
    return ar >= dr;
}

// 跳河风向判定：无风放行；否则必须受益方 + 方向一致
bool skill::allowjump(const piece& p, int dx, int dy) const {
    if (wind_.dir_ == WIND_CALM) return true;
    if (wind_.favor_ != WS_BOTH) {
        windside ps = (p.getside() == RED) ? WS_RED : WS_BLUE;
        if (wind_.favor_ != ps) return false;
    }
    int idx = (int)wind_.dir_ - 1;
    return sgn(dx) == DX[idx] && sgn(dy) == DY[idx];
}

const windstate& skill::getwind() const { return wind_; }
int skill::usesleft(side s, int id) const {
    if (s != RED && s != BLUE) return 0;
    if (id != SKILL_SHIELD && id != SKILL_POWER) return 0;
    return usesleft_[s][id];
}
int skill::usesleft(side s) const {
    if (s != RED && s != BLUE) return 0;
    return usesleft_[s][SKILL_SHIELD] + usesleft_[s][SKILL_POWER];
}

// ---------- 序列化（供 saveload V2 追加段）----------
// 格式：风 dir favor turnsleft / 次数 R_SHIELD R_POWER B_SHIELD B_POWER /
//       buff 数量 / 每条 side rank kind bonus turns
void skill::serialize(std::ostream& f) const {
    f << (int)wind_.dir_ << " " << (int)wind_.favor_ << " " << wind_.turnsleft_ << "\n";
    f << usesleft_[RED][SKILL_SHIELD] << " " << usesleft_[RED][SKILL_POWER] << " "
      << usesleft_[BLUE][SKILL_SHIELD] << " " << usesleft_[BLUE][SKILL_POWER] << "\n";
    f << buffs_.size() << "\n";
    for (std::map<const piece*, buff*>::const_iterator it = buffs_.begin(); it != buffs_.end(); ++it) {
        const piece* p = it->first;
        const buff* b = it->second;
        f << (int)p->getside() << " " << (int)p->getrank() << " "
          << (int)b->kind() << " " << b->powerbonus() << " " << b->turnsleft() << "\n";
    }
}

bool skill::deserialize(std::istream& f, const game& g) {
    int d, fa, tl, cnt;
    if (!(f >> d >> fa >> tl) || d < 0 || d > 4 || fa < 0 || fa > 2) return false;

    // 次数行：新格式 4 个整数（R_S R_P B_S B_P）；兼容旧档的 2 个（R 总 / B 总）
    int first = -1;
    if (!(f >> first) || first < 0 || first > USES_PER_SKILL) return false;
    std::string rest;
    std::getline(f, rest);
    std::istringstream ls(rest);
    std::vector<int> nums;
    for (int v; ls >> v; ) nums.push_back(v);
    int rs, rp, bs, bp;
    if (nums.size() == 3) {                 // 新格式：first + 其余 3 个
        rs = first; rp = nums[0]; bs = nums[1]; bp = nums[2];
    } else if (nums.size() == 1) {          // 旧格式：双方共用池 → 每种技能各自同样次数
        rs = rp = first; bs = bp = nums[0];
    } else return false;
    if (rp < 0 || rp > USES_PER_SKILL || bs < 0 || bs > USES_PER_SKILL ||
        bp < 0 || bp > USES_PER_SKILL) return false;
    if (!(f >> cnt) || cnt < 0) return false;

    // 先全部读入并校验，再改动状态（只读一遍流）
    struct rec { int s, r, k, bo, t; };
    std::vector<rec> rows;
    for (int i = 0; i < cnt; ++i) {
        rec x;
        if (!(f >> x.s >> x.r >> x.k >> x.bo >> x.t)) return false;
        if (x.s < 0 || x.s > 1 || x.r < 0 || x.r > 7 ||
            (x.k != BUFF_SHIELD && x.k != BUFF_POWER)) return false;
        if (x.t <= 0 || x.t > 99) return false;         // 持续回合也要限幅
        // 战力加成也要限幅：否则损坏的存档能写入任意大的加成
        if (x.bo < 0 || x.bo > POWER_BONUS) return false;
        // 同一只兽最多一条 buff 记录：否则后面一条会覆盖前面一条的指针
        for (size_t j = 0; j < rows.size(); ++j)
            if (rows[j].s == x.s && rows[j].r == x.r) return false;
        rows.push_back(x);
    }

    clearbuffs();
    wind_.dir_ = (winddir)d;
    wind_.favor_ = (windside)fa;
    wind_.turnsleft_ = tl;
    usesleft_[RED][SKILL_SHIELD]  = rs;
    usesleft_[RED][SKILL_POWER]   = rp;
    usesleft_[BLUE][SKILL_SHIELD] = bs;
    usesleft_[BLUE][SKILL_POWER]  = bp;

    for (size_t i = 0; i < rows.size(); ++i) {
        const rec& x = rows[i];
        for (size_t j = 0; j < g.owned_.size(); ++j) {
            const piece* p = g.owned_[j];
            if (p->getside() == (side)x.s && p->getrank() == (rank)x.r) {
                if (x.k == BUFF_SHIELD) buffs_[p] = new shieldbuff(x.t);
                else                    buffs_[p] = new powerbuff(x.bo, x.t);
                break;
            }
        }
    }
    return true;
}
