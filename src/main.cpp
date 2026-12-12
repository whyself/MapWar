#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "controller/GameController.h"
#include "view/BattleField.h"
#include "audio/Audio.h"

int main(int argc, char *argv[])
{
    qputenv("QT_QUICK_CONTROLS_STYLE", QByteArrayLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("MapWar");
    QCoreApplication::setApplicationName("MapWar");
    qmlRegisterType<BattleField>("MapWar.Scene", 1, 0, "BattleField");
    GameController controller;
    Audio audio;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("gameController", &controller);
    engine.rootContext()->setContextProperty("audio", &audio);
    engine.load(QUrl(QStringLiteral("qrc:/MapWar/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
