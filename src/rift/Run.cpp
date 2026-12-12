#include "Run.h"
namespace rift
{
const Stage &stage(int room)
{
    static constexpr Stage route[] = {{"枫庭", "斩妖", 26, 1, .99, Role::Grunt},
                                      {"引魂渡", "点亮阵眼", 2, 1.12, 1.24, Role::Grunt},
                                      {"碎岳", "击败赤角", 1, 1.20, 3.7, Role::Ram},
                                      {"影门", "斩杀镇守", 3, 1.39, 1.16, Role::Grunt},
                                      {"百鬼潮", "斩妖", 64, 1.60, .91, Role::Grunt},
                                      {"织夜", "击败织星姬", 1, 1.77, 3.9, Role::Weaver},
                                      {"寂照台", "点亮阵眼", 3, 2.08, 1.14, Role::Grunt},
                                      {"烬海", "斩杀镇守", 5, 2.37, .95, Role::Grunt},
                                      {"终蚀", "击败吞月君", 1, 2.6, 3.55, Role::Emperor}};
    return route[std::clamp(room, 1, 9) - 1];
}
const GiftInfo &giftInfo(Gift gift)
{
    static constexpr GiftInfo items[] = {{"锋芒", "所有招式基础伤害提高 22%", 2, 3},
                                         {"疾风", "自动出招速度提高 22%", 2, 3},
                                         {"雷引", "每命中 5 次引雷，至多弹向另外 3 个敌人", 3, 1},
                                         {"碎星", "每消灭 3 个敌人，向四周发射 8 枚星芒", 7, 1},
                                         {"饮露", "击杀回复 3 点生命，间隔 5 秒", 4, 1},
                                         {"金蝉", "每关获得一层护盾，抵挡一次伤害", 5, 2},
                                         {"踏雪", "冲刺次数上限 +1，恢复时间缩短 0.2 秒", 8, 1},
                                         {"余烬", "攻击点燃目标，持续 2 秒，重复命中刷新", 1, 1},
                                         {"风眼", "聚怪技能冷却缩短 0.85 秒", 8, 2},
                                         {"再燃", "聚怪引爆后，原地追加一次 70% 伤害的爆发", 1, 1},
                                         {"燎原", "燃烧中的敌人阵亡时引爆附近目标", 1, 1},
                                         {"长虹", "扩大近战和狐火范围，星芒多穿透 2 个目标", 6, 2},
                                         {"沸血", "完美闪避蓄满月能，月蚀期间除外", 0, 1},
                                         {"霜印", "冲刺和聚怪会冻结普通敌人 1.2 秒", 3, 1},
                                         {"映月", "月蚀持续 +2 秒，开启时回复 10 点生命", 6, 1},
                                         {"长生", "生命上限 +25，立刻恢复 35 点生命", 4, 2},
                                         {"赤誓", "伤害提高 42%，但受到的伤害提高 25%", 0, 1},
                                         {"万象", "改变本流派的基础招式", 0, 1},
                                         {"逐影", "冲刺命中触发环击，对首领额外削减架势", 8, 1},
                                         {"破军", "破势持续时间 +1 秒，破势期间受到三倍伤害", 5, 1},
                                         {"天星", "月蚀期间每 0.35 秒向周围射出十二道星芒", 7, 1}};
    static_assert(std::size(items) == int(Gift::Count));
    return items[int(gift)];
}
void Run::start(unsigned worldSeed, Path style, int mode)
{
    *this = Run{};
    seed = worldSeed;
    random.seed(seed);
    path = style;
    difficulty = std::clamp(mode, 0, 2);
    maxHp = hp = difficulty == 0 ? 135 : 100;
    energy = 40;
    beginRoom();
}
double Run::power() const
{
    return (21 + 1.65 * (rank - 1)) * (1 + .22 * count(Gift::Power) + .42 * count(Gift::Blood));
}
double Run::rate() const
{
    return (1 + .22 * count(Gift::Haste) + .022 * (rank - 1)) * (overdrive > 0 ? 1.68 : 1);
}
double Run::reach() const
{
    return 142 + 27 * count(Gift::Reach);
}
const Enemy *Run::boss() const
{
    for (auto &e : enemies)
        if (e.boss() && e.hp > 0)
            return &e;
    return nullptr;
}
void Run::beginRoom()
{
    phase = Phase::Fight;
    elapsed = 0;
    progress = waves = roomKills = eliteCount = 0;
    enemies.clear();
    zones.clear();
    effects.clear();
    shots.clear();
    passed.clear();
    flames.clear();
    orbs.clear();
    blasts.clear();
    player = Center;
    look = {1, 0};
    velocity = {};
    hazardCd = 3.2;
    waveCd = .3;
    stormCd = room >= 7 ? 3.2 : 6;
    sealFill = 0;
    dashes = dashMax();
    shields = count(Gift::Ward);
    attackCd = skillCd = recharge = dashTime = overdrive = clearTimer = wellTime = echoTime = combo = 0;
    freeze = injury = impact = attackPose = stats.chain = chainTime = 0;
    invincible = .55;
    bufferedDash = bufferedSkill = bufferedUlt = false;
    if (bossRoom())
    {
        player = {350, 270};
        spawn(current().boss, {820, 270}, .85);
        waveCd = 3.8;
    }
    else
    {
        if (captureRoom())
            advanceSeal();
        for (int i = 0; i < 8 + room; i++)
        {
            double a = Tau * i / (8 + room);
            spawn(Role::Grunt, Center + polar(a) * (136 + roll() * 82), .18 + roll() * .28);
        }
        if (!huntRoom() && !captureRoom())
        {
            spawn(Role::Sentinel, {870, 270});
            ++eliteCount;
        }
    }
}
void Run::advanceSeal()
{
    double s = (room + progress + seed % 2) % 2 ? 1 : -1;
    seal = Center + V{s * (235 + roll() * 120), (roll() - .5) * 285};
    sealFill = 0;
}
void Run::endRoom()
{
    cleared = room;
    stats.score += room * 350 + hp * 6 + int(std::max(0., 60 - elapsed) * 14);
    if (room == 9)
    {
        phase = Phase::Victory;
        return;
    }
    phase = Phase::Reward;
    remainingRewards = risk ? 2 : 1;
    awaken = bossRoom();
    if (awaken)
        ++redraws;
    rollGifts(false);
}
void Run::rollGifts(bool replace)
{
    std::vector<Gift> pool;
    for (int i = 0; i < int(Gift::Count); i++)
    {
        Gift g = Gift(i);
        if ((g >= Gift::Mastery) != awaken || count(g) >= giftInfo(g).limit)
            continue;
        if (g == Gift::Scorch && !count(Gift::Burn))
            continue;
        pool.push_back(g);
    }
    std::shuffle(pool.begin(), pool.end(), random);
    if (replace)
        std::stable_partition(pool.begin(), pool.end(), [&](Gift g) {
            return std::find(choices.begin(), choices.end(), g) == choices.end();
        });
    if (awaken && !count(Gift::Mastery) && !replace)
    {
        auto it = std::find(pool.begin(), pool.end(), Gift::Mastery);
        std::iter_swap(it, pool.begin());
    }
    std::copy_n(pool.begin(), 3, choices.begin());
}
bool Run::redraw()
{
    if (phase != Phase::Reward || !redraws || awaken)
        return false;
    --redraws;
    rollGifts(true);
    return true;
}
bool Run::take(int index, bool wager)
{
    if (phase != Phase::Reward || index < 0 || index > 2)
        return false;
    const auto g = choices[index];
    ++upgrades[int(g)];
    if (g == Gift::Heart)
    {
        maxHp += 25;
        hp = std::min(maxHp, hp + 35);
    }
    if (--remainingRewards > 0)
    {
        awaken = false;
        rollGifts(false);
        return true;
    }
    risk = wager && room < 8;
    if (!risk)
        hp = std::min(maxHp, hp + (bossRoom() ? 25 : 10));
    ++room;
    beginRoom();
    return true;
}
void Run::gain(double amount)
{
    if (overdrive <= 0)
        energy = std::min(100., energy + amount);
}
void Run::award(int amount)
{
    xp += amount;
    while (xp >= required())
    {
        xp -= required();
        ++rank;
        gain(8);
        fx(Impact::Rank, player, {}, 1, .75, rank);
    }
}
void Run::fx(Impact kind, V a, V b, double size, double life, int number)
{
    effects.push_back({kind, a, b, size, life, life, number, ++eventId});
}
} // namespace rift
