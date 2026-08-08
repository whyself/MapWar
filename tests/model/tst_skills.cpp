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
};

QTEST_MAIN(SkillTest)
#include "tst_skills.moc"
