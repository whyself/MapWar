// Optional local capture. This is a scripted showcase, independent of player settings.
#include <QtTest/QtTest>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include "controller/GameController.h"
#include "view/BattleField.h"
#include "audio/Audio.h"

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
    QGuiApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;
    QCoreApplication::setOrganizationName("MapWar");
    QCoreApplication::setApplicationName("Capture");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    qmlRegisterType<BattleField>("MapWar.Scene", 1, 0, "BattleField");
    Audio audio(false);
    Synth synth;
    GameController game(652u);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("gameController", &game);
    engine.rootContext()->setContextProperty("audio", &audio);
    engine.load(QUrl("qrc:/MapWar/Main.qml"));
    if (engine.rootObjects().empty())
        return 1;
    auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
    w->resize(1280, 720);
    if (!QTest::qWaitForWindowExposed(w))
        return 1;
    auto &world = const_cast<GameWorld &>(game.world());
    QProcess encoder;
    encoder.setProcessChannelMode(QProcess::ForwardedChannels);
    encoder.start("ffmpeg", {"-v",       "error",
                             "-y",       "-f",
                             "rawvideo", "-pixel_format",
                             "bgra",     "-video_size",
                             "1280x720", "-framerate",
                             "30",       "-i",
                             "pipe:0",   "-pix_fmt",
                             "yuv420p",  "-c:v",
                             "libx264",  "-crf",
                             "17",       "-preset",
                             "veryfast", dir.filePath("film.mp4")});
    if (!encoder.waitForStarted())
        return 2;
    QFile pcm(dir.filePath("audio.raw"));
    if (!pcm.open(QIODevice::WriteOnly))
        return 2;
    const auto key = [&](Qt::Key k) { QTest::keyClick(w, k); };
    const auto pick = [&]() {
        for (auto desired :
             {CardEffect::UnlockExplosion, CardEffect::UnlockDash, CardEffect::UnlockLifesteal,
              CardEffect::UnlockPoison, CardEffect::UnlockRetribution, CardEffect::EvolveArtIsExplosion,
              CardEffect::EvolvePiercingLance, CardEffect::EvolveReanimation,
              CardEffect::IncreaseExplosionRange, CardEffect::ReduceExplosionCooldown})
        {
            int i = 0;
            for (auto &card : world.pendingSkillOptions())
            {
                if (card.effect == desired && card.selectable)
                {
                    key(Qt::Key(Qt::Key_1 + i));
                    return;
                }
                ++i;
            }
        }
        key(world.pendingSkillOptions().front().isEvolution ? Qt::Key_0 : Qt::Key_1);
    };
    auto advanceTo = [&](int level) {
        for (int j = 0; j < 150 && (game.playerLevel() < level || game.upgradeChoicePending()); ++j)
        {
            if (game.upgradeChoicePending())
                pick();
            else
            {
                world.addExperienceForTesting(
                    1 + (game.playerExperienceToNextLevel() - game.playerExperience()) / 4);
                game.update(0);
            }
        }
    };
    QElapsedTimer timer;
    timer.start();
    int chased = 0;
    for (int i = 0; i < 750; ++i)
    {
        if (i == 60)
        {
            key(Qt::Key_Return);
            game.startSeededGame(652u, 4, 2, 1.6);
            QMetaObject::invokeMethod(w, "syncHud");
            w->findChild<BattleField *>("field")->sync(&game, 0, true, false);
        }
        if (i == 112 || i == 147)
            pick();
        if (i > 147)
        {
            if (i == 253 || i == 321)
            {
                int target = i == 253 ? 10 : 15;
                advanceTo(target - 1);
                world.addExperienceForTesting(
                    1 + (game.playerExperienceToNextLevel() - game.playerExperience()) / 4);
                game.update(0);
                QMetaObject::invokeMethod(w, "syncHud");
            }
            if (i == 430)
                advanceTo(50);
            if (i == 593)
                advanceTo(100);
            const bool viewing = (i >= 253 && i < 308) || (i >= 321 && i < 384);
            if (!viewing)
            {
                if (game.upgradeChoicePending())
                    pick();
                if (game.playerDead())
                    key(Qt::Key_Return);
                if (i == 192)
                {
                    QTest::keyPress(w, Qt::Key_Space);
                    key(Qt::Key_D);
                    QTest::keyRelease(w, Qt::Key_Space);
                }
                if (auto landing = world.lastBossLandingEvent(); landing && chased != landing->sequence)
                {
                    chased = landing->sequence;
                    const auto pos = world.player().position;
                    const auto target = landing->position;
                    const int dx = target.x - pos.x, dy = target.y - pos.y;
                    if (std::max(std::abs(dx), std::abs(dy)) >= 8)
                    {
                        QTest::keyPress(w, Qt::Key_Space);
                        key(std::abs(dx) > std::abs(dy) ? (dx > 0 ? Qt::Key_D : Qt::Key_A)
                                                        : (dy > 0 ? Qt::Key_S : Qt::Key_W));
                        QTest::keyRelease(w, Qt::Key_Space);
                    }
                }
                if (world.night().energy == world.night().capacity() && i > 450 && i % 8 == 0)
                    key(Qt::Key_Q);
                if (i == 163 || i == 486 || i == 654)
                    key(Qt::Key_E);
                if (i % 4 == 0 && !world.isUpgradeChoicePending())
                {
                    const auto pos = world.player().position;
                    int cost = 500;
                    Point nearest = pos;
                    auto consider = [&](Point pt, int bias) {
                        int d = std::abs(pt.x - pos.x) + std::abs(pt.y - pos.y);
                        int score = d == 1 ? 0 : d + bias;
                        if (score < cost)
                        {
                            cost = score;
                            nearest = pt;
                        }
                    };
                    for (auto &b : world.bosses())
                        for (auto c : world.occupiedCells(b))
                            consider(c, b.level == 100 ? 0 : 4);
                    for (auto &e : world.enemies())
                        consider(e.position, 10);
                    if (cost < 500)
                        key(std::abs(nearest.x - pos.x) > std::abs(nearest.y - pos.y)
                                ? (nearest.x > pos.x ? Qt::Key_D : Qt::Key_A)
                                : (nearest.y > pos.y ? Qt::Key_S : Qt::Key_W));
                }
            }
        }
        QTest::qWait(std::max(1, (i + 1) * 1000 / 30 - int(timer.elapsed())));
        auto shot = w->grabWindow().convertToFormat(QImage::Format_ARGB32);
        if (shot.size() != QSize(1280, 720))
            return 3;
        encoder.write(reinterpret_cast<const char *>(shot.constBits()), shot.sizeInBytes());
        if (encoder.bytesToWrite() > 16 * 1024 * 1024)
            encoder.waitForBytesWritten();
        short samples[1470 * 2];
        audio.render(synth, samples, 1470);
        pcm.write(reinterpret_cast<const char *>(samples), sizeof(samples));
    }
    pcm.close();
    encoder.closeWriteChannel();
    if (!encoder.waitForFinished() || encoder.exitCode() != 0)
        return 4;
    return QProcess::execute("ffmpeg", {"-v",
                                        "error",
                                        "-y",
                                        "-i",
                                        dir.filePath("film.mp4"),
                                        "-f",
                                        "s16le",
                                        "-ar",
                                        "44100",
                                        "-ac",
                                        "2",
                                        "-i",
                                        pcm.fileName(),
                                        "-c:v",
                                        "copy",
                                        "-c:a",
                                        "aac",
                                        "-b:a",
                                        "192k",
                                        "-af",
                                        "afade=t=out:st=24:d=1",
                                        "-movflags",
                                        "+faststart",
                                        "MapWar-Night.mp4"});
}
