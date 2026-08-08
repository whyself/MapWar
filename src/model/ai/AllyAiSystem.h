#pragma once

#include <functional>

#include "model/core/TileMap.h"
#include "model/core/Unit.h"

class AllyAiSystem
{
public:
    static Point chooseStep(const Unit &ally, const Unit &target, const TileMap &map,
                            const std::function<bool(Point)> &isOccupied);
};
