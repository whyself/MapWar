#include <QtTest/QtTest>
#include "model/world/GameWorld.h"
#include "controller/GameController.h"

// Use ordinary player actions and the default preset. Greedily pursue the nearest target.
class RunTests : public QObject
{
    Q_OBJECT
    static std::optional<Direction> route(const GameWorld &w, Point from, Point goal)
    {
        struct Step
        {
            Point p;
            Direction first;
        };
        std::vector<Step> queue{{from, Direction::Down}};
        std::set<std::pair<int, int>> seen{{from.x, from.y}};
        for (size_t i = 0; i < queue.size() && i < 800; ++i)
        {
            const auto at = queue[i];
            for (auto d : {Direction::Up, Direction::Left, Direction::Right, Direction::Down})
            {
                const Point next = at.p + offsetFor(d);
                const auto first = i ? at.first : d;
                if (next == goal)
                    return first;
                if (!w.map().isPassable(next) || !seen.emplace(next.x, next.y).second)
                    continue;
                if (w.isOccupied(next) && std::none_of(w.allies().begin(), w.allies().end(),
                                                       [&](auto &a) { return a.position == next; }))
                    continue;
                queue.push_back({next, first});
            }
        }
        // If the chosen target is entombed, head toward another reachable threat.
        for (auto at : queue)
            for (auto &e : w.enemies())
                if (std::abs(at.p.x - e.position.x) + std::abs(at.p.y - e.position.y) == 1)
                    return at.first;
        return {};
    }
  private slots:
    void fullRun_data()
    {
        QTest::addColumn<unsigned>("seed");
        QTest::newRow("maple") << 652u;
        QTest::newRow("mist") << 2517u;
        QTest::newRow("dawn") << 1001u;
        QTest::newRow("pine") << 321u;
        QTest::newRow("eclipse") << 19u;
        QTest::newRow("frost") << 7987u;
    }
    void fullRun()
    {
        QFETCH(unsigned, seed);
        GameController controller(seed);
        controller.startSeededGame(seed, 4, 2, 1.6);
        auto world = controller.world();
        constexpr CardEffect order[] = {CardEffect::UnlockExplosion,
                                        CardEffect::UnlockLifesteal,
                                        CardEffect::UnlockDash,
                                        CardEffect::UnlockPoison,
                                        CardEffect::UnlockRetribution,
                                        CardEffect::EvolveArtIsExplosion,
                                        CardEffect::EvolvePiercingLance,
                                        CardEffect::IncreaseExplosionRange,
                                        CardEffect::ReduceExplosionCooldown,
                                        CardEffect::IncreaseLifesteal,
                                        CardEffect::IncreasePoison};
        int draws = 0, first = 0, second = 0;
        for (int frame = 0; frame < 24000 && !world.isVictory(); ++frame)
        {
            if (world.isPlayerDead())
                QVERIFY(world.respawnPlayer());
            if (world.isUpgradeChoicePending())
            {
                int choice = 0;
                for (auto effect : order)
                {
                    for (auto &card : world.pendingSkillOptions())
                        if (card.relic == Relic::None && card.effect == effect && card.selectable)
                            choice = card.id;
                    if (choice)
                        break;
                }
                if (world.pendingSkillOptions().front().relic != Relic::None)
                    choice = world.pendingSkillOptions()[seed % 3].id;
                if (choice)
                    QVERIFY(world.chooseSkillUpgrade(choice));
                else if (!world.skipSkillUpgrade())
                    QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
                ++draws;
                continue;
            }
            world.tick(33);
            if (world.isUpgradeChoicePending() || world.isPlayerDead())
                continue;
            auto pos = world.player().position;
            if (!world.bosses().empty())
            {
                if (!first)
                    first = world.elapsedMs();
                if (world.bosses().back().level == 100 && !second)
                    second = world.elapsedMs();
            }
            int best = 10000;
            Point nearest = pos;
            auto consider = [&](Point target, int bias) {
                int dist = std::abs(target.x - pos.x) + std::abs(target.y - pos.y);
                int cost = dist == 1 ? 0 : dist + bias;
                if (cost < best)
                {
                    best = cost;
                    nearest = target;
                }
            };
            for (auto &boss : world.bosses())
                for (Point cell : world.occupiedCells(boss))
                    consider(cell, 0);
            for (auto &enemy : world.enemies())
                consider(enemy.position, world.bosses().empty() ? 0 : 10);
            if (best <= 3 && seed % 2 == 1 && world.tryMoonfall())
                continue;
            if (best <= 3)
                world.tryPlayerExplosion();
            if (best == 10000 || (world.player().moveCooldownRemainingMs > 0 && best > 0))
                continue;
            // Search for a reachable adjacent cell, including a detour around rocks.
            const auto toward = route(world, pos, nearest);
            if (toward)
                world.tryPlayerAction(*toward);
        }
        qInfo() << "Time in seconds" << first / 1000 << second / 1000 << world.elapsedMs() / 1000 << "Level"
                << world.playerLevel() << "Deaths" << world.playerDeathCount() << "Score" << world.score()
                << "Draws" << draws;
        QVERIFY(world.isVictory());
        QCOMPARE(world.playerLevel(), 100);
        QVERIFY(first > 0 && second > first);
        QCOMPARE(draws, 22);
        QCOMPARE(world.night().relics.size(), size_t(5));
    }
};
QTEST_MAIN(RunTests)
#include "tst_run.moc"
