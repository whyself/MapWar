#include "GameController.h"

#include <QVariantMap>

GameController::GameController(QObject *parent)
    : QObject(parent)
    , m_world(300, 300)
{
    seedPrototypeWorld();
}

int GameController::playerHp() const
{
    return m_world.player().hp;
}

int GameController::playerMaxHp() const
{
    return m_world.player().maxHp;
}

int GameController::playerTokens() const
{
    return m_world.tokens();
}

int GameController::cameraX() const
{
    return m_world.player().position.x;
}

int GameController::cameraY() const
{
    return m_world.player().position.y;
}

void GameController::moveUp()
{
    act(Direction::Up);
}

void GameController::moveDown()
{
    act(Direction::Down);
}

void GameController::moveLeft()
{
    act(Direction::Left);
}

void GameController::moveRight()
{
    act(Direction::Right);
}

void GameController::update(int deltaMs)
{
    m_world.tick(deltaMs);
    emit stateChanged();
}

QVariantList GameController::visibleTiles(int columns, int rows) const
{
    QVariantList tiles;
    if (columns <= 0 || rows <= 0) {
        return tiles;
    }

    const int startX = cameraX() - columns / 2;
    const int startY = cameraY() - rows / 2;

    for (int screenY = 0; screenY < rows; ++screenY) {
        for (int screenX = 0; screenX < columns; ++screenX) {
            const Point worldPoint{startX + screenX, startY + screenY};
            QVariantMap tile;
            tile["screenX"] = screenX;
            tile["screenY"] = screenY;
            tile["type"] = m_world.map().tileAt(worldPoint) == TileType::Floor ? "floor" : "stone";
            tiles.append(tile);
        }
    }

    return tiles;
}

QVariantList GameController::visibleUnits() const
{
    QVariantList units;
    const Point camera{cameraX(), cameraY()};

    QVariantMap player;
    player["type"] = "player";
    player["x"] = m_world.player().position.x - camera.x;
    player["y"] = m_world.player().position.y - camera.y;
    units.append(player);

    for (const Unit &enemy : m_world.enemies()) {
        QVariantMap unit;
        unit["type"] = "enemy";
        unit["x"] = enemy.position.x - camera.x;
        unit["y"] = enemy.position.y - camera.y;
        units.append(unit);
    }

    return units;
}

void GameController::act(Direction direction)
{
    m_world.tryPlayerAction(direction);
    emit stateChanged();
}

void GameController::seedPrototypeWorld()
{
    TileMap &map = m_world.map();
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            if ((x * 31 + y * 17) % 100 < 15) {
                map.setTile({x, y}, TileType::Stone);
            }
        }
    }

    const Point spawn = m_world.player().position;
    for (int y = spawn.y - 3; y <= spawn.y + 3; ++y) {
        for (int x = spawn.x - 3; x <= spawn.x + 3; ++x) {
            map.setTile({x, y}, TileType::Floor);
        }
    }

    m_world.addEnemy({spawn.x + 8, spawn.y});
    m_world.addEnemy({spawn.x - 6, spawn.y + 4});
    m_world.addEnemy({spawn.x + 5, spawn.y - 5});
}
