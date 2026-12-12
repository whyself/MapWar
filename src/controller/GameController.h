/**
 * 面向 Qt/QML 的游戏门面。QML 通过属性读取状态、通过可调用方法发出操作，真正的玩法状态仍由 GameWorld 持有。
 */

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include "model/core/Direction.h"
#include "model/world/GameWorld.h"

class GameController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int playerHp READ playerHp NOTIFY stateChanged)
    Q_PROPERTY(int playerMaxHp READ playerMaxHp NOTIFY stateChanged)
    Q_PROPERTY(int playerTokens READ playerTokens NOTIFY stateChanged)
    Q_PROPERTY(int playerLevel READ playerLevel NOTIFY stateChanged)
    Q_PROPERTY(int playerExperience READ playerExperience NOTIFY stateChanged)
    Q_PROPERTY(int playerExperienceToNextLevel READ playerExperienceToNextLevel NOTIFY stateChanged)
    Q_PROPERTY(qint64 score READ score NOTIFY stateChanged)
    Q_PROPERTY(int playerDeathCount READ playerDeathCount NOTIFY stateChanged)
    Q_PROPERTY(bool playerDead READ playerDead NOTIFY stateChanged)
    Q_PROPERTY(bool upgradeChoicePending READ upgradeChoicePending NOTIFY stateChanged)
    Q_PROPERTY(bool victory READ victory NOTIFY stateChanged)
    Q_PROPERTY(double experienceMultiplier READ experienceMultiplier NOTIFY stateChanged)
    Q_PROPERTY(double damageMultiplier READ damageMultiplier NOTIFY stateChanged)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY stateChanged)
    Q_PROPERTY(QString victoryCompletedAt READ victoryCompletedAt NOTIFY stateChanged)
    Q_PROPERTY(int cameraX READ cameraX NOTIFY stateChanged)
    Q_PROPERTY(int cameraY READ cameraY NOTIFY stateChanged)

public:
    explicit GameController(QObject *parent = nullptr);
    explicit GameController(quint32 mapSeed, QObject *parent = nullptr);

    const GameWorld &world() const { return m_world; }
    void startSeededGame(quint32 seed, double experienceMultiplier, int openingDrawCount, double damageMultiplier);
    int playerHp() const;
    int playerMaxHp() const;
    int playerTokens() const;
    int playerLevel() const;
    int playerExperience() const;
    int playerExperienceToNextLevel() const;
    qint64 score() const;
    int playerDeathCount() const;
    bool playerDead() const;
    bool upgradeChoicePending() const;
    bool victory() const;
    double experienceMultiplier() const;
    double damageMultiplier() const;
    int elapsedMs() const;
    QString victoryCompletedAt() const;
    int cameraX() const;
    int cameraY() const;

    Q_INVOKABLE void moveUp();
    Q_INVOKABLE void moveDown();
    Q_INVOKABLE void moveLeft();
    Q_INVOKABLE void moveRight();
    Q_INVOKABLE void update(int deltaMs);
    Q_INVOKABLE QVariantList visibleTiles(int columns, int rows) const;
    Q_INVOKABLE QVariantList visibleTilesAt(int cameraX, int cameraY, int columns, int rows) const;
    Q_INVOKABLE QVariantList visibleUnits() const;
    Q_INVOKABLE QVariantMap lastCombatEvent() const;
    Q_INVOKABLE QVariantList combatEventsSince(int sequence) const;
    Q_INVOKABLE QVariantMap lastDashEvent() const;
    Q_INVOKABLE QVariantMap lastDeathEvent() const;
    Q_INVOKABLE QVariantMap lastRetributionEvent() const;
    Q_INVOKABLE QVariantMap lastFlashBombCastEvent() const;
    Q_INVOKABLE QVariantMap lastFlashBombDetonationEvent() const;
    Q_INVOKABLE QVariantMap lastStoneBreakEvent() const;
    Q_INVOKABLE int upgradeCost(const QString &type) const;
    Q_INVOKABLE int upgradeLevel(const QString &type) const;
    Q_INVOKABLE bool upgrade(const QString &type);
    Q_INVOKABLE QVariantList skillUpgradeOptions() const;
    Q_INVOKABLE bool chooseSkillUpgrade(int optionId);
    Q_INVOKABLE bool skipSkillUpgrade();
    Q_INVOKABLE bool respawn();
    Q_INVOKABLE QVariantMap skillStatus() const;
    Q_INVOKABLE QVariantMap activeBoss() const;
    Q_INVOKABLE QVariantList bossAttackTelegraphs() const;
    Q_INVOKABLE QVariantMap lastBossArrivalEvent() const;
    Q_INVOKABLE QVariantMap lastBossLandingEvent() const;
    Q_INVOKABLE bool explosion();
    Q_INVOKABLE bool melee();
    Q_INVOKABLE bool moonfall();
    Q_INVOKABLE bool redraw();
    Q_INVOKABLE void startRun(double xp,int draws,double power,bool practice,bool repeatSeed);
    Q_INVOKABLE QString runSeed() const {return QString::number(m_mapSeed,16).rightJustified(8,'0').toUpper();}
    Q_INVOKABLE bool dashUp();
    Q_INVOKABLE bool dashDown();
    Q_INVOKABLE bool dashLeft();
    Q_INVOKABLE bool dashRight();
    Q_INVOKABLE void startNewGame(double experienceMultiplier);
    Q_INVOKABLE void startNewGame(double experienceMultiplier, int openingDrawCount);
    Q_INVOKABLE void startNewGame(double experienceMultiplier, int openingDrawCount,
                                  double damageMultiplier);
    Q_INVOKABLE QVariantList topScores() const;

signals:
    void stateChanged();

private:
    void act(Direction direction);
    bool dash(Direction direction);
    void seedPrototypeWorld(int openingDrawCount = 1);
    void recordVictoryIfNeeded();
    void saveTopScores(const QVariantList &scores) const;
    static UpgradeType upgradeTypeFromString(const QString &type);

    GameWorld m_world;
    quint32 m_mapSeed = 0;
    bool m_victoryRecorded = false;
    QString m_victoryCompletedAt;
};
