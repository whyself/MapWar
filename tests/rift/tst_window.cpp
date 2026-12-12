#include <QtTest/QtTest>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include "rift/Arena.h"
#include "audio/Audio.h"
#include "Pilot.h"
using namespace rift;
class RiftWindowTests : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    void snap(QQuickWindow *w, QString name)
    {
        QTest::qWait(80);
        auto shot = w->grabWindow();
        QVERIFY(!shot.isNull());
        if (qEnvironmentVariableIsSet("MAPWAR_CAPTURES"))
            QVERIFY(shot.save(qEnvironmentVariable("MAPWAR_CAPTURES") + "/" + name + ".png"));
    }
  private slots:
    void initTestCase()
    {
        QVERIFY(dir.isValid());
        QCoreApplication::setOrganizationName("MapWar");
        QCoreApplication::setApplicationName("RiftViewTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        qmlRegisterType<Arena>("MapWar.Rift", 1, 0, "Arena");
    }
    void simultaneousCuesLeaveRoomForMusic()
    {
        Synth synth;
        short samples[1024];
        synth.render(samples, 512, 2, 0, 1., ~0u);
        synth.render(samples, 512, 2, 0, 1., ~0u);
        synth.render(samples, 512, 2, .7, 0, 0);
        QVERIFY(*std::max_element(samples, samples + 1024) > 100);
    }
    void keysAndClicks()
    {
        Audio audio(false);
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("audio", &audio);
        engine.load(QUrl("qrc:/MapWar/rift/Main.qml"));
        QVERIFY(!engine.rootObjects().empty());
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
        w->resize(1120, 630);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        auto *arena = w->findChild<Arena *>("arena");
        QVERIFY(arena);
        auto &g = arena->state();
        auto key = [&](Qt::Key k) { QTest::keyClick(w, k); };
        auto click = [&](int x, int y) {
            QTest::mouseClick(w, Qt::LeftButton, Qt::NoModifier, QPoint(x * 7 / 8, y * 7 / 8));
        };
        auto page = [&]() { return w->property("page").toString(); };
        QCOMPARE(page(), "menu");
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QCOMPARE(page(), "guide");
        snap(w, "guide");
        key(Qt::Key_Escape);
        key(Qt::Key_Up);
        key(Qt::Key_Return);
        QCOMPARE(page(), "paths");
        click(486, 591);
        click(630, 270);
        QCOMPARE(page(), "fight");
        QCOMPARE(g.path, Path::Stars);
        QCOMPARE(g.difficulty, 0);
        QTest::keyPress(w, Qt::Key_D);
        QTRY_VERIFY(g.player.x > 630);
        QTest::keyRelease(w, Qt::Key_D);
        key(Qt::Key_Space);
        key(Qt::Key_E);
        QTRY_VERIFY(g.dashes == 1 && g.skillCd > 0);
        QSignalSpy fps(w, &QQuickWindow::frameSwapped);
        QElapsedTimer watch;
        watch.start();
        QTest::qWait(1200);
        qInfo() << "opening fps" << fps.count() * 1000. / watch.elapsed();
        QVERIFY(fps.count() > 5);
        click(1176, 42);
        QCOMPARE(page(), "pause");
        double paused = g.stats.time;
        snap(w, "pause");
        QCOMPARE(g.stats.time, paused);
        key(Qt::Key_Escape);
        QCOMPARE(page(), "fight");
        w->setProperty("scripted", true);
        arena->begin(1, 0, 137);
        for (int i = 0; i < 750 && g.phase == Phase::Fight; ++i)
            arena->advance(1. / 30, pilot::play(g, 2));
        QCOMPARE(page(), "reward");
        key(Qt::Key_R);
        QCOMPARE(g.redraws, 1);
        key(Qt::Key_F);
        QVERIFY(w->property("wager").toBool());
        key(Qt::Key_1);
        QCOMPARE(page(), "fight");
        QCOMPARE(g.room, 2);
        QVERIFY(g.risk);
        for (int i = 0; i < 800 && g.phase == Phase::Fight; ++i)
            arena->advance(1. / 30, pilot::play(g, 2));
        QCOMPARE(page(), "reward");
        QCOMPARE(g.remainingRewards, 2);
        snap(w, "double");
        click(628, 275);
        QCOMPARE(g.remainingRewards, 1);
        QCOMPARE(page(), "reward");
        key(Qt::Key_3);
        QCOMPARE(g.room, 3);
        QCOMPARE(page(), "fight");
        for (int i = 0; i < 9000 && g.phase != Phase::Fallen && g.phase != Phase::Victory; i++)
        {
            if (g.phase == Phase::Reward)
                key(Qt::Key(Qt::Key_1 + pilot::pick(g)));
            arena->advance(1. / 30, pilot::play(g, 2));
        }
        QCOMPARE(page(), "end");
        QCOMPARE(g.phase, Phase::Victory);
        auto seed = g.seed;
        snap(w, "victory");
        QTest::qWait(280);
        key(Qt::Key_Return);
        QCOMPARE(g.seed, seed);
        QCOMPARE(g.room, 1);
        QCOMPARE(page(), "fight");
        for (int i = 0; i < 6000 && g.phase != Phase::Fallen; i++)
        {
            if (g.phase == Phase::Reward)
                key(Qt::Key_1);
            arena->advance(.05, {});
        }
        QCOMPARE(page(), "end");
        QCOMPARE(g.phase, Phase::Fallen);
        snap(w, "defeat");
        key(Qt::Key_Escape);
        QCOMPARE(page(), "menu");
        key(Qt::Key_Down);
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QCOMPARE(page(), "settings");
        snap(w, "settings");
        key(Qt::Key_Escape);
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QCOMPARE(page(), "scores");
        snap(w, "scores");
    }
    void framePartition()
    {
        Arena a, b;
        a.begin(2, 1, 137);
        b.begin(2, 1, 137);
        for (int i = 0; i < 30; i++)
            a.frame(1. / 30, 1, 0);
        for (int i = 0; i < 144; i++)
            b.frame(1. / 144, 1, 0);
        QCOMPARE(a.state().stats.time, b.state().stats.time);
        QCOMPARE(a.state().player.x, b.state().player.x);
        QCOMPARE(a.state().stats.kills, b.state().stats.kills);
    }
};
QTEST_MAIN(RiftWindowTests)
#include "tst_window.moc"
