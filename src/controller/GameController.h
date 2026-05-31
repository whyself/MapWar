#pragma once

#include <QObject>
#include <QVariantList>

#include "model/Direction.h"
#include "model/GameWorld.h"

class GameController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int playerHp READ playerHp NOTIFY stateChanged)
    Q_PROPERTY(int playerMaxHp READ playerMaxHp NOTIFY stateChanged)
    Q_PROPERTY(int playerTokens READ playerTokens NOTIFY stateChanged)
    Q_PROPERTY(int cameraX READ cameraX NOTIFY stateChanged)
    Q_PROPERTY(int cameraY READ cameraY NOTIFY stateChanged)

public:
    explicit GameController(QObject *parent = nullptr);
    explicit GameController(quint32 mapSeed, QObject *parent = nullptr);

    int playerHp() const;
    int playerMaxHp() const;
    int playerTokens() const;
    int cameraX() const;
    int cameraY() const;

    Q_INVOKABLE void moveUp();
    Q_INVOKABLE void moveDown();
    Q_INVOKABLE void moveLeft();
    Q_INVOKABLE void moveRight();
    Q_INVOKABLE void update(int deltaMs);
    Q_INVOKABLE QVariantList visibleTiles(int columns, int rows) const;
    Q_INVOKABLE QVariantList visibleUnits() const;
    Q_INVOKABLE QVariantMap lastCombatEvent() const;
    Q_INVOKABLE QVariantMap lastDashEvent() const;
    Q_INVOKABLE int upgradeCost(const QString &type) const;
    Q_INVOKABLE int upgradeLevel(const QString &type) const;
    Q_INVOKABLE bool upgrade(const QString &type);
    Q_INVOKABLE bool dashUp();
    Q_INVOKABLE bool dashDown();
    Q_INVOKABLE bool dashLeft();
    Q_INVOKABLE bool dashRight();

signals:
    void stateChanged();

private:
    void act(Direction direction);
    bool dash(Direction direction);
    void seedPrototypeWorld();
    static UpgradeType upgradeTypeFromString(const QString &type);

    GameWorld m_world;
    quint32 m_mapSeed = 0;
};
