#include <QtTest/QtTest>
#include "controller/GameController.h"
#include "controller/SnapshotMapper.h"

class NightTests : public QObject
{
    Q_OBJECT
    static void take(GameWorld &w, CardEffect effect)
    {
        auto &options = w.pendingSkillOptions();
        auto it = std::find_if(options.begin(), options.end(),
                               [&](auto &c) { return c.effect == effect && c.relic == Relic::None; });
        QVERIFY(it != options.end());
        int id = it->id;
        QVERIFY(w.chooseSkillUpgrade(id));
        QVERIFY(!w.chooseSkillUpgrade(id));
    }
    static GameWorld draft(CardEffect base)
    {
        for (unsigned seed = 0; seed < 100; ++seed)
        {
            GameWorld w(60, 60, seed);
            w.addExperienceForTesting(396);
            for (auto card : w.pendingSkillOptions())
                if (card.effect == base)
                {
                    w.chooseSkillUpgrade(card.id);
                    return w;
                }
        }
        throw std::logic_error("missing base");
    }
    static void target(GameWorld &w, int x, int y)
    {
        int id = w.addEnemy({x, y});
        auto &u = w.enemyByIdForTesting(id);
        u.hp = u.maxHp = 1000;
    }
    static GameWorld withRelic(Relic desired)
    {
        for (unsigned seed = 0; seed < 4096; ++seed)
        {
            GameWorld world(60, 60, seed);
            world.addExperienceForTesting(116);
            const auto candidates = world.pendingSkillOptions();
            auto dash = std::find_if(candidates.begin(), candidates.end(),
                                     [](auto &c) { return c.effect == CardEffect::UnlockDash; });
            if (dash == candidates.end())
                continue;
            world.chooseSkillUpgrade(dash->id);
            world.addExperienceForTesting(826 - 116);
            world.skipSkillUpgrade();
            const auto relics = world.pendingSkillOptions();
            for (auto c : relics)
                if (c.relic == desired && world.chooseSkillUpgrade(c.id))
                    return world;
        }
        throw std::logic_error("relic never offered");
    }
  private slots:
    void allNineRelicsAreFunctional()
    {
        auto risk = withRelic(Relic::Blood);
        target(risk, 31, 30);
        QVERIFY(risk.tryMelee());
        QCOMPARE(risk.score(), 49);
        risk.damagePlayerForTesting(2, 20);
        QCOMPARE(risk.player().hp, 273);
        auto echo = withRelic(Relic::Echo);
        target(echo, 31, 30);
        QVERIFY(echo.tryPlayerExplosion());
        echo.tick(650);
        QCOMPARE(echo.score(), 68);
        echo.tick(479);
        QCOMPARE(echo.score(), 68);
        echo.tick(1);
        QCOMPARE(echo.score(), 153);
        auto gale = withRelic(Relic::Gale);
        target(gale, 31, 30);
        QVERIFY(gale.tryMelee());
        gale.tick(240);
        QVERIFY(gale.tryMelee());
        QCOMPARE(gale.night().pulses.back().kind, PulseKind::Sweep);
        QCOMPARE(gale.score(), 107);
        auto rime = withRelic(Relic::Rime);
        target(rime, 31, 30);
        for (int n = 0; n < 3; ++n)
        {
            rime.tick(250);
            QVERIFY(rime.tryMelee());
        }
        QCOMPARE(rime.enemies().front().frozenMs, 900);
        auto harvest = withRelic(Relic::Harvest);
        harvest.player().hp = 100;
        for (int i = 0; i < 4; ++i)
        {
            harvest.addEnemy({31, 30});
            QVERIFY(harvest.tryMelee());
            harvest.tick(250);
        }
        QCOMPARE(harvest.night().motes.size(), size_t(0));
        QCOMPARE(harvest.player().hp, 125);
        auto seal = withRelic(Relic::Seal);
        int enemy = seal.addEnemy({31, 30});
        seal.damagePlayerForTesting(enemy, 90);
        QCOMPARE(seal.player().hp, 300);
        QVERIFY(!seal.night().ward);
        auto moon = withRelic(Relic::Eclipse);
        target(moon, 31, 30);
        for (int i = 0; i < 10; ++i)
        {
            moon.tick(240);
            QVERIFY(moon.tryMelee());
        }
        QCOMPARE(moon.night().energy, 70);
        QVERIFY(moon.tryMoonfall());
        auto orbit = withRelic(Relic::Orbit);
        target(orbit, 31, 30);
        orbit.tick(1100);
        QCOMPARE(orbit.score(), 41);
        auto wake = withRelic(Relic::Wake);
        target(wake, 35, 31);
        QVERIFY(wake.tryPlayerDash(Direction::Right));
        QCOMPARE(wake.score(), 68);
    }
    void simultaneousChargeAndSelectionFreezesTimers()
    {
        GameWorld world(60, 60, 163);
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        QVERIFY(world.tryPlayerExplosion());
        world.tick(550);
        world.addExperienceForTesting(116);
        int elapsed = world.elapsedMs();
        int cooldown = world.explosionCooldownRemainingMs();
        world.tick(2000);
        QCOMPARE(world.elapsedMs(), elapsed);
        QCOMPARE(world.explosionCooldownRemainingMs(), cooldown);
        QVERIFY(!world.lastFlashBombDetonationEvent().has_value());
        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        world.tick(100);
        QVERIFY(world.lastFlashBombDetonationEvent().has_value());
    }

    void realDraftDash()
    {
        auto evolved = draft(CardEffect::UnlockDash), basic = evolved;
        take(evolved, CardEffect::EvolvePiercingLance);
        QVERIFY(basic.skipSkillUpgrade());
        for (auto w : {&basic, &evolved})
        {
            target(*w, 32, 30);
            target(*w, 37, 30);
            QVERIFY(w->tryPlayerDash(Direction::Right));
            qInfo() << "dash distance, damage on first and second" << w->player().position.x - 30
                    << 1000 - w->enemies()[0].hp << 1000 - w->enemies()[1].hp;
        }
        QCOMPARE(basic.player().position.x, 31);
        QCOMPARE(evolved.player().position.x, 40);
        QCOMPARE(basic.score(), 58);
        QCOMPARE(evolved.score(), 290);
    }
    void realDraftExplosion()
    {
        auto evolved = draft(CardEffect::UnlockExplosion), basic = evolved;
        take(evolved, CardEffect::EvolveArtIsExplosion);
        QVERIFY(basic.skipSkillUpgrade());
        for (auto w : {&basic, &evolved})
        {
            target(*w, 31, 30);
            target(*w, 33, 30);
            w->map().setTile({30, 32}, TileType::Stone);
            QVERIFY(w->tryPlayerExplosion());
            w->tick(650);
            qInfo() << "blast centers, first and second damage"
                    << w->lastFlashBombDetonationEvent()->centers.size() << 1000 - w->enemies()[0].hp
                    << 1000 - w->enemies()[1].hp;
        }
        QCOMPARE(basic.score(), 58);
        QCOMPARE(evolved.score(), 290);
        QCOMPARE(basic.map().tileAt({30, 32}), TileType::Stone);
        QCOMPARE(evolved.map().tileAt({30, 32}), TileType::Floor);
    }
    void realDraftPoison()
    {
        auto evolved = draft(CardEffect::UnlockPoison), basic = evolved;
        take(evolved, CardEffect::EvolveReanimation);
        QVERIFY(basic.skipSkillUpgrade());
        for (auto w : {&basic, &evolved})
        {
            w->addEnemy({31, 30});
            QVERIFY(w->tryPlayerAction(Direction::Right));
            w->tick(50);
            qInfo() << "poison DPS, ally count" << w->poisonDamagePerSecond() << w->allies().size();
        }
        QCOMPARE(basic.allies().size(), size_t(0));
        QCOMPARE(evolved.allies().size(), size_t(1));
    }
    void cooldownReductionPreservesCharge()
    {
        PlayerSkillState s;
        s.dashCooldownRemainingMs = 1000;
        s.explosionCooldownRemainingMs = 2500;
        s.retributionCooldownRemainingMs = 1250;
        SkillSystem::apply(s, CardEffect::ReduceDashCooldown);
        SkillSystem::apply(s, CardEffect::ReduceExplosionCooldown);
        SkillSystem::apply(s, CardEffect::ReduceRetributionCooldown);
        QCOMPARE(s.dashCooldownRemainingMs, 750);
        QCOMPARE(s.explosionCooldownRemainingMs, 2000);
        QCOMPARE(s.retributionCooldownRemainingMs, 1000);
    }
    void redrawIsAtomic()
    {
        GameWorld w(30, 30, 11);
        w.initializeEncounter(2);
        auto prior = w.pendingSkillOptions();
        QVERIFY(w.redraw());
        QCOMPARE(w.night().redraws, 1);
        for (auto &c : prior)
            QVERIFY(!w.chooseSkillUpgrade(c.id));
        QVERIFY(w.redraw());
        QVERIFY(!w.redraw());
        QCOMPARE(w.night().redraws, 0);
        QVERIFY(w.chooseSkillUpgrade(w.pendingSkillOptions().front().id));
        QVERIFY(w.isUpgradeChoicePending());
        QVERIFY(w.chooseSkillUpgrade(w.pendingSkillOptions().front().id));
        QVERIFY(!w.isUpgradeChoicePending());
    }
    void moonfallAndCombo()
    {
        GameWorld w(40, 40, 123);
        target(w, 21, 20);
        w.enemyByIdForTesting(2).hp = 5000;
        QVERIFY(!w.tryMoonfall());
        for (int i = 0; i < 15; ++i)
        {
            QVERIFY(w.tryMelee());
            w.tick(221);
        }
        QCOMPARE(w.night().pulses.size(), size_t(5));
        QCOMPARE(w.night().energy, 100);
        auto score = w.score();
        QVERIFY(w.tryMoonfall());
        QVERIFY(!w.tryMoonfall());
        QCOMPARE(w.score() - score, 120);
        QCOMPARE(w.night().energy, 0);
        QVERIFY(w.player().invulnerabilityRemainingMs > 0);
    }
    void holdingAltarOnceAndLeavingIt()
    {
        for (bool stay : {true, false})
        {
            GameWorld w(60, 60);
            w.player().hp = 100;
            w.player().invulnerabilityRemainingMs = 30000; // Isolate the healing amount from roaming casters.
            w.tick(14000);
            auto location = w.night().altar.center;
            QVERIFY(w.night().altar.remaining > 0);
            w.setPlayerPosition(location);
            w.tick(1100);
            if (!stay)
                w.setPlayerPosition({30, 30});
            w.tick(1300);
            QCOMPARE(w.night().altar.completed, stay ? 1 : 0);
            QCOMPARE(w.night().redraws, stay ? 3 : 2);
            QCOMPARE(w.night().energy, stay ? 100 : 0);
            QCOMPARE(w.player().hp, stay ? 175 : 100);
            w.tick(11000);
            QCOMPARE(w.night().altar.remaining, 0);
            QCOMPARE(w.night().redraws, stay ? 3 : 2);
        }
    }
    void timedDodge()
    {
        GameWorld w(30, 30);
        w.unlockSkillForTesting(CardEffect::UnlockDash);
        int caster = w.addEnemy({15, 11});
        auto &u = w.enemyByIdForTesting(caster);
        u.role = SpiritRole::Oracle;
        u.specialCooldown = 0;
        w.tick(1);
        w.tick(720);
        QVERIFY(w.tryPlayerDash(Direction::Right));
        QCOMPARE(w.night().perfectDodges, 1);
        QCOMPARE(w.night().energy, 25);
        QCOMPARE(w.dashCooldownRemainingMs(), 1000);
        w.tick(240);
        QCOMPARE(w.player().hp, 300);
    }
    void allySwapDoesNotMakeStationaryAttackMove()
    {
        GameWorld w(40, 40);
        w.addAllyForTesting({20, 21});
        QVERIFY(!w.tryMelee());
        QCOMPARE(w.player().position, Point({20, 20}));
        QVERIFY(w.tryPlayerAction(Direction::Down));
        QCOMPARE(w.player().position, Point({20, 21}));
        QCOMPARE(w.allies().front().position, Point({20, 20}));
        QCOMPARE(w.unitAt({20, 20}).value(), w.allies().front().id);
    }
    void draftsNeverDeadEnd()
    {
        for (unsigned seed = 0; seed < 96; ++seed)
        {
            GameWorld w(100, 100, seed);
            w.initializeEncounter(seed % 11);
            w.addExperienceForTesting(60000);
            int draws = 0;
            while (w.isUpgradeChoicePending())
            {
                QVERIFY(++draws <= 30);
                auto cards = w.pendingSkillOptions();
                QVERIFY(!cards.empty() && cards.size() <= 3);
                const auto old = w.night().relics.size();
                for (auto c : cards)
                    QVERIFY(c.selectable);
                const auto card = cards[(seed + draws) % cards.size()];
                QVERIFY(w.chooseSkillUpgrade(card.id));
                QVERIFY(!w.chooseSkillUpgrade(card.id));
                if (card.relic != Relic::None)
                    QCOMPARE(w.night().relics.size(), old + 1);
            }
            QCOMPARE(w.playerLevel(), 100);
            QCOMPARE(draws, int(seed % 11) + 20);
            QCOMPARE(w.night().relics.size(), size_t(5));
        }
    }

    void modeLivesAndDeath()
    {
        for (bool practice : {true, false})
        {
            GameWorld w(30, 30);
            w.setPractice(practice);
            int attacker = w.addEnemy({1, 1});
            w.damagePlayerForTesting(attacker, 500);
            QVERIFY(w.respawnPlayer());
            w.tick(2100);
            w.damagePlayerForTesting(attacker, 500);
            QCOMPARE(w.respawnPlayer(), practice);
        }
    }
    void oracleTelegraphsLockedCells()
    {
        for (bool moved : {false, true})
        {
            GameWorld w(40, 40);
            int id = w.addEnemy({24, 20});
            auto &u = w.enemyByIdForTesting(id);
            u.role = SpiritRole::Oracle;
            u.specialCooldown = 0;
            w.tick(1);
            QCOMPARE(w.night().traps.size(), size_t(1));
            if (moved)
                w.setPlayerPosition({18, 20});
            w.tick(959);
            QCOMPARE(w.player().hp, 300);
            w.tick(1);
            QCOMPARE(w.player().hp, moved ? 300 : 279);
        }
    }
    void bossUsesWarningFootprint()
    {
        GameWorld w(60, 60);
        int boss = w.addBossForTesting({30, 30}, BalanceConfig::level50BossHp);
        w.setPlayerPosition({31, 28});
        w.bossByIdForTesting(boss).pattern = 2;
        w.startBossAreaForTesting(boss);
        const auto warn = w.bossAttackTelegraphs().front();
        QVERIFY(std::find(warn.cells.begin(), warn.cells.end(), w.player().position) == warn.cells.end());
        w.tick(warn.remainingMs);
        QCOMPARE(w.player().hp, 300);
    }
};
QTEST_MAIN(NightTests)
#include "tst_night.moc"
