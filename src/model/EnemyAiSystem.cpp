#include "EnemyAiSystem.h"

#include <algorithm>
#include <array>
#include <cstdlib>

#include "Direction.h"

namespace {
int manhattan(Point a, Point b)
{
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}
}

bool EnemyAiSystem::isAdjacent(Point a, Point b)
{
    return manhattan(a, b) == 1;
}

Point EnemyAiSystem::chooseGreedyStep(const Unit &enemy,
                                      const Unit &player,
                                      const TileMap &map,
                                      const OccupiedPredicate &isOccupied)
{
    std::array<Direction, 4> directions = {
        Direction::Up,
        Direction::Down,
        Direction::Left,
        Direction::Right,
    };

    std::stable_sort(directions.begin(), directions.end(), [&](Direction left, Direction right) {
        const Point leftTarget = enemy.position + offsetFor(left);
        const Point rightTarget = enemy.position + offsetFor(right);
        return manhattan(leftTarget, player.position) < manhattan(rightTarget, player.position);
    });

    for (Direction direction : directions) {
        const Point chosen = enemy.position + offsetFor(direction);
        if (!map.isPassable(chosen)) {
            continue;
        }
        if (isOccupied(chosen)) {
            return enemy.position;
        }
        return chosen;
    }
    return enemy.position;
}
