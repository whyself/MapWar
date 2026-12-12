#include "rift/Arena.h"
#include "audio/Audio.h"
#include "../tests/rift/Pilot.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QtTest/QtTest>
#include <QSettings>
int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    QGuiApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;
    QCoreApplication::setOrganizationName("MapWar");
    QCoreApplication::setApplicationName("Capture");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    qmlRegisterType<Arena>("MapWar.Rift", 1, 0, "Arena");
    Audio audio(false);
    Synth synth;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("audio", &audio);
    engine.load(QUrl("qrc:/MapWar/rift/Main.qml"));
    if (engine.rootObjects().empty())
        return 1;
    auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
    w->resize(1280, 720);
    w->setProperty("scripted", true);
    if (!QTest::qWaitForWindowExposed(w))
        return 1;
    Arena *field = w->findChild<Arena *>("arena");
    if (!field)
        return 2;
    bool stills = argc > 1;
    QProcess encoder;
    QFile pcm(dir.filePath("audio.raw"));
    if (!stills)
    {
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
        if (!encoder.waitForStarted() || !pcm.open(QIODevice::WriteOnly))
            return 3;
    }
    using namespace rift;
    const auto &g = field->state();
    auto tick = [&]() { field->advance(1. / 30, pilot::play(g, 2)); };
    auto select = [&](int i) { QTest::keyClick(w, Qt::Key(Qt::Key_1 + i)); };
    auto skip = [&](int room, bool reward) {
        for (int j = 0; j < 10000 && (g.room < room || (reward && g.phase == Phase::Fight)); ++j)
        {
            if (g.phase == Phase::Reward)
                select(pilot::pick(g));
            else if (g.phase == Phase::Fight)
                tick();
            else
                return false;
        }
        return g.room == room;
    };
    auto key = [&](Qt::Key k) { QTest::keyClick(w, k); };
    for (int i = 0; i < 900; i++)
    {
        if (i == 45)
            key(Qt::Key_Return);
        if (i == 110)
        {
            key(Qt::Key_1);
            field->begin(0, 1, 137);
        }
        if (i == 235 && !skip(1, true))
            return 5;
        if (i == 286)
            select(pilot::pick(g));
        if (i == 358 && !skip(3, false))
            return 6;
        if (i == 480 && !skip(3, true))
            return 7;
        if (i == 540)
        {
            select(0);
            if (!skip(5, false))
                return 8;
        }
        if (i == 655)
        {
            field->begin(1, 1, 137);
            if (!skip(6, false))
                return 9;
            for (int j = 0; j < 45; ++j)
                tick();
        }
        if (i == 762)
        {
            field->begin(2, 1, 137);
            if (!skip(9, false))
                return 10;
            for (int j = 0; j < 550 && g.boss() && g.boss()->hp / g.boss()->max > .28; ++j)
                tick();
        }
        if (i == 655 || i == 762 || i == 358 || i == 540)
        {
            short discard[2];
            audio.render(synth, discard, 1);
        }
        if (i == 899 && stills)
            qInfo() << "end" << int(g.phase) << g.room << g.stats.time << g.count(Gift::Mastery);
        if (i >= 110)
            tick();
        if (stills && i != 32 && i != 101 && i != 149 && i != 210 && i != 282 && i != 346 && i != 429 &&
            i != 536 && i != 619 && i != 744 && i != 819 && i != 884 && i != 899)
            continue;
        QTest::qWait(stills ? 350 : 4);
        auto shot = w->grabWindow().convertToFormat(QImage::Format_ARGB32);
        if (shot.size() != QSize(1280, 720))
            return 11;
        if (stills)
        {
            shot.save(QString("frame-%1.png").arg(i));
            continue;
        }
        encoder.write(reinterpret_cast<const char *>(shot.constBits()), shot.sizeInBytes());
        if (encoder.bytesToWrite() > 16 * 1024 * 1024)
            encoder.waitForBytesWritten();
        short samples[1470 * 2];
        audio.render(synth, samples, 1470);
        pcm.write(reinterpret_cast<const char *>(samples), sizeof(samples));
    }
    if (stills)
        return 0;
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
                                        "afade=t=out:st=29:d=1",
                                        "-movflags",
                                        "+faststart",
                                        "MapWar-Rift.mp4"});
}
