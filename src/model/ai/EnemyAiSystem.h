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
