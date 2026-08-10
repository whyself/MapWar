#include <QtTest/QtTest>
#include <QDir>
#include <QFile>

#include <algorithm>
#include <array>

#include "controller/GameController.h"
#include "controller/SnapshotMapper.h"
#include "model/core/Direction.h"
#include "model/world/GameWorld.h"

namespace {
QString readProjectSource(const QString &relativePath)
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int depth = 0; depth < 4; ++depth) {
        const QString candidate = dir.filePath(relativePath);
        QFile file(candidate);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return QString::fromUtf8(file.readAll());
        }
        dir.cdUp();
    }
    return {};
}
}

class GameControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void qmlFacingControllerContractSurvivesExtraction()
    {
        GameController controller(42u);
        const QMetaObject *meta = controller.metaObject();
        QVERIFY(meta->indexOfProperty("playerHp") >= 0);
        QVERIFY(meta->indexOfProperty("playerLevel") >= 0);
        QVERIFY(meta->indexOfProperty("playerDeathCount") >= 0);
        QVERIFY(meta->indexOfMethod("visibleTiles(int,int)") >= 0);
        QVERIFY(meta->indexOfMethod("visibleTilesAt(int,int,int,int)") >= 0);
        QVERIFY(meta->indexOfMethod("visibleUnits()") >= 0);
        QVERIFY(meta->indexOfMethod("combatEventsSince(int)") >= 0);
        QVERIFY(meta->indexOfMethod("respawn()") >= 0);
        QVERIFY(meta->indexOfMethod("skillStatus()") >= 0);
        QVERIFY(meta->indexOfMethod("lastRetributionEvent()") >= 0);
        QVERIFY(meta->indexOfMethod("lastFlashBombCastEvent()") >= 0);
        QVERIFY(meta->indexOfMethod("lastFlashBombDetonationEvent()") >= 0);
        QVERIFY(meta->indexOfMethod("lastStoneBreakEvent()") >= 0);
        QVERIFY(meta->indexOfProperty("victory") >= 0);
        QVERIFY(meta->indexOfProperty("experienceMultiplier") >= 0);
        QVERIFY(meta->indexOfProperty("damageMultiplier") >= 0);
        QVERIFY(meta->indexOfProperty("elapsedMs") >= 0);
        QVERIFY(meta->indexOfMethod("startNewGame(double)") >= 0);
        QVERIFY(meta->indexOfMethod("startNewGame(double,int)") >= 0);
        QVERIFY(meta->indexOfMethod("startNewGame(double,int,double)") >= 0);
        QVERIFY(meta->indexOfMethod("topScores()") >= 0);
    }

    void retributionPresentationIsGatedAndLightweight()
    {
        const QString main = readProjectSource(QStringLiteral("src/view/Main.qml"));
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        const QString art = readProjectSource(QStringLiteral("src/view/BattleArt.js"));

        QVERIFY(main.contains(QStringLiteral("if (!status.retributionUnlocked)")));
        QVERIFY(main.contains(QStringLiteral("ttl: 180")));
        QVERIFY(!main.contains(QStringLiteral("thornsBursts")));
        QVERIFY(!scene.contains(QStringLiteral("thornsEffects")));
        QVERIFY(art.contains(QStringLiteral("ctx.arc(playerX, playerY")));
        QVERIFY(!art.contains(QStringLiteral("var guardGlow")));
        QVERIFY(!art.contains(QStringLiteral("returnPhase")));
    }

    void poisonAndReanimatedAnimationContractsAreExplicit()
    {
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        const QString main = readProjectSource(QStringLiteral("src/view/Main.qml"));
        QVERIFY(scene.contains(QStringLiteral("poisonedSlimeMoveSource")));
        QVERIFY(scene.contains(QStringLiteral("unit.poisoned")));
        QVERIFY(scene.contains(QStringLiteral("slime-reanimated-move-4dir-v3.png")));
        QVERIFY(scene.contains(QStringLiteral("slime-reanimated-attack-4dir-v4.png")));
        QVERIFY(scene.contains(QStringLiteral("flash-bomb-object-strip-v1.png")));
        QVERIFY(main.contains(QStringLiteral("poisoned: unit.poisoned")));
        QVERIFY(main.contains(QStringLiteral("function processStoneBreakEvent()")));
        QVERIFY(main.contains(QStringLiteral("explosionEffects = explosionEffects.concat")));
        QVERIFY(main.contains(QStringLiteral("stoneBreakEffects = stoneBreakEffects.concat")));

        GameWorld world(20, 20);
        const int enemyId = world.addEnemy({10, 10});
        world.applyPoisonForTesting(enemyId, world.player().id, 40, 3000);
        const QVariantMap enemy = [&]() {
            for (const QVariant &entry : SnapshotMapper::visibleUnits(world, 10, 10)) {
                const QVariantMap unit = entry.toMap();
                if (unit.value("id").toInt() == enemyId) return unit;
            }
            return QVariantMap{};
        }();
        QVERIFY(enemy.value("poisoned").toBool());
        QCOMPARE(enemy.value("poisonRemainingMs").toInt(), 3000);
    }

    void detonationUsesOnlyLowCostZigzagGeometry()
    {
        const QString art = readProjectSource(QStringLiteral("src/view/BattleArt.js"));
        QVERIFY(!art.contains(QStringLiteral("function drawManhattanDetonation(ctx")));
        const int start = art.indexOf(QStringLiteral("function drawManhattanDetonationBatch"));
        QVERIFY(start >= 0);
        const QString detonation = art.mid(start);
        QVERIFY(detonation.contains(QStringLiteral("appendZigzag")));
        QVERIFY(detonation.contains(QStringLiteral("centerCount = Math.min(centers.length, 5)")));
        QVERIFY(!detonation.contains(QStringLiteral("createRadialGradient")));
        QVERIFY(!detonation.contains(QStringLiteral("shadowBlur")));
        QVERIFY(!detonation.contains(QStringLiteral("globalCompositeOperation")));
        const QString main = readProjectSource(QStringLiteral("src/view/Main.qml"));
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        QVERIFY(main.contains(QStringLiteral("independent: true")));
        QVERIFY(scene.contains(QStringLiteral("effect.worldX")));
        QVERIFY(scene.contains(QStringLiteral("effect.worldY")));
    }

    void dashUsesNativeFramesWithoutObsoleteTrailLayer()
    {
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        QVERIFY(scene.contains(QStringLiteral("heroDashSource")));
        QVERIFY(!scene.contains(QStringLiteral("drawPiercingLance(ctx, startX")));
        QVERIFY(!scene.contains(QStringLiteral("dashTrail.hitEnemy")));
    }

    void startMenuUsesSecondarySettingsPagesAndInlineLeaderboard()
    {
        const QString source = readProjectSource(QStringLiteral("src/view/components/StartMenu.qml"));
        QVERIFY2(!source.isEmpty(), "StartMenu.qml should be readable from the test build directory");
        QVERIFY(source.contains(QStringLiteral("property string page: \"main\"")));
        QVERIFY(source.contains(QStringLiteral("page === \"difficulty\"")));
        QVERIFY(source.contains(QStringLiteral("page === \"media\"")));
        QVERIFY(source.contains(QStringLiteral("得分排行榜 Top 3")));
        QVERIFY(source.contains(QStringLiteral("openingDrawCount")));
        QVERIFY(source.contains(QStringLiteral("开局连抽次数")));
        QVERIFY(source.contains(QStringLiteral("from: 0")));
        QVERIFY(source.contains(QStringLiteral("to: 10")));
        QVERIFY(!source.contains(QStringLiteral("historyVisible")));
    }

    void primaryMenuButtonHasHoverSweepFeedback()
    {
        const QString source = readProjectSource(
            QStringLiteral("src/view/components/FrostMenuButton.qml"));
        QVERIFY2(!source.isEmpty(), "FrostMenuButton.qml should be readable");
        QVERIFY(source.contains(QStringLiteral("id: hoverSweep")));
        QVERIFY(source.contains(QStringLiteral("control.primary && control.hovered")));
        QVERIFY(source.contains(QStringLiteral("Easing.InOutCubic")));
    }

    void hudShowsElapsedGameTime()
    {
        const QString source = readProjectSource(QStringLiteral("src/view/components/TopRunStatus.qml"));
        QVERIFY2(!source.isEmpty(), "TopRunStatus.qml should be readable from the test build directory");
        QVERIFY(source.contains(QStringLiteral("status.gameController.elapsedMs")));
        QVERIFY(source.contains(QStringLiteral("formatDuration")));
        QVERIFY(source.contains(QStringLiteral("SCORE")));
        QVERIFY(source.contains(QStringLiteral("游戏时间")));
    }

    void combatHudUsesCyberArmourPrimitives()
    {
        const QString panel = readProjectSource(QStringLiteral("src/view/components/CyberPanel.qml"));
        const QString bar = readProjectSource(QStringLiteral("src/view/components/CyberProgressBar.qml"));
        QVERIFY(!panel.isEmpty());
        QVERIFY(panel.contains(QStringLiteral("#5FE5FF")));
        QVERIFY(panel.contains(QStringLiteral("#101B29")));
        QVERIFY(!bar.isEmpty());
        QVERIFY(bar.contains(QStringLiteral("property real value")));
        QVERIFY(bar.contains(QStringLiteral("damageTailValue")));
        QVERIFY(!bar.contains(QStringLiteral("ProgressBar")));
    }

    void combatHudOmitsPrototypeDiagnosticsAndUsesChargeModules()
    {
        const QString hud = readProjectSource(QStringLiteral("src/view/components/HudPanel.qml"));
        const QString modules = readProjectSource(QStringLiteral("src/view/components/SkillModuleRow.qml"));
        const QString talents = readProjectSource(QStringLiteral("src/view/components/TalentNode.qml"));
        QVERIFY(!hud.contains(QStringLiteral("摄像机")));
        QVERIFY(!hud.contains(QStringLiteral("面向")));
        QVERIFY(!hud.contains(QStringLiteral("facingDirection")));
        QVERIFY(hud.contains(QStringLiteral("TopRunStatus")));
        QVERIFY(hud.contains(QStringLiteral("id: hudLayer")));
        QVERIFY(!hud.contains(QStringLiteral("scale: Math.min")));
        QVERIFY(modules.contains(QStringLiteral("READY")));
        QVERIFY(modules.contains(QStringLiteral("LOCK")));
        QVERIFY(modules.contains(QStringLiteral("CyberProgressBar")));
        QVERIFY(talents.contains(QStringLiteral("chargeRatio")));
        QVERIFY(talents.contains(QStringLiteral("#D9B866")));
        QVERIFY(talents.contains(QStringLiteral("DIVINE")));
    }

    void pauseMenuCanResumeOrReturnToMainMenu()
    {
        const QString source = readProjectSource(QStringLiteral("src/view/components/PauseOverlay.qml"));
        const QString mainSource = readProjectSource(QStringLiteral("src/view/Main.qml"));
        QVERIFY2(!source.isEmpty(), "PauseOverlay.qml should be readable from the test build directory");
        QVERIFY(source.contains(QStringLiteral("signal resumeRequested()")));
        QVERIFY(source.contains(QStringLiteral("signal returnToMenuRequested()")));
        QVERIFY(source.contains(QStringLiteral("继续游戏")));
        QVERIFY(source.contains(QStringLiteral("返回主菜单")));
        QVERIFY(mainSource.contains(QStringLiteral("id: pauseScrim")));
        QVERIFY(mainSource.contains(QStringLiteral("0.48")));
    }

    void gameOverOverlayUsesCombatArmourStyle()
    {
        const QString source = readProjectSource(
            QStringLiteral("src/view/components/GameOverOverlay.qml"));
        QVERIFY(!source.isEmpty());
        QVERIFY(source.contains(QStringLiteral("CyberPanel")));
        QVERIFY(source.contains(QStringLiteral("#FF596B")));
        QVERIFY(source.contains(QStringLiteral("#EAF4FA")));
        QVERIFY(source.contains(QStringLiteral("#2C0C13")));
        QVERIFY(source.contains(QStringLiteral("2 秒伤害保护")));
    }

    void mainMenuCanExitGame()
    {
        const QString menuSource = readProjectSource(QStringLiteral("src/view/components/StartMenu.qml"));
        const QString mainSource = readProjectSource(QStringLiteral("src/view/Main.qml"));
        QVERIFY2(!menuSource.isEmpty(), "StartMenu.qml should be readable from the test build directory");
        QVERIFY2(!mainSource.isEmpty(), "Main.qml should be readable from the test build directory");
        QVERIFY(menuSource.contains(QStringLiteral("signal exitRequested()")));
        QVERIFY(menuSource.contains(QStringLiteral("退出游戏")));
        QVERIFY(mainSource.contains(QStringLiteral("onExitRequested: Qt.quit()")));
    }

    void skillCardsExposeIceSeaPresentationMetadata()
    {
        GameController controller(0xC0FFEEu);
        const QVariantList cards = controller.skillUpgradeOptions();
        QCOMPARE(cards.size(), 3);
        for (const QVariant &value : cards) {
            const QVariantMap card = value.toMap();
            QVERIFY(!card.value(QStringLiteral("category")).toString().isEmpty());
            QVERIFY(!card.value(QStringLiteral("accentKey")).toString().isEmpty());
            QVERIFY(!card.value(QStringLiteral("effectKey")).toString().isEmpty());
            QVERIFY(!card.value(QStringLiteral("tierLabel")).toString().isEmpty());
        }
    }

    void skillStatusPublishesTalentChargeMatrix()
    {
        GameWorld world(20, 20);
        const QVariantList lockedTalents = SnapshotMapper::skillStatus(world)
            .value(QStringLiteral("talents")).toList();
        QCOMPARE(lockedTalents.size(), 5);
        for (const QVariant &value : lockedTalents) {
            const QVariantMap talent = value.toMap();
            QVERIFY(!talent.value(QStringLiteral("key")).toString().isEmpty());
            QVERIFY(!talent.value(QStringLiteral("name")).toString().isEmpty());
            QVERIFY(talent.contains(QStringLiteral("unlocked")));
            QVERIFY(talent.contains(QStringLiteral("rank")));
            QVERIFY(talent.contains(QStringLiteral("evolved")));
            QCOMPARE(talent.value(QStringLiteral("rank")).toInt(), 0);
        }

        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.unlockSkillForTesting(CardEffect::ReduceDashCooldown);
        world.evolveForTesting(EvolutionId::PiercingLance);
        const QVariantMap dash = SnapshotMapper::skillStatus(world)
            .value(QStringLiteral("talents")).toList().last().toMap();
        QCOMPARE(dash.value(QStringLiteral("name")).toString(), QStringLiteral("贯穿之枪"));
        QCOMPARE(dash.value(QStringLiteral("rank")).toInt(), 2);
        QVERIFY(dash.value(QStringLiteral("unlocked")).toBool());
        QVERIFY(dash.value(QStringLiteral("evolved")).toBool());
    }

    void explosionEvolutionIsVisibleInHudSnapshot()
    {
        GameWorld world(20, 20);
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        world.evolveForTesting(EvolutionId::ArtIsExplosion);

        const QVariantMap status = SnapshotMapper::skillStatus(world);
        QVERIFY(status.value(QStringLiteral("advancedExplosion")).toBool());
        QCOMPARE(status.value(QStringLiteral("explosionName")).toString(),
                 QStringLiteral("爆炸就是艺术"));
        const QVariantList talents = status.value(QStringLiteral("talents")).toList();
        const auto explosion = std::find_if(talents.begin(), talents.end(), [](const QVariant &value) {
            return value.toMap().value(QStringLiteral("key")).toString() == QStringLiteral("explosion");
        });
        QVERIFY(explosion != talents.end());
        QVERIFY(explosion->toMap().value(QStringLiteral("evolved")).toBool());
        QCOMPARE(explosion->toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("爆炸就是艺术"));

        world.setPlayerPosition({10, 10});
        QVERIFY(world.tryPlayerExplosion());
        const QVariantMap cast = SnapshotMapper::flashBombCastEvent(world);
        QVERIFY(cast.value(QStringLiteral("evolved")).toBool());
        const QVariantList centers = cast.value(QStringLiteral("centers")).toList();
        QCOMPARE(centers.size(), 5);
        const std::array<Point, 5> expected{
            Point{10, 10}, Point{12, 10}, Point{8, 10}, Point{10, 12}, Point{10, 8}
        };
        for (int i = 0; i < centers.size(); ++i) {
            const QVariantMap center = centers[i].toMap();
            QCOMPARE(center.value(QStringLiteral("worldX")).toInt(), expected[i].x);
            QCOMPARE(center.value(QStringLiteral("worldY")).toInt(), expected[i].y);
        }
        world.tick(650);
        const QVariantMap detonation = SnapshotMapper::flashBombDetonationEvent(world);
        QCOMPARE(detonation.value(QStringLiteral("centers")).toList(), centers);
    }

    void evolvedFlashBombPresentationKeepsCenterAndThrowsFourDirections()
    {
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        const QString art = readProjectSource(QStringLiteral("src/view/BattleArt.js"));
        QVERIFY(scene.contains(QStringLiteral("stationary: f === 0")));
        QVERIFY(scene.contains(QStringLiteral("for (let f = 0; f < flashCenters.length; ++f)")));
        QVERIFY(art.contains(QStringLiteral("bomb.stationary === true")));
        QVERIFY(art.contains(QStringLiteral("if (!stationary)")));
    }

    void bossUsesNativeSlimeFramesAndIndependentSeismicWave()
    {
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        const QString art = readProjectSource(QStringLiteral("src/view/BattleArt.js"));
        const QString main = readProjectSource(QStringLiteral("src/view/Main.qml"));
        QVERIFY(scene.contains(QStringLiteral("const bossUnit = unit.type === \"boss\"")));
        QVERIFY(scene.contains(QStringLiteral("bossUnit ? footprint : 1")));
        QVERIFY(scene.contains(QStringLiteral("sourceHeight === 160 ? 2.0 : 1.6")));
        QVERIFY(scene.contains(QStringLiteral(
            "const bossScale = isBoss ? footprint * 1.30 : 1")));
        QVERIFY(scene.contains(QStringLiteral("Math.floor(footprint / 2)")));
        QVERIFY(scene.contains(QStringLiteral("stoneBreakBoulderSource")));
        QVERIFY(!scene.contains(QStringLiteral("精英 Lv.")));
        QVERIFY(scene.contains(QStringLiteral("drawBossSeismicWave")));
        QVERIFY(art.contains(QStringLiteral("function drawBossSeismicWave")));
        QVERIFY(art.contains(QStringLiteral("var fieldRadius = size * (radius + 0.48)")));
        QVERIFY(main.contains(QStringLiteral("bossSlime = unit.type === \"boss\"")));
        QCOMPARE(BalanceConfig::bossSize, 3);
    }

    void rightDashKeepsAStableCharacterScale()
    {
        const QString scene = readProjectSource(QStringLiteral("src/view/GameScene.qml"));
        QVERIFY(!scene.contains(QStringLiteral(
            "[0.995, 0.995, 1.035, 1.045, 0.995, 0.995]")));
    }

    void difficultyDamageMultiplierAndExplosionPresentationMatchRuntimeMeaning()
    {
        const QString menu = readProjectSource(
            QStringLiteral("src/view/components/StartMenu.qml"));
        const QString art = readProjectSource(QStringLiteral("src/view/BattleArt.js"));
        QVERIFY(menu.contains(QStringLiteral("玩家造成伤害倍率：")));
        QVERIFY(!menu.contains(QStringLiteral("受到伤害倍率：")));

        const qsizetype batchStart = art.indexOf(
            QStringLiteral("function drawManhattanDetonationBatch"));
        const qsizetype batchEnd = art.indexOf(
            QStringLiteral("function drawBossEntry"), batchStart);
        QVERIFY(batchStart >= 0);
        QVERIFY(batchEnd > batchStart);
        const QString batch = art.mid(batchStart, batchEnd - batchStart);
        QVERIFY(batch.contains(QStringLiteral("Math.min(centers.length, 5)")));
        QVERIFY(!batch.contains(QStringLiteral("appendManhattanCellsUnsafe")));
    }

    void bossSnapshotPublishesHudTimingMetadata()
    {
        GameWorld world(30, 30);
        world.addBossForTesting({10, 10}, BalanceConfig::level50BossHp);
        const QVariantMap boss = SnapshotMapper::activeBoss(world);
        QCOMPARE(boss.value(QStringLiteral("name")).toString(), QStringLiteral("冰海巨型史莱姆"));
        QVERIFY(boss.value(QStringLiteral("level")).toInt() > 0);
        QVERIFY(boss.value(QStringLiteral("areaCooldownMs")).toInt() > 0);
        QVERIFY(boss.contains(QStringLiteral("areaCooldownRemainingMs")));
        QVERIFY(boss.contains(QStringLiteral("areaWindupRemainingMs")));
    }

    void skillCardOverlayUsesIceSeaDrawPresentation()
    {
        const QString overlay = readProjectSource(
            QStringLiteral("src/view/components/SkillCardOverlay.qml"));
        const QString card = readProjectSource(
            QStringLiteral("src/view/components/IceSkillCard.qml"));
        QVERIFY2(!overlay.isEmpty(), "SkillCardOverlay.qml should be readable");
        QVERIFY2(!card.isEmpty(), "IceSkillCard.qml should be readable");
        QVERIFY(overlay.contains(QStringLiteral("战术模块选择")));
        QVERIFY(overlay.contains(QStringLiteral("IceSkillCard")));
        QVERIFY(overlay.contains(QStringLiteral("selectionPhase")));
        QVERIFY(card.contains(QStringLiteral("Rotation")));
        QVERIFY(card.contains(QStringLiteral("cardData.tierLabel")));
        QVERIFY(card.contains(QStringLiteral("hoverShine")));
        QVERIFY(card.contains(QStringLiteral("surfaceFor")));
        QVERIFY(card.contains(QStringLiteral("secondaryFor")));
        QVERIFY(card.contains(QStringLiteral("#FF7198")));
        QVERIFY(card.contains(QStringLiteral("#E2C66F")));
        QVERIFY(card.contains(QStringLiteral("#62E6A7")));
        QVERIFY(card.contains(QStringLiteral("#FF965C")));
        QVERIFY(card.contains(QStringLiteral("cardData.isEvolution")));
        QVERIFY(card.contains(QStringLiteral("#D9B866")));
        QVERIFY(card.contains(QStringLiteral("#EAF4FA")));
        QVERIFY(card.contains(QStringLiteral("#2D2A22")));
        QVERIFY(card.contains(QStringLiteral("id: cardScanLine")));
        QVERIFY(!overlay.contains(QStringLiteral("id: scanLine")));
        QVERIFY(!card.contains(QStringLiteral("card.cardIndex * 130")));
        QVERIFY(!card.contains(QStringLiteral("\"0\" + (card.cardIndex + 1)")));
        QVERIFY(!card.contains(QStringLiteral("+ \"  选择\"")));
    }

    void controllerExposesPlayerHudValues()
    {
        GameController controller(0xC0FFEEu);
        QCOMPARE(controller.playerHp(), 300);
        QCOMPARE(controller.playerMaxHp(), 300);
        QCOMPARE(controller.playerTokens(), 0);
        QCOMPARE(controller.playerDeathCount(), 0);
        QVERIFY(!controller.victory());
        QCOMPARE(controller.experienceMultiplier(), 1.0);
        QCOMPARE(controller.damageMultiplier(), 1.0);
    }

    void startingNewGameCanSkipOpeningDraws()
    {
        GameController controller(0xC0FFEEu);
        controller.startNewGame(1.0, 0);

        QVERIFY(!controller.upgradeChoicePending());
        QVERIFY(controller.skillUpgradeOptions().isEmpty());
    }

    void startingNewGameResetsRunAndAppliesExperienceMultiplier()
    {
        GameController controller(0xC0FFEEu);
        const int openingCardId = controller.skillUpgradeOptions().front().toMap().value("id").toInt();
        controller.chooseSkillUpgrade(openingCardId);
        controller.update(500);
        controller.startNewGame(2.5, 4, 1.35);

        QCOMPARE(controller.playerLevel(), 1);
        QCOMPARE(controller.score(), qint64(0));
        QCOMPARE(controller.playerDeathCount(), 0);
        QCOMPARE(controller.elapsedMs(), 0);
        QCOMPARE(controller.experienceMultiplier(), 2.5);
        QCOMPARE(controller.damageMultiplier(), 1.35);
        QVERIFY(!controller.victory());
        QVERIFY(controller.upgradeChoicePending());
        int openingDraws = 0;
        while (controller.upgradeChoicePending()) {
            const int optionId = controller.skillUpgradeOptions().front().toMap().value("id").toInt();
            QVERIFY(controller.chooseSkillUpgrade(optionId));
            ++openingDraws;
        }
        QCOMPARE(openingDraws, 4);
        QVERIFY(controller.topScores().size() <= 3);
    }

    void controllerMovesPlayerAndUpdatesCamera()
    {
        GameController controller(0xC0FFEEu);
        const int openingCardId = controller.skillUpgradeOptions().front().toMap().value("id").toInt();
        controller.chooseSkillUpgrade(openingCardId);
        const int beforeX = controller.cameraX();
        controller.moveRight();
        controller.update(400);
        controller.moveRight();
        QVERIFY(controller.cameraX() > beforeX);
    }

    void controllerSeedsReducedInitialEnemyCount()
    {
        GameController controller(0xC0FFEEu);
        int enemyCount = 0;
        for (const QVariant &entry : controller.visibleUnits()) {
            if (entry.toMap().value("type").toString() == "enemy") {
                ++enemyCount;
            }
        }
        QCOMPARE(enemyCount, 20);
    }

    void controllerUsesLowerStoneDensityNearSpawn()
    {
        GameController controller(0xC0FFEEu);
        int stoneCount = 0;
        for (const QVariant &entry : controller.visibleTiles(31, 21)) {
            if (entry.toMap().value("type").toString() == "stone") {
                ++stoneCount;
            }
        }
        QVERIFY(stoneCount < 70);
    }

    void mapGenerationIsSeededButNotPatternLocked()
    {
        GameController first(1234);
        GameController sameSeed(1234);
        GameController differentSeed(5678);
        const QVariantList firstTiles = first.visibleTiles(31, 21);
        QCOMPARE(firstTiles, sameSeed.visibleTiles(31, 21));
        QVERIFY(firstTiles != differentSeed.visibleTiles(31, 21));
    }

    void controllerSnapshotsExposeWorldCoordinatesForAnimation()
    {
        GameController controller(0xC0FFEEu);
        const QVariantMap tile = controller.visibleTiles(1, 1).front().toMap();
        QVERIFY(tile.contains("worldX"));
        QVERIFY(tile.contains("worldY"));
        const QVariantMap unit = controller.visibleUnits().front().toMap();
        QVERIFY(unit.contains("id"));
        QVERIFY(unit.contains("worldX"));
        QVERIFY(unit.contains("worldY"));
    }

    void controllerCanFetchTilesAroundRenderedCamera()
    {
        GameController controller(0xC0FFEEu);
        const QVariantMap centered = controller.visibleTilesAt(12, 34, 1, 1).front().toMap();
        QCOMPARE(centered.value("worldX").toInt(), 12);
        QCOMPARE(centered.value("worldY").toInt(), 34);
    }

    void controllerExposesLatestCombatEventForAttackAnimation()
    {
        GameController controller(0xC0FFEEu);
        QVERIFY(controller.lastCombatEvent().isEmpty());
        QVERIFY(controller.lastDeathEvent().isEmpty());

        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        const CombatEvent event = *world.lastCombatEvent();
        QCOMPARE(event.sequence, 1);
        QCOMPARE(event.direction, Direction::Right);
    }

    void mapperExposesRetributionOnlyWhenTheBlockTriggers()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int attackerId = world.addEnemy({3, 2});
        QVERIFY(SnapshotMapper::retributionEvent(world).isEmpty());

        world.damagePlayerForTesting(attackerId, 10);
        const QVariantMap event = SnapshotMapper::retributionEvent(world);
        QCOMPARE(event.value("sequence").toInt(), 1);
        QCOMPARE(event.value("attackerId").toInt(), attackerId);
        QCOMPARE(event.value("playerWorldX").toInt(), world.player().position.x);
        QCOMPARE(event.value("attackerWorldX").toInt(), 3);

        world.damagePlayerForTesting(attackerId, 10);
        QCOMPARE(SnapshotMapper::retributionEvent(world).value("sequence").toInt(), 1);
    }

    void mapperExposesFlashBombCastAndDetonationEvents()
    {
        GameWorld world(20, 20);
        world.setPlayerPosition({10, 10});
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);

        QVERIFY(SnapshotMapper::flashBombCastEvent(world).isEmpty());
        QVERIFY(SnapshotMapper::flashBombDetonationEvent(world).isEmpty());
        QVERIFY(world.tryPlayerExplosion());

        const QVariantMap cast = SnapshotMapper::flashBombCastEvent(world);
        QCOMPARE(cast.value("sequence").toInt(), 1);
        QCOMPARE(cast.value("objectId").toInt(), 1);
        QCOMPARE(cast.value("originWorldX").toInt(), 10);
        QCOMPARE(cast.value("originWorldY").toInt(), 10);
        QCOMPARE(cast.value("range").toInt(), 1);
        QVERIFY(!cast.value("evolved").toBool());
        QCOMPARE(cast.value("fuseMs").toInt(), 650);
        QCOMPARE(cast.value("centers").toList().size(), 1);

        world.tick(650);
        const QVariantMap detonation = SnapshotMapper::flashBombDetonationEvent(world);
        QCOMPARE(detonation.value("sequence").toInt(), 1);
        QCOMPARE(detonation.value("objectId").toInt(), cast.value("objectId").toInt());
        QCOMPARE(detonation.value("centers").toList(), cast.value("centers").toList());
        QCOMPARE(detonation.value("range").toInt(), cast.value("range").toInt());
    }

    void controllerExposesProgressionAndSkillStatus()
    {
        GameController controller(0xC0FFEEu);
        QCOMPARE(controller.playerLevel(), 1);
        QCOMPARE(controller.playerExperience(), 0);
        QVERIFY(controller.playerExperienceToNextLevel() > 0);
        QVERIFY(!controller.playerDead());
        QVERIFY(controller.upgradeChoicePending());
        QCOMPARE(controller.skillUpgradeOptions().size(), 3);
        const QVariantMap status = controller.skillStatus();
        QVERIFY(status.value("dashCooldownMs").toInt() > 0);
        QVERIFY(status.value("explosionCooldownMs").toInt() > 0);
        QVERIFY(status.value("retributionCooldownMs").toInt() > 0);
        QCOMPARE(status.value("retributionCooldownRemainingMs").toInt(), 0);
        QVERIFY(!status.value("retributionReady").toBool());
    }

    void controllerPublishesScoreAndBossSnapshots()
    {
        GameController controller(42u);
        QVERIFY(controller.metaObject()->indexOfProperty("score") >= 0);

        GameWorld world(30, 30);
        world.addAllyForTesting({5, 5});
        world.addBossForTesting({10, 10}, 1000);
        const QVariantList units = SnapshotMapper::visibleUnits(world, 15, 15);
        bool allyFound = false;
        bool bossFound = false;
        for (const QVariant &entry : units) {
            const QVariantMap unit = entry.toMap();
            if (unit.value("type") == "ally") allyFound = unit.value("faction") == "player";
            if (unit.value("type") == "boss")
                bossFound = unit.value("footprintSize").toInt() == BalanceConfig::bossSize;
        }
        QVERIFY(allyFound);
        QVERIFY(bossFound);
        QCOMPARE(SnapshotMapper::activeBoss(world).value("maxHp").toInt(), 1000);
    }

    void mapperPublishesEvolutionNamesAndWarnings()
    {
        GameWorld world(30, 30);
        world.evolveForTesting(EvolutionId::PiercingLance);
        const int id = world.addBossForTesting({10, 10}, 1000);
        world.startBossAreaForTesting(id);
        QCOMPARE(SnapshotMapper::skillStatus(world).value("dashName").toString(), QString("贯穿之枪"));
        const QVariantList warnings = SnapshotMapper::bossAttackTelegraphs(world);
        QCOMPARE(warnings.size(), 1);
        const QVariantMap warning = warnings.front().toMap();
        QCOMPARE(warning.value(QStringLiteral("footprintSize")).toInt(), BalanceConfig::bossSize);
        QCOMPARE(warning.value(QStringLiteral("radius")).toInt(), BalanceConfig::bossAreaRadius);
        QCOMPARE(warning.value(QStringLiteral("durationMs")).toInt(), BalanceConfig::bossAreaWindupMs);
    }
};

QTEST_MAIN(GameControllerTest)
#include "tst_gamecontroller.moc"
