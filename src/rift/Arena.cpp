#include "Arena.h"
#include <QRandomGenerator>
using namespace rift;
Arena::Arena(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    ground = QImage(":/MapWar/assets/eclipse/rift.png")
                 .scaled(1200, 540, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    ground = ground.copy(0, (ground.height() - 540) / 2, 1200, 540).convertToFormat(QImage::Format_RGB32);
    setOpaquePainting(true);
    setAntialiasing(true);
}
void Arena::begin(int path, int mode, uint seed)
{
    g.start(seed ? seed : QRandomGenerator::global()->bounded(100000u, 1000000u),
            Path(std::clamp(path, 0, 2)), mode);
    lastEffect = 0;
    hitSound = 0;
    resetInput();
    emit sound("start");
    emit changed();
    update();
}
void Arena::resetInput()
{
    keys = {};
    remainder = 0;
    hudAge = 0;
}
void Arena::press(int index)
{
    if (index == 0)
        keys.dash = true;
    if (index == 1)
        keys.skill = true;
    if (index == 2)
        keys.ult = true;
}
void Arena::frame(double seconds, int x, int y)
{
    keys.move = {double(x), double(y)};
    advance(std::clamp(seconds, 0., .10), keys);
}
void Arena::advance(double seconds, Input input)
{
    if (g.phase != Phase::Fight)
        return;
    bool ready = g.energy >= 100;
    remainder += seconds;
    hudAge += seconds;
    hitSound -= seconds;
    while (remainder + 1e-10 >= Tick && g.phase == Phase::Fight)
    {
        g.step(input);
        input.dash = input.skill = input.ult = false;
        keys = {};
        remainder -= Tick;
    }
    for (auto &f : g.effects)
        if (f.id > lastEffect)
        {
            lastEffect = f.id;
            switch (f.kind)
            {
            case Impact::Dash:
                emit sound("dash");
                break;
            case Impact::Parry:
                emit sound("parry");
                break;
            case Impact::Death:
                if (hitSound <= 0)
                {
                    emit sound("hit");
                    hitSound = .095;
                }
                break;
            case Impact::Hurt:
                emit sound("hurt");
                break;
            case Impact::Rank:
                emit sound("level");
                break;
            case Impact::Capture:
                emit sound("chain");
                break;
            case Impact::Shatter:
                emit sound("break");
                break;
            case Impact::Streak:
                emit sound(f.number >= 25 ? "streak" : "chain");
                break;
            case Impact::Finish:
                emit sound("finish");
                break;
            case Impact::Strike:
                if (!f.number)
                    emit sound("cut");
                break;
            case Impact::Burst:
                emit sound("moon");
                break;
            case Impact::Enrage:
                emit sound("boss");
                break;
            case Impact::Cleave:
                emit sound(g.path == Path::Wisp ? "spirit" : "sweep");
                break;
            case Impact::Bolt:
                if (!f.number)
                    emit sound("pierce");
                break;
            case Impact::Charge:
                emit sound("fuse");
                break;
            case Impact::Blast:
                if (f.size > 180)
                    emit sound("burst");
                break;
            case Impact::Pickup:
                emit sound("pickup");
                break;
            default:
                break;
            }
        }
    if (!ready && g.energy >= 100)
        emit sound("ready");
    if (g.phase != Phase::Fight)
        emit sound(g.phase == Phase::Fallen ? "death" : g.phase == Phase::Victory ? "win" : "choose");
    if (hudAge >= .032 || g.phase != Phase::Fight)
    {
        hudAge = 0;
        emit changed();
    }
    update();
}
void Arena::select(int i, bool wager)
{
    if (!g.take(i, wager))
        return;
    resetInput();
    emit sound(g.phase == Phase::Fight && g.bossRoom() ? "boss" : "choose");
    emit changed();
    update();
}
void Arena::redraw()
{
    if (g.redraw())
    {
        emit sound("parry");
        emit changed();
    }
}
QVariantMap Arena::hud() const
{
    auto b = g.boss();
    int path = int(g.path);
    QVariantList options;
    QStringList build;
    auto name = [path](Gift item) {
        if (item == Gift::Mastery)
            return QStringList{"双月回斩", "五星追魂", "六道狐焰"}[path];
        return QString::fromUtf8(giftInfo(item).name);
    };
    for (int i = 0; i < int(Gift::Count); ++i)
        if (int n = g.count(Gift(i)))
            build << name(Gift(i)) + (n > 1 ? QString(" ×%1").arg(n) : QString());
    if (g.phase == Phase::Reward)
        for (auto gift : g.choices)
        {
            auto info = giftInfo(gift);
            QString description = QString::fromUtf8(info.effect);
            if (gift == Gift::Mastery)
                description = QStringList{"每次斩击追加一道背向月弧，第三击前后双重命中",
                                          "每次齐射从三发变为五发，飞行途中自动追踪敌人",
                                          "环身狐火从三枚变为六枚，逐枚计算碰撞"}[path];
            options << QVariantMap{
                {"title", name(gift)}, {"body", description}, {"art", info.art}, {"stack", g.count(gift)}};
        }
    return {{"phase", int(g.phase)},
            {"room", g.room},
            {"title", QString::fromUtf8(g.current().title)},
            {"task", QString::fromUtf8(g.current().task)},
            {"goal", g.levelGoal()},
            {"done", g.progress},
            {"path", path},
            {"mode", g.difficulty},
            {"seed", g.seed},
            {"hp", g.hp},
            {"maxHp", g.maxHp},
            {"energy", g.energy},
            {"shields", g.shields},
            {"rank", g.rank},
            {"xp", g.xp},
            {"need", g.required()},
            {"power", int(g.power())},
            {"speed", int(g.rate() * 100)},
            {"time", int(g.stats.time)},
            {"elapsed", g.elapsed},
            {"kills", g.stats.kills},
            {"best", g.stats.best},
            {"combo", g.stats.chain},
            {"chainFill", g.chainTime / 2.1},
            {"score", g.stats.score},
            {"dashes", g.dashes},
            {"dashMax", g.dashMax()},
            {"dashFill", 1 - g.recharge / g.dashPeriod()},
            {"cd", g.skillCd},
            {"period", g.skillPeriod()},
            {"ult", g.overdrive},
            {"boss", g.bossRoom()},
            {"life", b ? b->hp / b->max : 0.},
            {"stagger", b ? b->stagger / 100 : 0.},
            {"broken", b ? b->broken : 0.},
            {"seal", g.captureRoom()},
            {"risk", g.risk},
            {"awaken", g.awaken},
            {"offers", options},
            {"left", g.remainingRewards},
            {"redraws", g.redraws},
            {"build", build.join("   ·   ")},
            {"perfect", g.stats.perfect},
            {"breaks", g.stats.breaks},
            {"taken", g.stats.taken},
            {"cleared", g.cleared}};
}
