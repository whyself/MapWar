/**
 * 定义地块类型和网格 API。TileMap 只拥有地形，不拥有单位或占用信息。
 */

#pragma once

#include <vector>

#include "Point.h"

enum class TileType
{
    Floor,
    Stone
};

class TileMap
{
public:
    TileMap(int width, int height);

    int width() const;
    int height() const;
    bool inBounds(Point point) const;
    TileType tileAt(Point point) const;
    void setTile(Point point, TileType type);
    bool isPassable(Point point) const;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<TileType> m_tiles;
};
