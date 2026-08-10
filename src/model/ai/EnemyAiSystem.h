/**
 * 声明敌人的移动与攻击意图选择。占用判断通过回调传入，AI 不直接修改世界。
 */

#pragma once

#include <functional>

#include "model/core/TileMap.h"
#include "model/core/Unit.h"

class EnemyAiSystem
{
public:
    using OccupiedPredicate = std::function<bool(Point)>;

    static bool isAdjacent(Point a, Point b);
    static Point chooseGreedyStep(const Unit &enemy,
                                  const Unit &player,
                                  const TileMap &map,
                                  const OccupiedPredicate &isOccupied);
};
