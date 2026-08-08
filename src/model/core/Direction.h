#pragma once

#include "Point.h"

enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

inline Point offsetFor(Direction direction)
{
    switch (direction) {
    case Direction::Up:
        return {0, -1};
    case Direction::Down:
        return {0, 1};
    case Direction::Left:
        return {-1, 0};
    case Direction::Right:
        return {1, 0};
    }
    return {0, 0};
}
