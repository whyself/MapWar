#include "TileMap.h"

TileMap::TileMap(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_tiles(static_cast<size_t>(width * height), TileType::Floor)
{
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
