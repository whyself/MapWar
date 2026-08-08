#include <QtTest/QtTest>

#include "model/world/GameWorld.h"

class SkillTest : public QObject
{
    Q_OBJECT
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

    void levelTenShowsAllThreeEvolutions()
    {
        GameWorld world(10, 10, 9u);
        world.addExperienceForTesting(128);
        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        world.addExperienceForTesting(340);
        QCOMPARE(world.playerLevel(), 10);
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(3));
        for (const SkillCard &card : world.pendingSkillOptions()) QVERIFY(card.isEvolution);
    }

    void lifestealUnlockHealsFivePercent()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockLifesteal);
        world.player().hp = 50;
        world.player().attackPower = 20;
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().hp, 51);
    }

    void retributionBlocksReflectsAndRecharges()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int id = world.addEnemy({3, 2});
        world.damagePlayerForTesting(id, 10);
        QCOMPARE(world.player().hp, world.player().maxHp);
        QCOMPARE(world.enemyByIdForTesting(id).hp, 25);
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

    void explosionAndDashUseTwoTimesAttack()
    {
        GameWorld explosion(20, 20);
        explosion.setPlayerPosition({10, 10});
        explosion.unlockSkillForTesting(CardEffect::UnlockExplosion);
        explosion.player().attackPower = 10;
        explosion.addEnemy({11, 10});
        QVERIFY(explosion.tryPlayerExplosion());
        QCOMPARE(explosion.enemies().front().hp, 15);

        GameWorld dash(20, 5);
        dash.setPlayerPosition({2, 2});
        dash.unlockSkillForTesting(CardEffect::UnlockDash);
        dash.player().attackPower = 10;
        dash.addEnemy({5, 2});
        QVERIFY(dash.tryPlayerDash(Direction::Right));
        QCOMPARE(dash.enemies().front().hp, 15);
    }
};

QTEST_MAIN(SkillTest)
#include "tst_skills.moc"
