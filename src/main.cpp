/**
 * 应用程序入口：创建 Qt GUI 应用、把 C++ 控制器暴露给 QML，并启动事件循环。
 */

#include <QGuiApplication>
#include <QByteArray>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

#include "controller/GameController.h"

int main(int argc, char *argv[])
{
    qputenv("QT_QUICK_CONTROLS_STYLE", QByteArrayLiteral("Basic"));
    QGuiApplication app(argc, argv);

    GameController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("gameController", &controller);
    engine.load(QUrl(QStringLiteral("qrc:/MapWar/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
