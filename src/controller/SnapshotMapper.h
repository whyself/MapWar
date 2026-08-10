/**
 * 声明 C++ 游戏对象到 QVariant 映射的边界，QML 只依赖这些列表和字典快照。
 */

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
    static QVariantList combatEventsSince(const GameWorld &world, int sequence);
    static QVariantMap dashEvent(const GameWorld &world);
    static QVariantMap deathEvent(const GameWorld &world);
    static QVariantMap retributionEvent(const GameWorld &world);
    static QVariantMap flashBombCastEvent(const GameWorld &world);
    static QVariantMap flashBombDetonationEvent(const GameWorld &world);
    static QVariantMap stoneBreakEvent(const GameWorld &world);
    static QVariantMap skillStatus(const GameWorld &world);
    static QVariantList skillCards(const GameWorld &world);
    static QVariantMap activeBoss(const GameWorld &world);
    static QVariantList bossAttackTelegraphs(const GameWorld &world);
    static QVariantMap bossArrivalEvent(const GameWorld &world);
    static QVariantMap bossLandingEvent(const GameWorld &world);
};
