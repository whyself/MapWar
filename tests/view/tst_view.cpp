#include <QtTest/QtTest>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include "controller/GameController.h"
#include "view/BattleField.h"
#include "audio/Audio.h"

class ViewTests : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    void capture(QQuickWindow *w, const QString &name)
    {
        if (!qEnvironmentVariableIsSet("MAPWAR_CAPTURES"))
            return;
        QTest::qWait(120);
        auto image = w->grabWindow();
        QVERIFY(!image.isNull());
        QVERIFY(image.save(qEnvironmentVariable("MAPWAR_CAPTURES") + "/" + name + ".png"));
    }
  private slots:
    void initTestCase()
    {
        QVERIFY(dir.isValid());
        QCoreApplication::setOrganizationName("MapWar");
        QCoreApplication::setApplicationName("ViewTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        qmlRegisterType<BattleField>("MapWar.Scene", 1, 0, "BattleField");
    }
    void mixerHasIndependentBuses()
    {
        for (int mode = 0; mode < 3; ++mode)
        {
            Synth synth;
            short samples[1024];
            synth.render(samples, 512, mode, 0, 0, ~0u);
            for (auto x : samples)
                QCOMPARE(x, 0);
            synth.render(samples, 512, mode, 0, .5, 1u << Synth::Hit);
            QVERIFY(*std::max_element(samples, samples + 1024) > 500);
            synth.render(samples, 512, mode, .65, 0, 0);
            QVERIFY(*std::max_element(samples, samples + 1024) > 100);
        }
    }
    void continuousMotion_data()
    {
        QTest::addColumn<bool>("dense");
        QTest::newRow("opening") << false;
        QTest::newRow("crowd") << true;
    }
    void continuousMotion()
    {
        QFETCH(bool, dense);
        Audio audio(false);
        GameController game(42u);
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("gameController", &game);
        engine.rootContext()->setContextProperty("audio", &audio);
        engine.load(QUrl("qrc:/MapWar/Main.qml"));
        QVERIFY(!engine.rootObjects().empty());
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        w->resize(1280, 720);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTest::keyClick(w, Qt::Key_Return);
        QTest::keyClick(w, Qt::Key_1);
        QTest::keyClick(w, Qt::Key_2);
        const bool stress = dense && qEnvironmentVariableIsSet("MAPWAR_STRESS");
        if (dense)
        {
            game.startSeededGame(652, 1, 0, 1.6);
            w->findChild<BattleField *>("field")->sync(&game, 0, true, false);
            auto &world = const_cast<GameWorld &>(game.world());
            auto pos = world.player().position;
            for (int y = -5; y <= 5; ++y)
                for (int x = -9; x <= 9; ++x)
                {
                    const auto point = pos + Point{x, y};
                    if ((x + y) % 2 == 0 && std::abs(x) + std::abs(y) > 3 && !world.isOccupied(point) &&
                        world.map().isPassable(point))
                        world.addEnemy(point);
                }
            world.player().invulnerabilityRemainingMs = stress ? 30000 : 5000;
            if (stress)
            {
                world.unlockSkillForTesting(CardEffect::UnlockExplosion);
                world.unlockSkillForTesting(CardEffect::UnlockDash);
            }
            QVERIFY(world.enemies().size() > 70);
        }
        QTest::qWait(150);
        QElapsedTimer timer;
        timer.start();
        std::vector<double> deltas;
        std::vector<double> menuDeltas;
        QObject ticker;
        auto link = connect(
            w, &QQuickWindow::frameSwapped, &ticker,
            [&]() {
                auto &times = game.upgradeChoicePending() ? menuDeltas : deltas;
                times.push_back(timer.nsecsElapsed() / 1.e6);
                timer.restart();
            },
            Qt::QueuedConnection);
        int deckCount = 0;
        const int initialPopulation = int(game.world().enemies().size());
        for (int cycle = 0; cycle < (stress ? 7 : 1); ++cycle)
        {
            if (stress && cycle % 3 == 1)
                QTest::keyClick(w, Qt::Key_E);
            for (Qt::Key k : {Qt::Key_D, Qt::Key_W, Qt::Key_A, Qt::Key_S})
            {
                QTest::keyPress(w, k);
                QTest::qWait(460);
                QTest::keyRelease(w, k);
                if (game.upgradeChoicePending())
                {
                    QTest::keyClick(w, Qt::Key_1);
                    ++deckCount;
                }
            }
        }
        qInfo() << "population" << initialPopulation << "simulation ms" << game.elapsedMs() << "choices"
                << deckCount;
        QVERIFY(game.elapsedMs() > 0);
        if (stress)
        {
            QVERIFY(deckCount > 0);
            QVERIFY(game.elapsedMs() > 7000);
        }
        disconnect(link);
        QVERIFY(deltas.size() > 5);
        if (dense)
            capture(w, "crowd");
        std::sort(deltas.begin(), deltas.end());
        qInfo() << "card frames" << menuDeltas.size();
        qInfo() << "1280x720 frames" << deltas.size() << "p50 / p95 (ms)" << deltas[deltas.size() / 2]
                << deltas[deltas.size() * 95 / 100];
    }
    void pointerDeck_data()
    {
        QTest::addColumn<bool>("badge");
        QTest::newRow("bottom-number") << true;
        QTest::newRow("rapid-repeat") << false;
    }
    void pointerDeck()
    {
        QFETCH(bool, badge);
        Audio audio(false);
        GameController game(42u);
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("gameController", &game);
        engine.rootContext()->setContextProperty("audio", &audio);
        engine.load(QUrl("qrc:/MapWar/Main.qml"));
        QVERIFY(!engine.rootObjects().empty());
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        w->resize(1280, 720);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTest::keyClick(w, Qt::Key_Return);
        QTest::qWait(550);
        const auto chosen = game.world().pendingSkillOptions().front();
        auto pos = QPoint(312, badge ? 586 : 335);
        QTest::mouseClick(w, Qt::LeftButton, {}, pos);
        if (!badge)
        {
            QTest::qWait(60);
            QTest::mouseClick(w, Qt::LeftButton, {}, pos);
        }
        QCOMPARE(w->property("openingLeft").toInt(), 1);
        QVERIFY(game.upgradeChoicePending());
        QVERIFY(!game.chooseSkillUpgrade(chosen.id));
        const auto skills = game.world().skills();
        QCOMPARE(int(skills.dashUnlocked) + skills.explosionUnlocked + skills.lifestealUnlocked +
                     skills.poisonUnlocked + skills.retributionUnlocked,
                 1);
        QTest::qWait(450);
        QTest::mouseClick(w, Qt::LeftButton, {}, QPoint(640, 340));
        QVERIFY(!game.upgradeChoicePending());
    }

    void evolutionAndRelicSession()
    {
        Audio audio(false);
        GameController game(42u);
        QList<QQmlError> errors;
        QQmlApplicationEngine engine;
        connect(&engine, &QQmlEngine::warnings, this, [&](const auto &list) { errors.append(list); });
        engine.rootContext()->setContextProperty("gameController", &game);
        engine.rootContext()->setContextProperty("audio", &audio);
        engine.load(QUrl("qrc:/MapWar/Main.qml"));
        QVERIFY(!engine.rootObjects().empty());
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        w->resize(1280, 720);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        auto key = [&](Qt::Key k) { QTest::keyClick(w, k); };
        auto phase = [&]() { return w->property("phase").toString(); };
        auto *prefs = w->property("options").value<QObject *>();
        prefs->setProperty("draws", 2);
        prefs->setProperty("xp", 1.0);
        key(Qt::Key_Return);
        auto seed = w->property("seed");
        auto initial = game.skillUpgradeOptions();
        key(Qt::Key_R);
        QVERIFY(initial != game.skillUpgradeOptions());
        QCOMPARE(w->property("openingLeft").toInt(), 2);
        key(Qt::Key_1);
        key(Qt::Key_2);
        QCOMPARE(phase(), "battle");
        key(Qt::Key_Escape);
        key(Qt::Key_T);
        QCOMPARE(phase(), "cards");
        QCOMPARE(seed, w->property("seed"));
        QCOMPARE(initial, game.skillUpgradeOptions());
        game.startSeededGame(652u, 1., 2, 1.6);
        auto field = w->findChild<BattleField *>("field");
        QVERIFY(field);
        field->sync(&game, 0, true, false);
        auto &world = const_cast<GameWorld &>(game.world());
        auto sync = [&]() {
            game.update(0);
            QMetaObject::invokeMethod(w, "syncHud");
        };
        sync();
        auto pick = [&](CardEffect effect) {
            int i = 0;
            for (auto card : world.pendingSkillOptions())
            {
                if (card.relic == Relic::None && card.effect == effect)
                {
                    key(Qt::Key(Qt::Key_1 + i));
                    return true;
                }
                ++i;
            }
            return false;
        };
        QVERIFY(pick(CardEffect::UnlockDash));
        QVERIFY(pick(CardEffect::UnlockExplosion));
        QVERIFY(world.skills().dashUnlocked && world.skills().explosionUnlocked);
        auto advance = [&](int level) {
            for (int i = 0; i < 120 && game.playerLevel() < level; ++i)
            {
                if (game.upgradeChoicePending())
                    key(Qt::Key_1);
                else
                    world.addExperienceForTesting(game.playerExperienceToNextLevel() -
                                                  game.playerExperience());
                sync();
            }
            QCOMPARE(game.playerLevel(), level);
        };
        advance(5);
        QVERIFY(pick(CardEffect::UnlockPoison));
        advance(10);
        QCOMPARE(phase(), "cards");
        QTest::qWait(480);
        capture(w, "evolution");
        QTest::mouseClick(w, Qt::LeftButton, {}, QPoint(312, 324));
        QVERIFY(world.hasAdvancedDash());
        QCOMPARE(phase(), "battle");
        advance(15);
        QTest::qWait(460);
        capture(w, "pact");
        const int id = world.pendingSkillOptions().front().id;
        key(Qt::Key_R);
        QVERIFY(!game.chooseSkillUpgrade(id));
        key(Qt::Key_2);
        QCOMPARE(world.night().relics.size(), size_t(1));
        advance(30);
        QVERIFY(pick(CardEffect::EvolveArtIsExplosion));
        advance(60);
        QVERIFY(pick(CardEffect::EvolveReanimation));
        QVERIFY(world.hasAdvancedExplosion() && world.hasAdvancedDash() && world.skills().reanimation);
        advance(95);
        key(Qt::Key_2);
        QCOMPARE(world.night().relics.size(), size_t(5));
        key(Qt::Key_Escape);
        QCOMPARE(phase(), "pause");
        QTest::qWait(300);
        capture(w, "build");
        key(Qt::Key_Escape);
        const auto pos = world.player().position;
        int foe = world.addEnemy(pos + Point{0, -1});
        world.enemyByIdForTesting(foe).hp = 200000;
        QTest::keyPress(w, Qt::Key_J);
        QTRY_VERIFY_WITH_TIMEOUT(world.night().energy >= world.night().capacity(), 4500);
        QTest::keyRelease(w, Qt::Key_J);
        key(Qt::Key_Q);
        QVERIFY(world.night().energy < world.night().capacity());
        capture(w, "moonfall");
        key(Qt::Key_E);
        QVERIFY(world.lastFlashBombCastEvent().has_value());
        QCOMPARE(world.lastFlashBombCastEvent()->centers.size(), size_t(5));
        QTest::keyPress(w, Qt::Key_Space);
        key(Qt::Key_A);
        QTest::keyRelease(w, Qt::Key_Space);
        capture(w, "pierce");
        QVERIFY(world.lastDashEvent().has_value());
        QVERIFY(errors.empty());
        prefs->setProperty("xp", 4.0);
    }

    void playSession()
    {
        Audio audio(false);
        GameController game(333u);
        QQmlApplicationEngine engine;
        QList<QQmlError> errors;
        connect(&engine, &QQmlEngine::warnings, this,
                [&](const QList<QQmlError> &list) { errors.append(list); });
        engine.rootContext()->setContextProperty("gameController", &game);
        engine.rootContext()->setContextProperty("audio", &audio);
        engine.load(QUrl("qrc:/MapWar/Main.qml"));
        QVERIFY(!engine.rootObjects().empty());
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(w);
        w->resize(1280, 720);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        auto phase = [&]() { return w->property("phase").toString(); };
        auto key = [&](Qt::Key k) { QTest::keyClick(w, k); };
        auto *menu = w->findChild<QObject *>("menu");
        QVERIFY(menu);
        QCOMPARE(phase(), "menu");
        QTest::mouseMove(w, QPoint(303, 339));
        capture(w, "menu");
        key(Qt::Key_M);
        QVERIFY(w->property("options").value<QObject *>()->property("mute").toBool());
        key(Qt::Key_M);
        for (int i = 1; i <= 4; ++i)
        {
            key(Qt::Key_Down);
            key(Qt::Key_Return);
            QCOMPARE(menu->property("page").toInt(), i);
            capture(w, "page" + QString::number(i));
            key(Qt::Key_Escape);
        }
        for (int i = 0; i < 4; ++i)
            key(Qt::Key_Up);
        key(Qt::Key_Return);
        QCOMPARE(phase(), "cards");
        QTest::qWait(550);
        capture(w, "cards");
        key(Qt::Key_1);
        QCOMPARE(phase(), "cards");
        key(Qt::Key_2);
        QCOMPARE(phase(), "battle");
        QTest::qWait(280);
        QVERIFY(game.elapsedMs() > 0);
        auto &world = const_cast<GameWorld &>(game.world());
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.unlockSkillForTesting(CardEffect::UnlockExplosion);
        const int x = game.cameraX();
        key(Qt::Key_D);
        QCOMPARE(game.cameraX(), x + 1);
        key(Qt::Key_Escape);
        QCOMPARE(phase(), "pause");
        int pausedAt = game.elapsedMs();
        capture(w, "pause");
        QTest::qWait(70);
        QCOMPARE(game.elapsedMs(), pausedAt);
        key(Qt::Key_Escape);
        key(Qt::Key_Space);
        QVERIFY(game.lastDashEvent().empty());
        QTest::keyPress(w, Qt::Key_Space);
        key(Qt::Key_W);
        QTest::keyRelease(w, Qt::Key_Space);
        QVERIFY(!game.lastDashEvent().empty());
        QTRY_VERIFY(game.elapsedMs() > pausedAt + 275);
        key(Qt::Key_E);
        QVERIFY(!game.lastFlashBombCastEvent().empty());
        QTest::qWait(160);
        capture(w, "cast");
        QTRY_VERIFY(!game.lastFlashBombDetonationEvent().empty());
        QTest::qWait(1000);
        capture(w, "battle");
        while (game.upgradeChoicePending())
            key(Qt::Key_1);
        game.update(14000);
        QTRY_VERIFY(world.night().altar.remaining > 0);
        capture(w, "altar");
        world.player().poisonDps = 100000;
        world.player().poisonRemainingMs = 1800;

        QTRY_COMPARE(phase(), "death");
        capture(w, "death");
        key(Qt::Key_Return);
        QCOMPARE(game.playerHp(), game.playerMaxHp());
        world.player().poisonDps = 100000;
        world.player().poisonRemainingMs = 1800;
        QTRY_COMPARE(phase(), "death");
        QVERIFY(!world.canRevive());
        capture(w, "defeat");
        key(Qt::Key_H);
        QCOMPARE(phase(), "menu");
        menu->setProperty("cursor", 0);
        key(Qt::Key_Return);
        key(Qt::Key_1);
        key(Qt::Key_1);
        QCOMPARE(phase(), "battle");
        QCOMPARE(game.playerDeathCount(), 0);
        const auto spawn = world.player().position;
        int boss = world.addBossForTesting(spawn + Point{2, 0}, BalanceConfig::level50BossHp);
        world.startBossAreaForTesting(boss);
        QTest::qWait(130);
        capture(w, "boss");
        world.bossByIdForTesting(boss).hp = 1;
        key(Qt::Key_D);
        QVERIFY(world.bosses().empty());
        QVERIFY(!game.victory());
        boss = world.addBossForTesting(spawn + Point{2, 0}, BalanceConfig::level100BossHp);
        world.bossByIdForTesting(boss).hp = 1;
        QTest::qWait(320);
        capture(w, "king");
        QTest::qWait(50);
        key(Qt::Key_D);
        QTRY_COMPARE(phase(), "win");
        QTest::qWait(330);
        capture(w, "win");
        QCOMPARE(game.topScores().size(), 1);
        const auto leaderboard = game.topScores();
        game.startRun(1., 0, 1., true, false);
        auto finalBoss =
            world.addBossForTesting(world.player().position + Point{2, 0}, BalanceConfig::level100BossHp);
        world.bossByIdForTesting(finalBoss).hp = 1;
        game.moveRight();
        QVERIFY(game.victory());
        QCOMPARE(game.topScores(), leaderboard);
        key(Qt::Key_Return);
        QCOMPARE(phase(), "cards");
        w->resize(QSize(820, 550));
        QTest::qWait(530);
        capture(w, "small");
        QVERIFY(errors.empty());
    }
};
QTEST_MAIN(ViewTests)
#include "tst_view.moc"
