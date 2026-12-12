#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "Arena.h"

#include "audio/Audio.h"

int main(int argc, char *argv[])
{
    qputenv("QT_QUICK_CONTROLS_STYLE", QByteArrayLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("MapWar");
    QCoreApplication::setApplicationName("MapWar");
    qmlRegisterType<Arena>("MapWar.Rift", 1, 0, "Arena");

    Audio audio;
    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("audio", &audio);
    engine.load(QUrl(QStringLiteral("qrc:/MapWar/rift/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
