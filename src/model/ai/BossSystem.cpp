#include "BossSystem.h"

#include <algorithm>

#include "model/progression/BalanceConfig.h"

std::vector<Point> BossSystem::crossCells(Point center)
{
    std::vector<Point> cells;
    for (int along = -BalanceConfig::bossCrossArmLength;
         along <= BalanceConfig::bossCrossArmLength; ++along) {
        for (int thick = -1; thick <= 1; ++thick) {
            cells.push_back({center.x + thick, center.y + along});
            cells.push_back({center.x + along, center.y + thick});
        }
    }
    std::sort(cells.begin(), cells.end(), [](Point a, Point b) {
        return a.y == b.y ? a.x < b.x : a.y < b.y;
    });
    cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
    return cells;
}
