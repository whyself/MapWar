#pragma once

#include <QVariantList>
#include <QVariantMap>

class GameWorld;

class SnapshotMapper
{
public:
    static QVariantList visibleTiles(const GameWorld &world, int cameraX, int cameraY,
                                     int columns, int rows);
    static QVariantList visibleUnits(const GameWorld &world, int cameraX, int cameraY);
    static QVariantMap combatEvent(const GameWorld &world);
    static QVariantMap dashEvent(const GameWorld &world);
    static QVariantMap deathEvent(const GameWorld &world);
    static QVariantMap retributionEvent(const GameWorld &world);
    static QVariantMap skillStatus(const GameWorld &world);
    static QVariantList skillCards(const GameWorld &world);
    static QVariantMap activeBoss(const GameWorld &world);
    static QVariantList bossAttackTelegraphs(const GameWorld &world);
};
