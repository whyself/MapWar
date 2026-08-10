/**
 * 网格坐标值对象，提供相等和排序辅助，地图与单位位置都使用它。
 */

#pragma once

struct Point
{
    int x = 0;
    int y = 0;

    friend bool operator==(const Point &left, const Point &right)
    {
        return left.x == right.x && left.y == right.y;
    }

    friend bool operator!=(const Point &left, const Point &right)
    {
        return !(left == right);
    }
};

inline Point operator+(const Point &left, const Point &right)
{
    return {left.x + right.x, left.y + right.y};
}
