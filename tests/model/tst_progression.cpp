#include <QtTest/QtTest>

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

#include "model/core/Unit.h"
#include "model/progression/BalanceConfig.h"
#include "model/world/GameWorld.h"

class ProgressionTest : public QObject
{
    Q_OBJECT
private slots:
    void carriedExperiencePreservesEachDeck()
    {
        GameWorld world(30,30,42);
        world.addExperienceForTesting(116);
        const int first = world.pendingSkillOptions().front().id;
        world.addExperienceForTesting(280);
        QCOMPARE(world.playerLevel(),5);
        QVERIFY(world.chooseSkillUpgrade(first));
        QCOMPARE(world.playerLevel(),10);
        QVERIFY(world.isUpgradeChoicePending());
        QVERIFY(world.evolutionRound());
        QVERIFY(world.skipSkillUpgrade());
        QCOMPARE(world.playerExperience(),0);
    }

    void newBalanceStartsWithReducedBaseAndSlowerEnemy()
    {
        const Unit enemy = Unit::createEnemy(2, {4, 4});
        QCOMPARE(enemy.maxHp, 30);
        QCOMPARE(enemy.attackPower, 5);
        QCOMPARE(enemy.moveCooldownMs, 750);
        QCOMPARE(enemy.attackCooldownMs, 900);
        QCOMPARE(enemy.experienceReward, 8);
    }

    void playerCooldownsReachTheirFloorsAtLevelOneHundred()
    {
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(1), 220);
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(50), 171);
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(100), 120);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(1), 220);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(50), 171);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(100), 120);
    }

    void playerExperienceRequirementsGrowMoreSlowly()
    {
        QCOMPARE(BalanceConfig::experienceRequiredForLevel(1), 20);
        QCOMPARE(BalanceConfig::experienceRequiredForLevel(5), 44);
        QCOMPARE(BalanceConfig::experienceRequiredForLevel(50), 314);
        QCOMPARE(BalanceConfig::experienceRequiredForLevel(100), 0);
    }

    void playerStopsAtLevelOneHundredWithoutHealingOnLevelUp()
    {
        GameWorld world(20, 20);
        world.player().hp = 40;
        while (world.playerLevel() < 100) {
            world.addExperienceForTesting(1000000);
            if (world.isUpgradeChoicePending()) {
                const auto selectable = std::find_if(world.pendingSkillOptions().begin(),
                                                      world.pendingSkillOptions().end(),
                                                      [](const SkillCard &card) { return card.selectable; });
                if (selectable != world.pendingSkillOptions().end())
                    QVERIFY(world.chooseSkillUpgrade(selectable->id));
                else
                    QVERIFY(world.skipSkillUpgrade());
            }
        }
        QCOMPARE(world.playerLevel(), 100);
        QCOMPARE(world.player().hp, 40);
        QCOMPARE(world.player().attackPower, 119);
        QCOMPARE(world.player().attackCooldownMs, 120);
        QCOMPARE(world.player().moveCooldownMs, 120);
        QCOMPARE(world.playerExperience(), 0);
        QCOMPARE(world.playerExperienceToNextLevel(), 0);
    }

    void zeroOpeningDrawsSkipsOpeningSkillChoice()
    {
        GameWorld world(30, 30, 1234u);
        world.initializeEncounter(0);

        QVERIFY(!world.isUpgradeChoicePending());
        QVERIFY(world.pendingSkillOptions().empty());
    }

    void multipleOpeningDrawsChainOrdinarySkillChoices()
    {
        GameWorld world(30, 30, 1234u);
        world.initializeEncounter(3);

        for (int draw = 0; draw < 3; ++draw) {
            QVERIFY(world.isUpgradeChoicePending());
            QVERIFY(!world.pendingSkillOptions().empty());
            for (const SkillCard &card : world.pendingSkillOptions()) {
                QVERIFY(!card.isEvolution);
            }

            const int optionId = world.pendingSkillOptions().front().id;
            QVERIFY(world.chooseSkillUpgrade(optionId));
            QCOMPARE(world.isUpgradeChoicePending(), draw < 2);
        }
    }

    void twoOrdinaryDrawsOfferEveryLockedBaseSkill()
    {
        const std::vector<CardEffect> unlockEffects{
            CardEffect::UnlockLifesteal,
            CardEffect::UnlockRetribution,
            CardEffect::UnlockPoison,
            CardEffect::UnlockExplosion,
            CardEffect::UnlockDash,
        };
        for (std::uint32_t seed = 0; seed < 128; ++seed) {
            GameWorld world(30, 30, seed);
            world.initializeEncounter(2);
            std::set<CardEffect> offered;
            for (int draw = 0; draw < 2; ++draw) {
                QVERIFY(world.isUpgradeChoicePending());
                for (const SkillCard &card : world.pendingSkillOptions()) {
                    offered.insert(card.effect);
                }
                QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
            }
            for (CardEffect effect : unlockEffects) QVERIFY(offered.count(effect) != 0);
        }
    }

    void openingDrawCountClampsToTen()
    {
        GameWorld world(30, 30, 1234u);
        world.initializeEncounter(99);

        int completedDraws = 0;
        while (world.isUpgradeChoicePending()) {
            QVERIFY(completedDraws < 11);
            const int optionId = world.pendingSkillOptions().front().id;
            QVERIFY(world.chooseSkillUpgrade(optionId));
            ++completedDraws;
        }
        QCOMPARE(completedDraws, 10);
    }

    void scoreUsesActualDamageWithoutOverkill()
    {
        GameWorld world(8, 8);
        world.setPlayerPosition({2, 2});
        world.player().attackPower = 50;
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.score(), std::int64_t(30));
    }

    void experienceMultiplierClampsAndAccumulatesFractionalRewards()
    {
        GameWorld world(8, 8);
        world.setExperienceMultiplier(0.01);
        QCOMPARE(world.experienceMultiplier(), 0.1);
        for (int i = 0; i < 10; ++i) world.addExperienceForTesting(1);
        QCOMPARE(world.playerExperience(), 1);

        world.setExperienceMultiplier(20.0);
        QCOMPARE(world.experienceMultiplier(), 10.0);
        world.addExperienceForTesting(1);
        QCOMPARE(world.playerExperience(), 11);
    }
};

QTEST_MAIN(ProgressionTest)
#include "tst_progression.moc"
