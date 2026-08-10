/**
 * 为重生盟友选择较短的接近路径，同时避开其他单位，避免盟友互相堵塞。
 */

#include "AllyAiSystem.h"

#include <algorithm>
#include <array>
#include <cstdlib>

#include "model/core/Direction.h"

namespace {
int manhattan(Point a, Point b)
{
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}
}

Point AllyAiSystem::chooseStep(const Unit &ally, const Unit &target, const TileMap &map,
                               const std::function<bool(Point)> &isOccupied)
{
    std::array<Direction, 4> directions{
        Direction::Up, Direction::Down, Direction::Left, Direction::Right,
    };
    std::stable_sort(directions.begin(), directions.end(), [&](Direction left, Direction right) {
        return manhattan(ally.position + offsetFor(left), target.position)
            < manhattan(ally.position + offsetFor(right), target.position);
    });

    // 友方召唤物应主动绕过暂时被占用的最佳格子。敌方队列可以故意等待，
    // 但把同样规则用于盟友会让召唤物看起来随机卡在其他单位后面。
    for (Direction direction : directions) {
        const Point candidate = ally.position + offsetFor(direction);
        if (!map.isPassable(candidate) || isOccupied(candidate)) continue;
        return candidate;
    }
    return ally.position;
}
