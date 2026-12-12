/**
 * 实现 QML 门面：转发玩家操作、把模型数据转换为 QVariant 快照、发出 stateChanged，并持久化前三名通关记录。
 */

#include "GameController.h"

#include "SnapshotMapper.h"

#include <QRandomGenerator>
#include <QDateTime>
#include <QSettings>

#include <algorithm>

GameController::GameController(QObject *parent)
    : GameController(QRandomGenerator::global()->generate(), parent)
{
}

GameController::GameController(quint32 mapSeed, QObject *parent)
    : QObject(parent)
    , m_world(300, 300, mapSeed)
    , m_mapSeed(mapSeed)
{
    // 默认构造使用随机种子；带种子的构造用于测试和复现同一张地图。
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

int GameController::playerLevel() const
{
    return m_world.playerLevel();
}

int GameController::playerExperience() const
{
    return m_world.playerExperience();
}

int GameController::playerExperienceToNextLevel() const
{
    return m_world.playerExperienceToNextLevel();
}

bool GameController::playerDead() const
{
    return m_world.isPlayerDead();
}

bool GameController::upgradeChoicePending() const
{
    return m_world.isUpgradeChoicePending();
}

bool GameController::victory() const
{
    return m_world.isVictory();
}

double GameController::experienceMultiplier() const
{
    return m_world.experienceMultiplier();
}

double GameController::damageMultiplier() const
{
    return m_world.damageMultiplier();
}

int GameController::elapsedMs() const
{
    return m_world.elapsedMs();
}

QString GameController::victoryCompletedAt() const
{
    return m_victoryCompletedAt;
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
    // QML 的定时器只负责提供时间增量，所有模拟顺序由 GameWorld 决定。
    m_world.tick(deltaMs);
    recordVictoryIfNeeded();
    emit stateChanged();
}

QVariantList GameController::visibleTiles(int columns, int rows) const
{
    return SnapshotMapper::visibleTiles(m_world, cameraX(), cameraY(), columns, rows);
}

QVariantList GameController::visibleTilesAt(int cameraX, int cameraY, int columns, int rows) const
{
    return SnapshotMapper::visibleTiles(m_world, cameraX, cameraY, columns, rows);
}

qint64 GameController::score() const
{
    return static_cast<qint64>(m_world.score());
}

int GameController::playerDeathCount() const
{
    return m_world.playerDeathCount();
}

QVariantList GameController::visibleUnits() const
{
    return SnapshotMapper::visibleUnits(m_world, cameraX(), cameraY());
}

QVariantMap GameController::lastCombatEvent() const
{
    return SnapshotMapper::combatEvent(m_world);
}

QVariantList GameController::combatEventsSince(int sequence) const
{
    return SnapshotMapper::combatEventsSince(m_world, sequence);
}

QVariantMap GameController::lastDashEvent() const
{
    return SnapshotMapper::dashEvent(m_world);
}

QVariantMap GameController::lastDeathEvent() const
{
    return SnapshotMapper::deathEvent(m_world);
}

QVariantMap GameController::lastRetributionEvent() const
{
    return SnapshotMapper::retributionEvent(m_world);
}

QVariantMap GameController::lastFlashBombCastEvent() const
{
    return SnapshotMapper::flashBombCastEvent(m_world);
}

QVariantMap GameController::lastFlashBombDetonationEvent() const
{
    return SnapshotMapper::flashBombDetonationEvent(m_world);
}

int GameController::upgradeCost(const QString &type) const
{
    return m_world.upgradeCost(upgradeTypeFromString(type));
}

int GameController::upgradeLevel(const QString &type) const
{
    return m_world.upgradeLevel(upgradeTypeFromString(type));
}

bool GameController::upgrade(const QString &type)
{
    const bool upgraded = m_world.tryUpgrade(upgradeTypeFromString(type));
    if (upgraded) {
        emit stateChanged();
    }
    return upgraded;
}

QVariantList GameController::skillUpgradeOptions() const
{
    return SnapshotMapper::skillCards(m_world);
}

bool GameController::chooseSkillUpgrade(int optionId)
{
    const bool upgraded = m_world.chooseSkillUpgrade(optionId);
    if (upgraded) {
        emit stateChanged();
    }
    return upgraded;
}

bool GameController::skipSkillUpgrade()
{
    const bool skipped = m_world.skipSkillUpgrade();
    if (skipped) emit stateChanged();
    return skipped;
}

bool GameController::respawn()
{
    const bool respawned = m_world.respawnPlayer();
    if (respawned) emit stateChanged();
    return respawned;
}

QVariantMap GameController::skillStatus() const
{
    return SnapshotMapper::skillStatus(m_world);
}

QVariantMap GameController::activeBoss() const
{
    return SnapshotMapper::activeBoss(m_world);
}

QVariantList GameController::bossAttackTelegraphs() const
{
    return SnapshotMapper::bossAttackTelegraphs(m_world);
}

QVariantMap GameController::lastBossArrivalEvent() const
{
    return SnapshotMapper::bossArrivalEvent(m_world);
}

QVariantMap GameController::lastBossLandingEvent() const
{
    return SnapshotMapper::bossLandingEvent(m_world);
}

QVariantMap GameController::lastStoneBreakEvent() const
{
    return SnapshotMapper::stoneBreakEvent(m_world);
}

bool GameController::redraw()
{
    if(!m_world.redraw())return false;
    emit stateChanged();return true;
}

bool GameController::melee()
{
    if(!m_world.tryMelee())return false;
    recordVictoryIfNeeded();emit stateChanged();return true;
}

bool GameController::moonfall()
{
    if(!m_world.tryMoonfall())return false;
    recordVictoryIfNeeded();emit stateChanged();return true;
}

void GameController::startRun(double xp,int draws,double power,bool practice,bool repeatSeed)
{
    startSeededGame(repeatSeed?m_mapSeed:QRandomGenerator::global()->generate(),xp,draws,power);
    m_world.setPractice(practice);
    emit stateChanged();
}

bool GameController::explosion()
{
    const bool exploded = m_world.tryPlayerExplosion();
    recordVictoryIfNeeded();
    if (exploded) {
        emit stateChanged();
    }
    return exploded;
}

bool GameController::dashUp()
{
    return dash(Direction::Up);
}

bool GameController::dashDown()
{
    return dash(Direction::Down);
}

bool GameController::dashLeft()
{
    return dash(Direction::Left);
}

bool GameController::dashRight()
{
    return dash(Direction::Right);
}

void GameController::act(Direction direction)
{
    if (!m_world.tryPlayerAction(direction)) return;
    recordVictoryIfNeeded();
    emit stateChanged();
}

bool GameController::dash(Direction direction)
{
    const bool dashed = m_world.tryPlayerDash(direction);
    recordVictoryIfNeeded();
    if (dashed) {
        emit stateChanged();
    }
    return dashed;
}

void GameController::startNewGame(double experienceMultiplier)
{
    startNewGame(experienceMultiplier, 1, 1.0);
}

void GameController::startNewGame(double experienceMultiplier, int openingDrawCount)
{
    startNewGame(experienceMultiplier, openingDrawCount, 1.0);
}

void GameController::startNewGame(double experienceMultiplier, int openingDrawCount,
                                  double damageMultiplier)
{
    // 每局重新生成种子和世界，倍率属于本局配置，不污染上一局状态。
    startSeededGame(QRandomGenerator::global()->generate(), experienceMultiplier, openingDrawCount, damageMultiplier);
}

void GameController::startSeededGame(quint32 seed, double experienceMultiplier, int openingDrawCount,
                                     double damageMultiplier)
{
    m_mapSeed = seed;
    m_world = GameWorld(300, 300, m_mapSeed);
    m_world.setExperienceMultiplier(experienceMultiplier);
    m_world.setDamageMultiplier(damageMultiplier);
    m_victoryRecorded = false;
    m_victoryCompletedAt.clear();
    seedPrototypeWorld(openingDrawCount);
    emit stateChanged();
}

QVariantList GameController::topScores() const
{
    QSettings settings;
    QVariantList scores;
    const int count = settings.beginReadArray(QStringLiteral("topScores"));
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        QVariantMap item;
        item[QStringLiteral("completedAt")] = settings.value(QStringLiteral("completedAt")).toString();
        item[QStringLiteral("experienceMultiplier")] = settings.value(QStringLiteral("experienceMultiplier"), 1.0).toDouble();
        item[QStringLiteral("score")] = settings.value(QStringLiteral("score"), 0).toLongLong();
        item[QStringLiteral("clearTimeMs")] = settings.value(QStringLiteral("clearTimeMs"), 0).toInt();
        scores.append(item);
    }
    settings.endArray();
    return scores;
}

void GameController::recordVictoryIfNeeded()
{
    // 胜利状态可能在攻击、爆炸或 tick 中产生；用标记确保只写入一次记录。
    if (!m_world.isVictory() || m_victoryRecorded) return;
    m_victoryRecorded = true;
    m_victoryCompletedAt = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    if (m_world.night().revivals<0) return;

    QVariantList scores = topScores();
    QVariantMap current;
    current[QStringLiteral("completedAt")] = m_victoryCompletedAt;
    current[QStringLiteral("experienceMultiplier")] = m_world.experienceMultiplier();
    current[QStringLiteral("score")] = static_cast<qlonglong>(m_world.score());
    current[QStringLiteral("clearTimeMs")] = m_world.elapsedMs();
    scores.append(current);
    std::sort(scores.begin(), scores.end(), [](const QVariant &left, const QVariant &right) {
        const QVariantMap a = left.toMap();
        const QVariantMap b = right.toMap();
        const qlonglong aScore = a.value(QStringLiteral("score")).toLongLong();
        const qlonglong bScore = b.value(QStringLiteral("score")).toLongLong();
        if (aScore != bScore) return aScore > bScore;
        return a.value(QStringLiteral("clearTimeMs")).toInt()
            < b.value(QStringLiteral("clearTimeMs")).toInt();
    });
    while (scores.size() > 3) scores.removeLast();
    saveTopScores(scores);
}

void GameController::saveTopScores(const QVariantList &scores) const
{
    QSettings settings;
    settings.remove(QStringLiteral("topScores"));
    settings.beginWriteArray(QStringLiteral("topScores"));
    for (int i = 0; i < scores.size(); ++i) {
        settings.setArrayIndex(i);
        const QVariantMap item = scores.at(i).toMap();
        settings.setValue(QStringLiteral("completedAt"), item.value(QStringLiteral("completedAt")));
        settings.setValue(QStringLiteral("experienceMultiplier"), item.value(QStringLiteral("experienceMultiplier")));
        settings.setValue(QStringLiteral("score"), item.value(QStringLiteral("score")));
        settings.setValue(QStringLiteral("clearTimeMs"), item.value(QStringLiteral("clearTimeMs")));
    }
    settings.endArray();
    settings.sync();
}

UpgradeType GameController::upgradeTypeFromString(const QString &type)
{
    if (type == "attack") {
        return UpgradeType::AttackPower;
    }
    if (type == "maxHp") {
        return UpgradeType::MaxHp;
    }
    if (type == "attackSpeed") {
        return UpgradeType::AttackSpeed;
    }
    if (type == "moveSpeed") {
        return UpgradeType::MoveSpeed;
    }
    if (type == "lifeSteal") {
        return UpgradeType::LifeSteal;
    }
    return UpgradeType::DashCooldown;
}

void GameController::seedPrototypeWorld(int openingDrawCount)
{
    // 原型地图采用确定性伪随机石块，再清理出生点周围区域，最后创建初始遭遇。
    TileMap &map = m_world.map();
    QRandomGenerator random(m_mapSeed);
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            if (random.bounded(100) < 8) {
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

    m_world.initializeEncounter(openingDrawCount);
}
