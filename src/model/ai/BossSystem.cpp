#include "BossSystem.h"

#include "model/progression/BalanceConfig.h"

std::vector<Point> BossSystem::attackAreaCells(Point center)
{
    std::vector<Point> cells;
    const int radius = BalanceConfig::bossAreaRadius;
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            if (dx * dx + dy * dy <= radius * radius)
                cells.push_back({center.x + dx, center.y + dy});
        }
    }
    return cells;
}
