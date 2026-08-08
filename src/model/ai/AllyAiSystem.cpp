#include "AllyAiSystem.h"

#include "model/ai/EnemyAiSystem.h"

Point AllyAiSystem::chooseStep(const Unit &ally, const Unit &target, const TileMap &map,
                               const std::function<bool(Point)> &isOccupied)
{
    return EnemyAiSystem::chooseGreedyStep(ally, target, map, isOccupied);
}
