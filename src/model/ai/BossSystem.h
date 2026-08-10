/**
 * 声明 Boss 专用几何辅助，例如圆形范围预警区域。
 */

#pragma once

#include <vector>

#include "model/core/Point.h"

class BossSystem
{
public:
    static std::vector<Point> attackAreaCells(Point center);
};
