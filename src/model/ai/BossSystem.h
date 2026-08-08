#pragma once

#include <vector>

#include "model/core/Point.h"

class BossSystem
{
public:
    static std::vector<Point> crossCells(Point center);
};
