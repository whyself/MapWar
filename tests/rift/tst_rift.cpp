#include <QtTest/QtTest>
#include "Pilot.h"
using namespace rift;
namespace
{
Enemy dummy(int id, V p, Role role = Role::Grunt)
{
    Enemy e;
    e.id = id;
    e.p = p;
    e.hp = e.max = 1000;
    e.cd = 20;
    e.role = role;
    return e;
}
Run blank(Path path = Path::Blade)
{
    Run g;
    g.start(137, path, 1);
    g.enemies.clear();
    g.invincible = 0;
    return g;
}
void playFor(Run &g, int frames)
{
    for (int i = 0; i < frames; ++i)
        g.step({});
}
void grant(Run &g, Gift item)
{
    g.upgrades[int(item)]++;
}
void finish(Run &g)
{
    g.progress = g.levelGoal();
    playFor(g, 150);
}
} // namespace
class RiftTests : public QObject
{
    Q_OBJECT
  private slots:
    void masteryBlade()
    {
        auto base = blank();
        base.enemies = {dummy(50, {690, 270}), dummy(51, {488, 270})};
        auto evolved = base;
        grant(evolved, Gift::Mastery);
        base.step({});
        evolved.step({});
        QVERIFY(base.enemies[0].hp < 1000);
        QCOMPARE(base.enemies[1].hp, 1000.);
        QVERIFY(evolved.enemies[1].hp < 1000);
        auto spin = blank();
        spin.combo = 2;
        spin.enemies = {dummy(50, {690, 270})};
        auto doubleSpin = spin;
        grant(doubleSpin, Gift::Mastery);
        spin.step({});
        doubleSpin.step({});
        QVERIFY(doubleSpin.stats.damage > spin.stats.damage * 1.5);
    }
    void masteryStars()
    {
        auto base = blank(Path::Stars);
        base.enemies = {dummy(50, {835, 270})};
        auto evolved = base;
        grant(evolved, Gift::Mastery);
        base.step({});
        evolved.step({});
        QCOMPARE(base.shots.size(), 3u);
        QCOMPARE(evolved.shots.size(), 5u);
        auto vy = std::abs(evolved.shots.front().vel.y);
        double straight = base.shots.front().vel.y;
        playFor(base, 5);
        playFor(evolved, 5);
        QCOMPARE(base.shots.front().vel.y, straight);
        QVERIFY(std::abs(evolved.shots.front().vel.y) < vy);
        playFor(base, 35);
        playFor(evolved, 35);
        QVERIFY(evolved.stats.damage > base.stats.damage);
    }
    void masteryWisp()
    {
        auto base = blank(Path::Wisp);
        base.enemies = {dummy(50, Center + polar(Pi / 3) * 102)};
        auto evolved = base;
        grant(evolved, Gift::Mastery);
        base.step({});
        evolved.step({});
        QCOMPARE(base.flames.size(), 3u);
        QCOMPARE(evolved.flames.size(), 6u);
        QVERIFY(evolved.stats.damage > base.stats.damage * 1.8);
    }
    void dodgeBreakCancelsRush()
    {
        auto g = blank();
        g.room = 3;
        auto b = dummy(888, {986, 270}, Role::Ram);
        b.stagger = 90;
        g.enemies = {b};
        grant(g, Gift::Flow);
        grant(g, Gift::Ruin);
        g.zones = {{Shape::Rush, b.p, Center, 80, 0, .005, .8, 21, b.id},
                   {Shape::Circle, Center, Center, 88, 0, .06, .8, 22, b.id}};
        auto late = g;
        late.step({});
        QCOMPARE(late.hp, 79);
        g.step({{1, 0}, {}, true});
        QVERIFY(g.boss());
        QCOMPARE(g.boss()->p.x, 986.);
        QVERIFY(g.boss()->broken > 2.5);
        QVERIFY(g.zones.empty());
        QCOMPARE(g.hp, 100);
        QCOMPARE(g.energy, 100.);
        QCOMPARE(g.stats.perfect, 1);
        g.step({{}, {}, false, false, true});
        playFor(g, 10);
        QVERIFY(g.overdrive > 0);
        QCOMPARE(g.energy, 0.);
    }
    void motionAndCooldowns()
    {
        auto g = blank();
        g.step({{1, 1}, {}, true});
        playFor(g, 25);
        QVERIFY(dist(g.player, Center) > 184);
        QVERIFY(std::abs((g.player - Center).x - (g.player - Center).y) < .01);
        QCOMPARE(g.dashes, 1);
        playFor(g, 310);
        QCOMPARE(g.dashes, 2);
        auto a = blank();
        a.enemies = {dummy(99, {811, 270})};
        grant(a, Gift::Frost);
        grant(a, Gift::Echo);
        grant(a, Gift::Storm);
        a.step({{}, {}, false, true});
        QVERIFY(a.skillCd < 4);
        QVERIFY(a.enemies[0].stun > 1);
        playFor(a, 55);
        QVERIFY(dist(a.enemies.front().p, a.player) < 40);
        playFor(a, 4);
        double first = a.stats.damage;
        QVERIFY(first > 60);
        playFor(a, 52);
        QVERIFY(a.stats.damage > first + 43);
    }
    void moonAndWards()
    {
        auto g = blank();
        g.energy = 100;
        g.hp = 44;
        grant(g, Gift::Pulse);
        grant(g, Gift::Starfall);
        g.shots.push_back({Center, {}, 8, 2, 20, 0, 1, true});
        g.step({{}, {}, false, false, true});
        QCOMPARE(g.hp, 54);
        QCOMPARE(g.overdrive, 6.);
        QCOMPARE(g.shots.size(), 12u);
        QVERIFY(std::none_of(g.shots.begin(), g.shots.end(), [](auto &s) { return s.hostile; }));
        auto w = blank();
        w.shields = 1;
        w.zones = {{Shape::Circle, Center, Center, 100, 0, .001, 1, 20, 0}};
        w.step({});
        QCOMPARE(w.shields, 0);
        QCOMPARE(w.hp, 100);
    }
    void chainReactions()
    {
        auto g = blank();
        g.hp = 70;
        grant(g, Gift::Burn);
        grant(g, Gift::Scorch);
        grant(g, Gift::Shards);
        grant(g, Gift::Leech);
        grant(g, Gift::Chain);
        for (int i = 0; i < 10; i++)
        {
            auto e = dummy(110 + i, Center + V{84., double(i)});
            e.hp = 15;
            g.enemies.push_back(e);
        }
        g.step({});
        QCOMPARE(g.hp, 73);
        QCOMPARE(g.stats.kills, 10);
        QCOMPARE(g.rank, 2);
        QCOMPARE(g.shots.size(), 24u);
        QVERIFY(g.power() > 21);
        QVERIFY(g.rate() > 1);
        for (auto kind : {Impact::Link, Impact::Blast, Impact::Streak})
            QVERIFY(std::any_of(g.effects.begin(), g.effects.end(), [&](auto &f) { return f.kind == kind; }));
    }
    void contractAndAwakening()
    {
        auto g = blank();
        g.hp = 50;
        finish(g);
        QCOMPARE(g.phase, Phase::Reward);
        QVERIFY(!g.take(-1));
        auto cards = g.choices;
        QVERIFY(g.redraw());
        for (auto item : g.choices)
            QVERIFY(std::find(cards.begin(), cards.end(), item) == cards.end());
        auto normal = g;
        QVERIFY(normal.take(0));
        QVERIFY(g.take(0, true));
        QCOMPARE(normal.hp - g.hp, 10);
        QVERIFY(g.risk);
        QVERIFY(g.enemies[0].hp > normal.enemies[0].hp * 1.21);
        finish(g);
        QCOMPARE(g.remainingRewards, 2);
        QVERIFY(g.take(1));
        QCOMPARE(g.phase, Phase::Reward);
        QVERIFY(g.take(2, true));
        QCOMPARE(g.room, 3);
        QVERIFY(g.boss());
        finish(g);
        QVERIFY(g.awaken);
        QVERIFY(!g.redraw());
        QCOMPARE(g.choices[0], Gift::Mastery);
        QVERIFY(g.take(0));
        QVERIFY(!g.awaken);
        QCOMPARE(g.remainingRewards, 1);
        QVERIFY(g.take(0));
        QCOMPARE(g.room, 4);
        QCOMPARE(g.count(Gift::Mastery), 1);
    }
    void nineRooms()
    {
        for (auto path : {Path::Blade, Path::Stars, Path::Wisp})
        {
            Run g;
            g.start(137, path, 0);
            Input in{};
            int rewards = 0, awakenings = 0;
            double startPower = g.power();
            for (int i = 0; i < 120 * 280 && g.phase != Phase::Fallen && g.phase != Phase::Victory; i++)
            {
                if (g.phase == Phase::Reward)
                {
                    ++rewards;
                    awakenings += g.awaken;
                    QCOMPARE(g.room, g.cleared);
                    QVERIFY(g.take(pilot::pick(g)));
                    in = {};
                }
                if (i % 10 == 0)
                    in = pilot::play(g, 2);
                g.step(in);
                in.skill = in.dash = in.ult = false;
                QVERIFY(g.player.x >= 24 && g.player.x <= 1176 && g.player.y >= 24 && g.player.y <= 516);
            }
            QCOMPARE(g.phase, Phase::Victory);
            QCOMPARE(g.cleared, 9);
            QCOMPARE(rewards, 8);
            QCOMPARE(awakenings, 2);
            QVERIFY(g.rank >= 15);
            QVERIFY(g.power() > 2 * startPower);
            QVERIFY(g.stats.perfect > 0);
        }
    }
    void passiveLoss()
    {
        Run g;
        g.start(144, Path::Stars, 1);
        for (int i = 0; i < 120 * 90; ++i)
        {
            if (g.phase == Phase::Reward)
                g.take(0);
            g.step({});
        }
        QCOMPARE(g.phase, Phase::Fallen);
        QCOMPARE(g.cleared, 1);
    }
};
QTEST_GUILESS_MAIN(RiftTests)
#include "tst_rift.moc"
