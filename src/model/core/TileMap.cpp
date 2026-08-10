/**
 * 管理矩形网格，检查坐标范围并回答地块是否可通行；单位占用由 GameWorld 单独维护。
 */

#include "TileMap.h"

TileMap::TileMap(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }

    m_width = width;
    m_height = height;
    const auto tileCount = static_cast<size_t>(m_width) * static_cast<size_t>(m_height);
    m_tiles.assign(tileCount, TileType::Floor);
}

int TileMap::width() const
{
    return m_width;
}

int TileMap::height() const
{
    return m_height;
}

bool TileMap::inBounds(Point point) const
{
    return point.x >= 0 && point.y >= 0 && point.x < m_width && point.y < m_height;
}

TileType TileMap::tileAt(Point point) const
{
    if (!inBounds(point)) {
        return TileType::Stone;
    }
    return m_tiles[static_cast<size_t>(point.y * m_width + point.x)];
}

void TileMap::setTile(Point point, TileType type)
{
    if (!inBounds(point)) {
        return;
    }
    m_tiles[static_cast<size_t>(point.y * m_width + point.x)] = type;
}

bool TileMap::isPassable(Point point) const
{
    return tileAt(point) == TileType::Floor;
}
