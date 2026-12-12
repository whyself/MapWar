#include <QtTest/QtTest>

#include "model/world/GameWorld.h"

class SkillTest : public QObject
{
    Q_OBJECT
private:
    static void advanceTo(GameWorld &world, int level)
    {
        while (world.playerLevel() < level) {
            if (world.isUpgradeChoicePending())
                QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
            world.addExperienceForTesting(world.playerExperienceToNextLevel() - world.playerExperience());
        }
    }

private slots:
    void playerStartsWithEverySkillLocked()
    {
        GameWorld world(10, 10);
        QVERIFY(!world.skills().lifestealUnlocked);
        QVERIFY(!world.skills().retributionUnlocked);
        QVERIFY(!world.skills().poisonUnlocked);
        QVERIFY(!world.skills().explosionUnlocked);
        QVERIFY(!world.skills().dashUnlocked);
        QVERIFY(!world.tryPlayerDash(Direction::Right));
        QVERIFY(!world.tryPlayerExplosion());
    }

    void ordinaryMilestoneDrawsThreeBaseCards()
    {
        GameWorld world(10, 10, 7u);
        world.addExperienceForTesting(116);
        QCOMPARE(world.playerLevel(), 5);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(3));
        for (const SkillCard &card : world.pendingSkillOptions()) QVERIFY(!card.isEvolution);
    }

    void evolutionsRemainVisibleButLockedUntilBaseSkillsUnlock()
    {
        PlayerSkillState state;
        QCOMPARE(SkillSystem::evolutionPool(state).size(), std::size_t(3));
        for (const SkillCard &card : SkillSystem::evolutionPool(state)) QVERIFY(!card.selectable);
        state.dashUnlocked = true;
        QCOMPARE(SkillSystem::evolutionPool(state).size(), std::size_t(3));
        QCOMPARE(SkillSystem::evolutionPool(state).front().effect, CardEffect::EvolvePiercingLance);
        QVERIFY(SkillSystem::evolutionPool(state).front().selectable);
        state.explosionUnlocked = true;
        QVERIFY(SkillSystem::evolutionPool(state)[1].selectable);
        state.poisonUnlocked = true;
        QVERIFY(SkillSystem::evolutionPool(state)[2].selectable);
    }

    void completedEvolutionPoolFallsBackToBaseUpgrades()
    {
        GameWorld world(10, 10, 9u);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.evolveForTesting(EvolutionId::ArtIsExplosion);
        world.evolveForTesting(EvolutionId::Reanimation);
        advanceTo(world, 10);
        QCOMPARE(world.playerLevel(), 10);
        QVERIFY(world.isUpgradeChoicePending());
        QVERIFY(!world.evolutionRound());
        QCOMPARE(world.pendingSkillOptions().size(),size_t(3));
    }

    void prerequisitePickRetainsEvolutionCredit()
    {
        GameWorld world(40,40,21u);
        advanceTo(world,10);
        QCOMPARE(world.pendingSkillOptions().size(),size_t(3));
        auto card=std::find_if(world.pendingSkillOptions().begin(),world.pendingSkillOptions().end(),[](auto &c){return !c.isEvolution;});
        QVERIFY(card!=world.pendingSkillOptions().end());
        int id=card->id;
        QVERIFY(world.chooseSkillUpgrade(id));
        QVERIFY(!world.chooseSkillUpgrade(id));
        QCOMPARE(world.night().evolutionCredits,1);
        advanceTo(world,20);
        QVERIFY(world.evolutionRound());
        QVERIFY(world.skipSkillUpgrade());
        QCOMPARE(world.night().evolutionCredits,0);
        QCOMPARE(world.night().redraws,3);
    }

    void evolutionChoicesShrinkFromThreeToTwoToOne()
    {
        GameWorld world(80, 80, 13u);
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        world.unlockSkillForTesting(CardEffect::UnlockPoison);
        advanceTo(world, 10);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(3));
        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));

        advanceTo(world, 30);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(2));
        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));

        advanceTo(world, 60);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(1));
        QVERIFY(world.pendingSkillOptions().front().isEvolution);
    }

    void lifestealUnlockHealsTenPercent()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        world.player().hp = 50;
        world.player().attackPower = 20;
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().hp, 52);
    }

    void retributionBlocksReflectsAndRecharges()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int id = world.addEnemy({3, 2});
        QVERIFY(!world.lastRetributionEvent().has_value());
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp);
        QCOMPARE(world.enemyByIdForTesting(id).hp, 20);
        QVERIFY(world.lastRetributionEvent().has_value());
        QCOMPARE(world.lastRetributionEvent()->sequence, 1);
        QCOMPARE(world.lastRetributionEvent()->attackerId, id);
        QVERIFY(!world.skills().retributionReady);
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp);
        QCOMPARE(world.lastRetributionEvent()->sequence, 1);
        world.tick(1000);
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp - 10);
        QCOMPARE(world.lastRetributionEvent()->sequence, 1);
        world.tick(4000);
        QVERIFY(world.skills().retributionReady);
    }

    void zeroDamageDoesNotConsumeRetributionOrCreateFeedback()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int id = world.addEnemy({3, 2});

        world.damagePlayerForTesting(id, 0);

        QVERIFY(world.skills().retributionReady);
        QVERIFY(!world.lastRetributionEvent().has_value());
    }

    void poisonDealsExactAccumulatedDamage()
    {
        GameWorld world(10, 10);
        const int id = world.addEnemy({1, 1});
        Unit &enemy = world.enemyByIdForTesting(id);
        enemy.maxHp = enemy.hp = 500;
        world.applyPoisonForTesting(id, world.player().id, 50, 3000);
        world.tick(333); world.tick(667); world.tick(1500); world.tick(500);
        QCOMPARE(world.enemyByIdForTesting(id).hp, 350);
        QCOMPARE(world.score(), std::int64_t(150));
    }

    void poisonStartsAtTwentyFiveAndAddsTwentyFiveDamagePerSecond()
    {
        PlayerSkillState state;
        SkillSystem::apply(state, CardEffect::UnlockPoison);
        QCOMPARE(state.poisonDps, 25);
        SkillSystem::apply(state, CardEffect::IncreasePoison);
        QCOMPARE(state.poisonDps, 50);
        QCOMPARE(BalanceConfig::poisonDurationMs, 5000);
    }

    void poisonDamageAlsoLifestealsWithFrameIndependentRemainder()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        world.player().hp = 50;
        const int id = world.addEnemy({1, 1});
        Unit &enemy = world.enemyByIdForTesting(id);
        enemy.maxHp = enemy.hp = 500;
        world.applyPoisonForTesting(id, world.player().id, 50, 3000);
        world.tick(333); world.tick(667); world.tick(1500); world.tick(500);
        QCOMPARE(world.score(), std::int64_t(150));
        QCOMPARE(world.player().hp, 65);
    }

    void reflectedAndAllyDamageAlsoLifesteal()
    {
        GameWorld reflected(10, 10);
        reflected.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        reflected.unlockSkillForTesting(CardEffect::UnlockRetribution);
        reflected.player().hp = 50;
        const int attackerId = reflected.addEnemy({3, 2});
        Unit &attacker = reflected.enemyByIdForTesting(attackerId);
        attacker.maxHp = attacker.hp = 100;
        reflected.damagePlayerForTesting(attackerId, 20);
        QCOMPARE(reflected.player().hp, 52);
        QCOMPARE(reflected.score(), std::int64_t(20));

        GameWorld allied(10, 10);
        allied.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        allied.player().hp = 50;
        const int allyId = allied.addAllyForTesting({2, 2});
        const int enemyId = allied.addEnemy({3, 2});
        Unit &enemy = allied.enemyByIdForTesting(enemyId);
        enemy.maxHp = enemy.hp = 100;
        for (int i = 0; i < 4; ++i) allied.stepAllyAiForTesting(allyId);
        QCOMPARE(allied.score(), std::int64_t(20));
        QCOMPARE(allied.player().hp, 52);
    }

    void poisonDamageCanFinishPlayer()
    {
        GameWorld world(10, 10);
        world.player().hp = 50;
        world.player().poisonDps = 50;
        world.player().poisonRemainingMs = 1000;
        world.tick(1000);
        QCOMPARE(world.player().hp, 0);
        QVERIFY(world.isPlayerDead());
    }

    void explosionAndDashUseTwoTimesAttack()
    {
        GameWorld explosion(20, 20);
        explosion.setPlayerPosition({10, 10});
        explosion.unlockSkillForTesting(CardEffect::UnlockExplosion);
        explosion.player().attackPower = 10;
        explosion.addEnemy({11, 10});
        QVERIFY(explosion.tryPlayerExplosion());
        QCOMPARE(explosion.enemies().front().hp, 30);
        explosion.tick(650);
        QCOMPARE(explosion.enemies().front().hp, 10);

        GameWorld dash(20, 5);
        dash.setPlayerPosition({2, 2});
        dash.unlockSkillForTesting(CardEffect::UnlockDash);
        dash.player().attackPower = 10;
        dash.addEnemy({5, 2});
        QVERIFY(dash.tryPlayerDash(Direction::Right));
        QCOMPARE(dash.enemies().front().hp, 10);
    }

    void flashBombIsAnIndependentDelayedObjectThatCannotHarmPlayerFaction()
    {
        GameWorld world(20, 20);
        world.setPlayerPosition({10, 10});
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        world.player().attackPower = 10;
        world.player().hp = 200;
        const int enemyId = world.addEnemy({11, 10});
        world.enemyByIdForTesting(enemyId).maxHp = world.enemyByIdForTesting(enemyId).hp = 100;
        const int allyId = world.addAllyForTesting({10, 11});
        world.allyByIdForTesting(allyId).maxHp = world.allyByIdForTesting(allyId).hp = 100;

        QVERIFY(world.tryPlayerExplosion());
        QVERIFY(!world.tryPlayerExplosion());
        QVERIFY(world.lastFlashBombCastEvent().has_value());
        QVERIFY(!world.lastFlashBombDetonationEvent().has_value());
        const FlashBombCastEvent cast = *world.lastFlashBombCastEvent();
        QCOMPARE(cast.objectId, 1);
        QCOMPARE(cast.origin, Point({10, 10}));
        QCOMPARE(cast.centers, std::vector<Point>({Point{10, 10}}));
        QCOMPARE(cast.range, 1);
        QVERIFY(!cast.evolved);
        QCOMPARE(cast.fuseMs, 650);
        QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 100);

        world.tick(649);
        QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 100);
        QVERIFY(!world.lastFlashBombDetonationEvent().has_value());
        world.tick(1);

        QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 80);
        QCOMPARE(world.player().hp, 200);
        QCOMPARE(world.allyByIdForTesting(allyId).hp, 100);
        QVERIFY(std::none_of(world.recentCombatEvents().begin(),
                             world.recentCombatEvents().end(),
                             [&](const CombatEvent &event) {
            return event.attackerId == world.player().id;
        }));
        QVERIFY(world.lastFlashBombDetonationEvent().has_value());
        const FlashBombDetonationEvent detonation = *world.lastFlashBombDetonationEvent();
        QCOMPARE(detonation.objectId, cast.objectId);
        QCOMPARE(detonation.centers, cast.centers);
        QCOMPARE(detonation.range, cast.range);
        QCOMPARE(detonation.evolved, cast.evolved);
    }

    void evolvedFlashBombCastHasFiveFixedCenters()
    {
        GameWorld world(30, 30);
        world.setPlayerPosition({10, 10});
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        world.evolveForTesting(EvolutionId::ArtIsExplosion);
        world.map().setTile({10, 9}, TileType::Stone);

        QVERIFY(world.tryPlayerExplosion());
        const FlashBombCastEvent cast = *world.lastFlashBombCastEvent();
        QVERIFY(cast.evolved);
        QCOMPARE(cast.centers.size(), std::size_t(5));
        QCOMPARE(cast.centers[0], Point({10, 10}));
        QCOMPARE(cast.centers[1], Point({12, 10}));
        QCOMPARE(cast.centers[2], Point({8, 10}));
        QCOMPARE(cast.centers[3], Point({10, 12}));
        QCOMPARE(cast.centers[4], Point({10, 8}));

        world.setPlayerPosition({20, 20});
        world.tick(650);
        QCOMPARE(world.lastFlashBombDetonationEvent()->centers, cast.centers);
        QVERIFY(world.lastStoneBreakEvent().has_value());
        QVERIFY(std::find(world.lastStoneBreakEvent()->cells.begin(),
                          world.lastStoneBreakEvent()->cells.end(),
                          Point{10, 9}) != world.lastStoneBreakEvent()->cells.end());
    }

    void choosingArtIsExplosionUpdatesStateAndNextCast()
    {
        GameWorld world(30, 30, 37u);
        world.initializeEncounter(0);
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        advanceTo(world, 10);

        const auto evolution = std::find_if(world.pendingSkillOptions().begin(),
                                            world.pendingSkillOptions().end(),
                                            [](const SkillCard &card) {
            return card.effect == CardEffect::EvolveArtIsExplosion;
        });
        QVERIFY(evolution != world.pendingSkillOptions().end());
        QVERIFY(evolution->selectable);
        QVERIFY(world.chooseSkillUpgrade(evolution->id));
        QVERIFY(world.skills().artIsExplosion);
        QVERIFY(world.hasAdvancedExplosion());
        QCOMPARE(world.explosionDamageMultiplier(), BalanceConfig::evolvedExplosionMultiplier);

        QVERIFY(world.tryPlayerExplosion());
        const FlashBombCastEvent cast = *world.lastFlashBombCastEvent();
        QVERIFY(cast.evolved);
        QCOMPARE(cast.centers.size(), std::size_t(5));
    }

    void skillMultiplierCleanupPreservesAttackGainedFromLevelUp()
    {
        GameWorld explosion(10, 10);
        explosion.unlockSkillForTesting(CardEffect::UnlockExplosion);
        explosion.setPlayerPosition({2, 2});
        explosion.addExperienceForTesting(19);
        const int explosionEnemy = explosion.addEnemy({3, 2});
        explosion.enemyByIdForTesting(explosionEnemy).hp = 1;
        QVERIFY(explosion.tryPlayerExplosion());
        explosion.tick(650);
        QCOMPARE(explosion.playerLevel(), 2);
        QCOMPARE(explosion.player().attackPower, 21);

        GameWorld lance(20, 5);
        lance.unlockSkillForTesting(CardEffect::UnlockDash);
        lance.evolveForTesting(EvolutionId::PiercingLance);
        lance.setPlayerPosition({2, 2});
        lance.addExperienceForTesting(19);
        const int lanceEnemy = lance.addEnemy({5, 2});
        lance.enemyByIdForTesting(lanceEnemy).hp = 1;
        QVERIFY(lance.tryPlayerDash(Direction::Right));
        QCOMPARE(lance.playerLevel(), 2);
        QCOMPARE(lance.player().attackPower, 21);
    }

    void piercingLanceExtendsThroughLandingEnemies()
    {
        GameWorld world(30, 5);
        world.setPlayerPosition({2, 2});
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.player().attackPower = 10;
        world.addEnemy({12, 2});
        world.addEnemy({13, 2});
        QVERIFY(world.tryPlayerDash(Direction::Right));
        QCOMPARE(world.player().position, Point({14, 2}));
        QCOMPARE(world.score(), std::int64_t(60));
    }

    void evolvedExplosionDestroysObstaclesInAllBlastAreas()
    {
        GameWorld world(24, 24);
        world.setPlayerPosition({10, 10});
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        world.evolveForTesting(EvolutionId::ArtIsExplosion);
        world.map().setTile({11, 10}, TileType::Stone);
        world.map().setTile({13, 10}, TileType::Stone);
        world.map().setTile({14, 10}, TileType::Stone);

        QVERIFY(world.tryPlayerExplosion());
        QCOMPARE(world.map().tileAt({11, 10}), TileType::Stone);
        QCOMPARE(world.map().tileAt({13, 10}), TileType::Stone);
        world.tick(650);
        QCOMPARE(world.map().tileAt({11, 10}), TileType::Floor);
        QCOMPARE(world.map().tileAt({13, 10}), TileType::Floor);
        QCOMPARE(world.map().tileAt({14, 10}), TileType::Stone);
    }

    void piercingLancePassesAlliesAndStoneWithoutHarmingThem()
    {
        GameWorld world(30, 5);
        world.setPlayerPosition({2, 2});
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.player().attackPower = 10;
        const int allyId = world.addAllyForTesting({5, 2});
        world.allyByIdForTesting(allyId).maxHp = world.allyByIdForTesting(allyId).hp = 100;
        world.map().setTile({7, 2}, TileType::Stone);
        const int enemyId = world.addEnemy({12, 2});
        world.enemyByIdForTesting(enemyId).hp = 1;

        QVERIFY(world.tryPlayerDash(Direction::Right));
        QCOMPARE(world.player().position, Point({13, 2}));
        QCOMPARE(world.allyByIdForTesting(allyId).hp, 100);
        QCOMPARE(world.map().tileAt({7, 2}), TileType::Stone);
        QCOMPARE(world.dashCooldownRemainingMs(), BalanceConfig::dashInitialCooldownMs / 2);
    }

    void piercingLanceRefundsFiftyPercentOnlyOncePerDash()
    {
        GameWorld world(30, 5);
        world.setPlayerPosition({2, 2});
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.player().attackPower = 10;
        const int first = world.addEnemy({11, 2});
        const int second = world.addEnemy({12, 2});
        world.enemyByIdForTesting(first).hp = 1;
        world.enemyByIdForTesting(second).hp = 1;

        QVERIFY(world.tryPlayerDash(Direction::Right));
        QCOMPARE(world.dashCooldownRemainingMs(), BalanceConfig::dashInitialCooldownMs / 2);
    }

    void poisonKillCreatesInheritedAlly()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockPoison);
        world.evolveForTesting(EvolutionId::Reanimation);
        const int id = world.addEnemy({1, 1});
        Unit &enemy = world.enemyByIdForTesting(id);
        enemy.level = 11;
        enemy.maxHp = BalanceConfig::enemyHpAtDifficulty(10);
        enemy.attackPower = BalanceConfig::enemyAttackAtDifficulty(10);
        enemy.hp = 1;
        world.applyPoisonForTesting(id, world.player().id, 50, 3000);
        world.tick(1000);
        QCOMPARE(world.allies().size(), std::size_t(1));
        QCOMPARE(world.allies().front().hp, world.allies().front().maxHp);
        QCOMPARE(world.allies().front().level, 6);
        QCOMPARE(world.allies().front().maxHp, BalanceConfig::enemyHpAtDifficulty(5));
        QCOMPARE(world.allies().front().attackPower, BalanceConfig::enemyAttackAtDifficulty(5));
    }

    void anyPlayerKillReanimatesAfterPoisonEvolution()
    {
        const auto enableReanimation = [](GameWorld &world) {
            world.unlockSkillForTesting(CardEffect::UnlockPoison);
            world.evolveForTesting(EvolutionId::Reanimation);
        };

        GameWorld direct(10, 10);
        enableReanimation(direct);
        direct.setPlayerPosition({2, 2});
        const int directEnemy = direct.addEnemy({3, 2});
        direct.enemyByIdForTesting(directEnemy).hp = 1;
        QVERIFY(direct.tryPlayerAction(Direction::Right));
        QCOMPARE(direct.allies().size(), std::size_t(1));

        GameWorld explosion(10, 10);
        enableReanimation(explosion);
        explosion.unlockSkillForTesting(CardEffect::UnlockExplosion);
        explosion.setPlayerPosition({2, 2});
        const int explosionEnemy = explosion.addEnemy({3, 2});
        explosion.enemyByIdForTesting(explosionEnemy).hp = 1;
        QVERIFY(explosion.tryPlayerExplosion());
        explosion.tick(650);
        QCOMPARE(explosion.allies().size(), std::size_t(1));

        GameWorld dash(10, 5);
        enableReanimation(dash);
        dash.unlockSkillForTesting(CardEffect::UnlockDash);
        dash.setPlayerPosition({2, 2});
        const int dashEnemy = dash.addEnemy({4, 2});
        dash.enemyByIdForTesting(dashEnemy).hp = 1;
        QVERIFY(dash.tryPlayerDash(Direction::Right));
        QCOMPARE(dash.allies().size(), std::size_t(1));

        GameWorld reflected(10, 10);
        enableReanimation(reflected);
        reflected.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int reflectedEnemy = reflected.addEnemy({3, 2});
        reflected.enemyByIdForTesting(reflectedEnemy).hp = 1;
        reflected.damagePlayerForTesting(reflectedEnemy, 10);
        QCOMPARE(reflected.allies().size(), std::size_t(1));
    }

    void elitePlayerKillReanimatesButAllyKillDoesNot()
    {
        GameWorld eliteWorld(10, 10);
        eliteWorld.unlockSkillForTesting(CardEffect::UnlockPoison);
        eliteWorld.evolveForTesting(EvolutionId::Reanimation);
        eliteWorld.setPlayerPosition({2, 2});
        const int eliteId = eliteWorld.addEnemy({3, 2});
        Unit &elite = eliteWorld.enemyByIdForTesting(eliteId);
        elite.kind = UnitKind::EliteEnemy;
        elite.level = 11;
        elite.maxHp = BalanceConfig::enemyHpAtDifficulty(10);
        elite.attackPower = BalanceConfig::enemyAttackAtDifficulty(10) * BalanceConfig::eliteAttackMultiplier;
        elite.hp = 1;
        QVERIFY(eliteWorld.tryPlayerAction(Direction::Right));
        QCOMPARE(eliteWorld.allies().size(), std::size_t(1));
        QCOMPARE(eliteWorld.allies().front().level, 6);
        QCOMPARE(eliteWorld.allies().front().maxHp, BalanceConfig::enemyHpAtDifficulty(5));
        QCOMPARE(eliteWorld.allies().front().attackPower,
                 BalanceConfig::enemyAttackAtDifficulty(5) * BalanceConfig::eliteAttackMultiplier);

        GameWorld allyWorld(10, 10);
        allyWorld.unlockSkillForTesting(CardEffect::UnlockPoison);
        allyWorld.evolveForTesting(EvolutionId::Reanimation);
        const int allyId = allyWorld.addAllyForTesting({2, 2});
        const int enemyId = allyWorld.addEnemy({3, 2});
        allyWorld.enemyByIdForTesting(enemyId).hp = 1;
        allyWorld.stepAllyAiForTesting(allyId);
        QCOMPARE(allyWorld.allies().size(), std::size_t(1));
        QVERIFY(allyWorld.enemies().empty());
    }

    void allyTargetsNearestEnemyAndAddsScore()
    {
        GameWorld world(12, 6);
        const int allyId = world.addAllyForTesting({2, 2});
        const int enemyId = world.addEnemy({5, 2});
        world.addEnemy({10, 2});
        world.stepAllyAiForTesting(allyId);
        world.stepAllyAiForTesting(allyId);
        world.stepAllyAiForTesting(allyId);
        QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 25);
        QCOMPARE(world.score(), std::int64_t(5));
    }

    void allyRoutesAroundAnOccupiedBestStepInsteadOfFreezing()
    {
        GameWorld world(12, 8);
        const int movingAlly = world.addAllyForTesting({2, 2});
        world.addAllyForTesting({3, 2});
        world.addEnemy({6, 2});

        world.stepAllyAiForTesting(movingAlly);
        QVERIFY(world.allyByIdForTesting(movingAlly).position != Point({2, 2}));
        QCOMPARE(world.allyByIdForTesting(movingAlly).position, Point({2, 1}));
    }

    void allyAttackPublishesCombatEventForAnimation()
    {
        GameWorld world(12, 8);
        const int allyId = world.addAllyForTesting({2, 2});
        const int enemyId = world.addEnemy({3, 2});
        world.enemyByIdForTesting(enemyId).hp = 100;

        world.stepAllyAiForTesting(allyId);

        QVERIFY(world.lastCombatEvent().has_value());
        QCOMPARE(world.lastCombatEvent()->attackerId, allyId);
        QCOMPARE(world.lastCombatEvent()->targetId, enemyId);
        QCOMPARE(world.lastCombatEvent()->direction, Direction::Right);
    }

    void allyCanTargetBossAndAddScore()
    {
        GameWorld world(20, 20);
        const int allyId = world.addAllyForTesting({5, 10});
        world.addBossForTesting({7, 10}, 100);
        world.stepAllyAiForTesting(allyId);
        QCOMPARE(world.bosses().front().hp, 95);
        QCOMPARE(world.score(), std::int64_t(5));
    }
};

QTEST_MAIN(SkillTest)
#include "tst_skills.moc"
