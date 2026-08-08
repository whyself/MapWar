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
        world.addExperienceForTesting(128);
        QCOMPARE(world.playerLevel(), 5);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(3));
        for (const SkillCard &card : world.pendingSkillOptions()) QVERIFY(!card.isEvolution);
    }

    void evolutionsRequireTheirBaseSkills()
    {
        PlayerSkillState state;
        QVERIFY(SkillSystem::evolutionPool(state).empty());
        state.dashUnlocked = true;
        QCOMPARE(SkillSystem::evolutionPool(state).size(), std::size_t(1));
        QCOMPARE(SkillSystem::evolutionPool(state).front().effect, CardEffect::EvolvePiercingLance);
        state.explosionUnlocked = true;
        QCOMPARE(SkillSystem::evolutionPool(state).size(), std::size_t(2));
        state.poisonUnlocked = true;
        QCOMPARE(SkillSystem::evolutionPool(state).size(), std::size_t(3));
    }

    void emptyEvolutionMilestoneDoesNotPauseTheGame()
    {
        GameWorld world(10, 10, 9u);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.evolveForTesting(EvolutionId::ArtIsExplosion);
        world.evolveForTesting(EvolutionId::Reanimation);
        advanceTo(world, 10);
        QCOMPARE(world.playerLevel(), 10);
        QVERIFY(!world.isUpgradeChoicePending());
        QVERIFY(world.pendingSkillOptions().empty());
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

    void lifestealUnlockHealsTwentyPercent()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        world.player().hp = 50;
        world.player().attackPower = 20;
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().hp, 54);
    }

    void retributionBlocksReflectsAndRecharges()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int id = world.addEnemy({3, 2});
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp);
        QCOMPARE(world.enemyByIdForTesting(id).hp, 20);
        QVERIFY(!world.skills().retributionReady);
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp);
        world.tick(1000);
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp - 10);
        world.tick(4000);
        QVERIFY(world.skills().retributionReady);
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
        QCOMPARE(world.player().hp, 80);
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
        QCOMPARE(reflected.player().hp, 54);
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
        QCOMPARE(allied.player().hp, 54);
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
        QCOMPARE(explosion.enemies().front().hp, 10);

        GameWorld dash(20, 5);
        dash.setPlayerPosition({2, 2});
        dash.unlockSkillForTesting(CardEffect::UnlockDash);
        dash.player().attackPower = 10;
        dash.addEnemy({5, 2});
        QVERIFY(dash.tryPlayerDash(Direction::Right));
        QCOMPARE(dash.enemies().front().hp, 10);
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

    void poisonKillCreatesInheritedAlly()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockPoison);
        world.evolveForTesting(EvolutionId::Reanimation);
        const int id = world.addEnemy({1, 1});
        Unit &enemy = world.enemyByIdForTesting(id);
        enemy.hp = 1;
        const int inheritedAttack = enemy.attackPower;
        world.applyPoisonForTesting(id, world.player().id, 50, 3000);
        world.tick(1000);
        QCOMPARE(world.allies().size(), std::size_t(1));
        QCOMPARE(world.allies().front().hp, world.allies().front().maxHp);
        QCOMPARE(world.allies().front().attackPower, inheritedAttack);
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
