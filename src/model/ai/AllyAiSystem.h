/**
 * 声明重生盟友朝目标跟随和攻击时的移动选择。
 */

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
