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

signals:
    void stateChanged();

private:
    void act(Direction direction);
    void seedPrototypeWorld();

    GameWorld m_world;
};
