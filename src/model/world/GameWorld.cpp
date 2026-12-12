/**
 * 实现核心游戏循环。GameWorld 统一处理时间推进、单位 AI、碰撞、战斗、状态效果、刷怪、成长、技能选择、Boss 和表现事件。
 */

#include "GameWorld.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <random>

#include "model/ai/EnemyAiSystem.h"
#include "model/ai/AllyAiSystem.h"
#include "model/ai/BossSystem.h"
#include "model/combat/CombatSystem.h"
#include "model/progression/BalanceConfig.h"

namespace {
constexpr int flashBombFuseMs = 650;

std::pair<int, int> keyFor(Point point)
{
    return {point.x, point.y};
}

}

GameWorld::GameWorld(int width, int height, std::uint32_t randomSeed)
    : m_map(width, height)
    , m_player(Unit::createPlayer(1, {width / 2, height / 2}))
    , m_rng(randomSeed)
{
    // Occupancy 是派生索引；所有单位位置改变后都要重建它，保证碰撞查询一致。
    m_spawnCooldownRemainingMs = BalanceConfig::spawnIntervalMs;
    rebuildOccupancy();
}

TileMap &GameWorld::map()
{
    return m_map;
}

const TileMap &GameWorld::map() const
{
    return m_map;
}

Unit &GameWorld::player()
{
    return m_player;
}

const Unit &GameWorld::player() const
{
    return m_player;
}

const std::vector<Unit> &GameWorld::enemies() const
{
    return m_enemies;
}

const std::vector<Unit> &GameWorld::allies() const
{
    return m_allies;
}

const std::vector<Unit> &GameWorld::bosses() const { return m_bosses; }
const std::vector<BossAttackTelegraph> &GameWorld::bossAttackTelegraphs() const { return m_bossAttackTelegraphs; }
std::optional<BossArrivalEvent> GameWorld::lastBossArrivalEvent() const { return m_lastBossArrivalEvent; }
std::optional<BossLandingEvent> GameWorld::lastBossLandingEvent() const { return m_lastBossLandingEvent; }

std::vector<Point> GameWorld::occupiedCells(const Unit &unit) const
{
    if (unit.footprintSize <= 1) return {unit.position};
    std::vector<Point> cells;
    const int start = -(unit.footprintSize / 2);
    const int end = start + unit.footprintSize - 1;
    for (int y = start; y <= end; ++y)
        for (int x = start; x <= end; ++x)
            cells.push_back({unit.position.x + x, unit.position.y + y});
    return cells;
}

int GameWorld::tokens() const
{
    return m_tokens;
}

void GameWorld::addTokensForTesting(int tokens)
{
    m_tokens += tokens;
}

void GameWorld::addExperienceForTesting(int experience)
{
    awardExperience(experience);
    flushPendingEliteWaves();
}

int GameWorld::playerLevel() const
{
    return m_playerLevel;
}

int GameWorld::playerExperience() const
{
    return m_playerExperience;
}

int GameWorld::playerExperienceToNextLevel() const
{
    return m_playerExperienceToNextLevel;
}

std::int64_t GameWorld::score() const
{
    return m_score;
}

int GameWorld::playerDeathCount() const
{
    return m_playerDeathCount;
}

bool GameWorld::isPlayerDead() const
{
    return m_playerDead;
}

bool GameWorld::isVictory() const
{
    return m_victory;
}

int GameWorld::elapsedMs() const
{
    return m_elapsedMs;
}

double GameWorld::experienceMultiplier() const
{
    return m_experienceMultiplier;
}

void GameWorld::setExperienceMultiplier(double multiplier)
{
    m_experienceMultiplier = std::clamp(multiplier, 0.1, 10.0);
    m_experienceRemainder = 0.0;
}

double GameWorld::damageMultiplier() const
{
    return m_damageMultiplier;
}

void GameWorld::setDamageMultiplier(double multiplier)
{
    m_damageMultiplier = std::clamp(multiplier, 0.1, 5.0);
}

bool GameWorld::isUpgradeChoicePending() const
{
    return m_upgradeChoicePending;
}

int GameWorld::dashCooldownMs() const
{
    return m_skills.dashCooldownMs;
}

int GameWorld::dashCooldownRemainingMs() const
{
    return m_skills.dashCooldownRemainingMs;
}

int GameWorld::dashDistance() const
{
    return m_skills.piercingLance ? BalanceConfig::piercingLanceDistance : BalanceConfig::dashDistance;
}

double GameWorld::dashDamageMultiplier() const
{
    return m_skills.piercingLance ? BalanceConfig::piercingLanceMultiplier : BalanceConfig::dashMultiplier;
}

int GameWorld::explosionCooldownMs() const
{
    return m_skills.explosionCooldownMs;
}

int GameWorld::explosionCooldownRemainingMs() const
{
    return m_skills.explosionCooldownRemainingMs;
}

int GameWorld::explosionRange() const
{
    return m_skills.explosionRange;
}

double GameWorld::explosionDamageMultiplier() const
{
    return m_skills.artIsExplosion ? BalanceConfig::evolvedExplosionMultiplier : BalanceConfig::explosionMultiplier;
}

double GameWorld::lifeStealPercent() const
{
    return m_skills.lifestealPercent / 100.0;
}

double GameWorld::thornsPercent() const
{
    return m_skills.retributionPercent / 100.0;
}

int GameWorld::poisonDamagePerSecond() const
{
    return m_skills.poisonDps;
}

bool GameWorld::hasAdvancedExplosion() const
{
    return m_skills.artIsExplosion;
}

bool GameWorld::hasAdvancedDash() const
{
    return m_skills.piercingLance;
}

bool GameWorld::hasDashResetOnKill() const
{
    return m_dashResetOnKill;
}

bool GameWorld::hasExplosionCoreAmplified() const
{
    return m_explosionCoreAmplified;
}

const PlayerSkillState &GameWorld::skills() const
{
    return m_skills;
}

const std::vector<SkillCard> &GameWorld::pendingSkillOptions() const
{
    return m_pendingSkillOptions;
}

void GameWorld::addPoisonDamageForTesting(int damagePerSecond)
{
    m_skills.poisonUnlocked = true;
    m_skills.poisonDps = std::max(m_skills.poisonDps, damagePerSecond);
}

void GameWorld::unlockSkillForTesting(CardEffect effect)
{
    SkillSystem::apply(m_skills, effect);
}

void GameWorld::evolveForTesting(EvolutionId evolution)
{
    switch (evolution) {
    case EvolutionId::PiercingLance: SkillSystem::apply(m_skills, CardEffect::EvolvePiercingLance); break;
    case EvolutionId::ArtIsExplosion: SkillSystem::apply(m_skills, CardEffect::EvolveArtIsExplosion); break;
    case EvolutionId::Reanimation: SkillSystem::apply(m_skills, CardEffect::EvolveReanimation); break;
    }
}

Unit &GameWorld::enemyByIdForTesting(int id)
{
    return *std::find_if(m_enemies.begin(), m_enemies.end(), [id](const Unit &unit) {
        return unit.id == id;
    });
}

void GameWorld::damagePlayerForTesting(int enemyId, int damage)
{
    damagePlayer(enemyByIdForTesting(enemyId), damage);
    flushPendingEliteWaves();
}

void GameWorld::applyPoisonForTesting(int enemyId, int ownerId, int dps, int durationMs)
{
    Unit &enemy = enemyByIdForTesting(enemyId);
    enemy.poisonDps = dps;
    enemy.poisonRemainingMs = durationMs;
    enemy.poisonDamageRemainder = 0;
    enemy.poisonOwnerId = ownerId;
}

int GameWorld::addAllyForTesting(Point position)
{
    Unit ally = Unit::createEnemy(m_nextUnitId++, position);
    ally.kind = UnitKind::Ally;
    ally.role = SpiritRole::Hunter;
    ally.frozenMs=0;
    ally.faction = Faction::Player;
    ally.ownerId = m_player.id;
    const int id = ally.id;
    m_allies.push_back(ally);
    rebuildOccupancy();
    return id;
}

Unit &GameWorld::allyByIdForTesting(int id)
{
    return *std::find_if(m_allies.begin(), m_allies.end(), [id](const Unit &unit) {
        return unit.id == id;
    });
}

void GameWorld::stepAllyAiForTesting(int id)
{
    stepAlly(allyByIdForTesting(id));
}

int GameWorld::addBossForTesting(Point position, int maxHp)
{
    Unit boss = Unit::createBoss(m_nextUnitId++, position, maxHp);
    for (Point cell : occupiedCells(boss)) {
        if (cell.x >= 0 && cell.y >= 0 && cell.x < m_map.width() && cell.y < m_map.height()
                && m_map.tileAt(cell) == TileType::Stone) {
            m_map.setTile(cell, TileType::Floor);
        }
    }
    const int id = boss.id;
    m_bosses.push_back(boss);
    rebuildOccupancy();
    return id;
}

Unit &GameWorld::bossByIdForTesting(int id)
{
    return *std::find_if(m_bosses.begin(), m_bosses.end(), [id](const Unit &u) { return u.id == id; });
}

bool GameWorld::moveBossForTesting(int id, Direction direction) { return moveBoss(bossByIdForTesting(id), direction); }
void GameWorld::startBossAreaForTesting(int id) { startBossAreaAttack(bossByIdForTesting(id)); }
void GameWorld::startBossContactForTesting(int id, int targetId)
{
    Unit &boss = bossByIdForTesting(id);
    boss.bossContactTargetId = targetId;
    boss.bossContactWindupRemainingMs = BalanceConfig::bossContactWindupMs;
}
void GameWorld::stepBossAiForTesting(int id)
{
    Unit &boss = bossByIdForTesting(id);
    Unit *target = &m_player;
    for (Unit &ally : m_allies) {
        const int da = std::abs(ally.position.x - boss.position.x) + std::abs(ally.position.y - boss.position.y);
        const int dp = std::abs(target->position.x - boss.position.x) + std::abs(target->position.y - boss.position.y);
        if (da < dp) target = &ally;
    }
    Direction direction = Direction::Right;
    if (std::abs(target->position.x - boss.position.x) >= std::abs(target->position.y - boss.position.y))
        direction = target->position.x < boss.position.x ? Direction::Left : Direction::Right;
    else direction = target->position.y < boss.position.y ? Direction::Up : Direction::Down;
    moveBoss(boss, direction);
}
void GameWorld::damageBossForTesting(int id, int, int damage)
{
    Unit &boss = bossByIdForTesting(id);
    const int previous = boss.hp;
    boss.hp = std::max(0, boss.hp - damage);
    addScoreForPlayerFactionDamage(Faction::Player, previous - boss.hp);
    if (previous > 0 && boss.hp == 0) handleBossDeath(boss);
    m_bosses.erase(std::remove_if(m_bosses.begin(), m_bosses.end(), [](const Unit &u) { return u.hp <= 0; }), m_bosses.end());
    rebuildOccupancy();
}
void GameWorld::evaluateLevelMilestonesForTesting()
{
    spawnBossForReachedLevel();
    flushPendingEliteWaves();
}

int GameWorld::upgradeLevel(UpgradeType type) const
{
    const auto found = m_upgradeLevels.find(type);
    if (found == m_upgradeLevels.end()) {
        return 0;
    }
    return found->second;
}

int GameWorld::upgradeCost(UpgradeType type) const
{
    (void)type;
    return 0;
}

bool GameWorld::tryUpgrade(UpgradeType type)
{
    (void)type;
    return false;
}

void GameWorld::setPlayerPosition(Point position)
{
    m_player.position = position;
    rebuildOccupancy();
}

int GameWorld::addEnemy(Point position)
{
    const int id = m_nextUnitId++;
    m_enemies.push_back(createScaledEnemy(id, position));
    rebuildOccupancy();
    return id;
}

bool GameWorld::tryPlayerAction(Direction direction)
{
    // 一次普通玩家输入按“攻击目标 -> Boss -> 移动”顺序解析。
    if (m_playerDead || m_victory || m_upgradeChoicePending) {
        return false;
    }

    m_player.facingDirection = direction;
    const Point target = m_player.position + offsetFor(direction);
    const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
        return enemy.position == target;
    });

    if (enemyAtTarget != m_enemies.end()) {
        if (m_player.attackCooldownRemainingMs > 0) {
            return false;
        }

        const bool targetKilled = damageEnemy(m_player, enemyAtTarget, direction);
        m_player.attackCooldownRemainingMs = m_player.attackCooldownMs;
        if (targetKilled) {
            m_enemies.erase(enemyAtTarget);
            rebuildOccupancy();
        }
        onMelee();
        flushPendingEliteWaves();
        return true;
    }

    auto bossAtTarget = std::find_if(m_bosses.begin(), m_bosses.end(), [&](const Unit &boss) {
        const auto cells = occupiedCells(boss);
        return std::find(cells.begin(), cells.end(), target) != cells.end();
    });
    if (bossAtTarget != m_bosses.end()) {
        if (m_player.attackCooldownRemainingMs > 0) return false;
        const bool killed = damageBoss(m_player, *bossAtTarget, direction);
        m_player.attackCooldownRemainingMs = m_player.attackCooldownMs;
        if (killed) m_bosses.erase(bossAtTarget);
        onMelee();
        rebuildOccupancy();
        return true;
    }

    if (!m_map.isPassable(target) || m_player.moveCooldownRemainingMs>0) return false;
    if(isOccupied(target)) {
        auto ally=std::find_if(m_allies.begin(),m_allies.end(),[&](const Unit &u){return u.position==target;});
        if(ally==m_allies.end())return false;
        ally->position=m_player.position;
        ally->moveCooldownRemainingMs=ally->moveCooldownMs;
    }

    m_player.position = target;
    collectMotes();
    m_player.moveCooldownRemainingMs = m_player.moveCooldownMs;
    rebuildOccupancy();
    return true;
}

bool GameWorld::tryPlayerDash(Direction direction)
{
    // 冲刺沿直线逐格推进；穿刺进化允许穿过障碍/敌人，并在击杀后返还冷却。
    if (m_playerDead || m_victory || m_upgradeChoicePending || !m_skills.dashUnlocked
            || m_skills.dashCooldownRemainingMs > 0) {
        return false;
    }

    m_player.facingDirection = direction;
    const bool perfect=imminentDanger();
    const Point start = m_player.position;
    Point cursor = start;
    Point end = start;
    bool hitEnemy = false;
    bool killedAnyEnemy = false;
    Unit source=m_player;
    source.attackPower=std::max(1,int(std::lround(source.attackPower*dashDamageMultiplier())));
    std::vector<int> bossesHit;

    int maximumSteps = dashDistance();
    for (int step = 0; step < maximumSteps; ++step) {
        const Point target = cursor + offsetFor(direction);
        cursor = target;
        if (target.x < 0 || target.y < 0
                || target.x >= m_map.width() || target.y >= m_map.height()) {
            break;
        }
        const bool passable = m_map.isPassable(target);
        if (!passable && !m_skills.piercingLance) break;

        const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
            return enemy.position == target;
        });
        const bool enemyOnCell = enemyAtTarget != m_enemies.end();

        if (enemyOnCell) {
            hitEnemy = true;
            
            if (damageEnemy(source, enemyAtTarget, direction)) killedAnyEnemy = true;
            if (m_skills.piercingLance && step == maximumSteps - 1) {
                ++maximumSteps;
            }

            if (!m_skills.piercingLance) {
                break;
            }
        }

        auto bossAtTarget = std::find_if(m_bosses.begin(), m_bosses.end(), [&](const Unit &boss) {
            const auto cells = occupiedCells(boss);
            return std::find(cells.begin(), cells.end(), target) != cells.end();
        });
        if (bossAtTarget != m_bosses.end()) {
            const int bossId = bossAtTarget->id;
            if (std::find(bossesHit.begin(), bossesHit.end(), bossId) == bossesHit.end()) {
                hitEnemy = true;
                bossesHit.push_back(bossId);
                const bool killed = damageBoss(source, *bossAtTarget, direction);
                if (killed) {
                    killedAnyEnemy = true;
                    m_bosses.erase(bossAtTarget);
                    if (m_victory) break;
                }
            }
            if (m_skills.piercingLance) {
                if (step == maximumSteps - 1) ++maximumSteps;
                continue;
            }
            break;
        }

        const bool allyOnCell = std::any_of(m_allies.begin(), m_allies.end(), [target](const Unit &ally) {
            return ally.hp > 0 && ally.position == target;
        });
        if (allyOnCell || enemyOnCell || !passable) {
            if (m_skills.piercingLance) continue;
            break;
        }
        if (isOccupied(target)) {
            if (m_skills.piercingLance) continue;
            break;
        }

        end = target;
    }

    if (end==start && !hitEnemy) return false;
    m_enemies.erase(std::remove_if(m_enemies.begin(), m_enemies.end(), [](const Unit &enemy) {
        return enemy.hp <= 0;
    }), m_enemies.end());
    m_player.position = end;

    const int cooldownRefund = m_skills.piercingLance && killedAnyEnemy
        ? m_skills.dashCooldownMs / 2 : 0;
    m_skills.dashCooldownRemainingMs = std::max(0, m_skills.dashCooldownMs - cooldownRefund);

    recordDashEvent(start, end, direction, hitEnemy);
    m_player.invulnerabilityRemainingMs=std::max(m_player.invulnerabilityRemainingMs,280);
    if(hitEnemy)m_night.charge(10);
    if(perfect) {
        ++m_night.perfectDodges;
        m_night.charge(25);
        m_skills.dashCooldownRemainingMs=std::max(220,m_skills.dashCooldownRemainingMs/2);
        broadcast(PulseKind::Perfect,end,1);
    }
    collectMotes();
    if(m_night.has(Relic::Wake))pulse(PulseKind::Wake,end,3,2.0);
    rebuildOccupancy();
    flushPendingEliteWaves();
    return true;
}

bool GameWorld::tryPlayerExplosion()
{
    // 爆炸先登记待引爆对象和预警事件，真正伤害在引信归零时统一结算。
    if (m_playerDead || m_victory || m_upgradeChoicePending || !m_skills.explosionUnlocked
            || m_skills.explosionCooldownRemainingMs > 0 || m_pendingFlashBomb.has_value()) {
        return false;
    }

    const int offsetDistance = m_skills.explosionRange + 1;
    std::vector<Point> centers{m_player.position};
    if (m_skills.artIsExplosion) {
        centers.push_back(m_player.position + Point{offsetDistance, 0});
        centers.push_back(m_player.position + Point{-offsetDistance, 0});
        centers.push_back(m_player.position + Point{0, offsetDistance});
        centers.push_back(m_player.position + Point{0, -offsetDistance});
    }

    const PendingFlashBomb pending{
        m_nextFlashBombObjectId++,
        m_player.position,
        std::move(centers),
        m_skills.explosionRange,
        m_skills.artIsExplosion,
        flashBombFuseMs,
    };
    m_pendingFlashBomb = pending;
    m_lastFlashBombCastEvent = FlashBombCastEvent{
        m_nextFlashBombCastEventSequence++,
        pending.objectId,
        pending.origin,
        pending.centers,
        pending.range,
        pending.evolved,
        pending.remainingMs,
    };
    m_skills.explosionCooldownRemainingMs = m_skills.explosionCooldownMs;
    return true;
}

void GameWorld::updatePendingFlashBomb(int deltaMs)
{
    if (!m_pendingFlashBomb.has_value() || deltaMs <= 0) return;
    m_pendingFlashBomb->remainingMs = std::max(0, m_pendingFlashBomb->remainingMs - deltaMs);
    if (m_pendingFlashBomb->remainingMs == 0) detonateFlashBomb();
}

void GameWorld::detonateFlashBomb()
{
    // 引爆阶段同时处理地形破坏、敌人/Boss 伤害、经验和表现事件。
    if (!m_pendingFlashBomb.has_value()) return;

    const PendingFlashBomb bomb = std::move(*m_pendingFlashBomb);
    m_pendingFlashBomb.reset();
    m_lastFlashBombDetonationEvent = FlashBombDetonationEvent{
        m_nextFlashBombDetonationEventSequence++,
        bomb.objectId,
        bomb.origin,
        bomb.centers,
        bomb.range,
        bomb.evolved,
    };

    if(m_night.has(Relic::Echo))m_night.echoes.push_back({bomb.origin,bomb.range+2,480});
    std::vector<Point> destroyedStones;
    Unit source=m_player;
    const double damageMultiplier = bomb.evolved
        ? BalanceConfig::evolvedExplosionMultiplier : BalanceConfig::explosionMultiplier;
    source.attackPower=std::max(1,int(std::lround(source.attackPower*damageMultiplier)));

    if (bomb.evolved) {
        for (const Point &center : bomb.centers) {
            for (int dy = -bomb.range; dy <= bomb.range; ++dy) {
                for (int dx = -bomb.range; dx <= bomb.range; ++dx) {
                    if (std::abs(dx) + std::abs(dy) > bomb.range) continue;
                    const Point cell{center.x + dx, center.y + dy};
                    if (cell.x < 0 || cell.y < 0
                            || cell.x >= m_map.width() || cell.y >= m_map.height()) continue;
                    if (m_map.tileAt(cell) != TileType::Stone) continue;
                    m_map.setTile(cell, TileType::Floor);
                    destroyedStones.push_back(cell);
                }
            }
        }
    }
    recordStoneBreakEvent(destroyedStones);

    for (auto enemy = m_enemies.begin(); enemy != m_enemies.end();) {
        bool hit = false;
        for (const Point &center : bomb.centers) {
            const int distance = std::abs(enemy->position.x - center.x) + std::abs(enemy->position.y - center.y);
            if (distance <= bomb.range) hit = true;
        }

        if (hit) {

            Direction direction = Direction::Right;
            if (enemy->position.x < bomb.origin.x) direction = Direction::Left;
            else if (enemy->position.y < bomb.origin.y) direction = Direction::Up;
            else if (enemy->position.y > bomb.origin.y) direction = Direction::Down;
            if (damageEnemy(source, enemy, direction, false)) {
                enemy = m_enemies.erase(enemy);
                continue;
            }
        }
        ++enemy;
    }

    for (auto boss = m_bosses.begin(); boss != m_bosses.end();) {
        bool hit = false;
        for (Point cell : occupiedCells(*boss)) {
            for (Point center : bomb.centers) {
                if (std::abs(cell.x - center.x) + std::abs(cell.y - center.y) <= bomb.range)
                    hit = true;
            }
        }
        if (hit) {
            if (damageBoss(source, *boss, Direction::Right, false)) {
                boss = m_bosses.erase(boss);
                if (m_victory) break;
                continue;
            }
        }
        ++boss;
    }

    rebuildOccupancy();
    flushPendingEliteWaves();
}

void GameWorld::tick(int deltaMs)
{
    // 先处理玩家状态和冷却，再处理炸弹、毒素、盟友、Boss、敌人和刷怪。
    if (m_victory || m_upgradeChoicePending || m_playerDead || deltaMs<=0) return;
    if (m_player.poisonDps > 0 && m_player.poisonRemainingMs > 0) {
        const int active = std::min(deltaMs, m_player.poisonRemainingMs);
        const int scaled = m_player.poisonDps * active + m_player.poisonDamageRemainder;
        m_player.hp = std::max(0, m_player.hp - scaled / 1000);
        m_player.poisonDamageRemainder = scaled % 1000;
        m_player.poisonRemainingMs -= active;
        if (m_player.hp == 0) markPlayerDead();
    }
    m_player.invulnerabilityRemainingMs = std::max(0, m_player.invulnerabilityRemainingMs - deltaMs);
    if (m_skills.retributionUnlocked && !m_skills.retributionReady) {
        m_skills.retributionCooldownRemainingMs = std::max(
            0, m_skills.retributionCooldownRemainingMs - deltaMs);
        if (m_skills.retributionCooldownRemainingMs == 0) {
            m_skills.retributionReady = true;
        }
    }
    if(m_playerDead)return;

    m_elapsedMs += deltaMs;
    reduceCooldowns(m_player, deltaMs);
    m_skills.dashCooldownRemainingMs = std::max(0, m_skills.dashCooldownRemainingMs - deltaMs);
    m_skills.explosionCooldownRemainingMs = std::max(0, m_skills.explosionCooldownRemainingMs - deltaMs);
    updateNight(deltaMs);
    if (m_victory || m_playerDead || m_upgradeChoicePending) return;
    updatePendingFlashBomb(deltaMs);
    if (m_victory || m_playerDead || m_upgradeChoicePending) return;
    updatePoisons(deltaMs);
    if (m_victory || m_upgradeChoicePending) return;
    updateAllies(deltaMs);
    if (m_victory) return;
    updateBosses(deltaMs);
    if (m_victory || m_playerDead || m_upgradeChoicePending) return;
    for (Unit &enemy : m_enemies) {
        if(m_playerDead || m_upgradeChoicePending)break;
        if(enemy.hp<=0)continue;
        if(enemy.frozenMs>0){enemy.frozenMs=std::max(0,enemy.frozenMs-deltaMs);continue;}
        reduceCooldowns(enemy, deltaMs);
        Unit *target = &m_player;
        int targetDistance = std::abs(enemy.position.x - m_player.position.x)
            + std::abs(enemy.position.y - m_player.position.y);
        for (Unit &ally : m_allies) {
            const int distance = std::abs(enemy.position.x - ally.position.x)
                + std::abs(enemy.position.y - ally.position.y);
            if (ally.hp > 0 && distance < targetDistance) {
                target = &ally;
                targetDistance = distance;
            }
        }
        if (targetDistance > BalanceConfig::pursuitDistance) {
            continue;
        }

        if (castPattern(enemy,*target,deltaMs))continue;
        if (enemy.attackState == AttackState::WindingUp && enemy.attackWindupRemainingMs == 0) {
            if (EnemyAiSystem::isAdjacent(enemy.position, target->position)) {
                if (target == &m_player) damagePlayer(enemy, enemy.attackPower);
                else CombatSystem::attack(enemy, *target);
                if (target->position.x < enemy.position.x) {
                    recordCombatEvent(enemy, *target, Direction::Left);
                } else if (target->position.x > enemy.position.x) {
                    recordCombatEvent(enemy, *target, Direction::Right);
                } else if (target->position.y < enemy.position.y) {
                    recordCombatEvent(enemy, *target, Direction::Up);
                } else {
                    recordCombatEvent(enemy, *target, Direction::Down);
                }
            }
            enemy.attackState = AttackState::CoolingDown;
            enemy.attackCooldownRemainingMs = enemy.attackCooldownMs;
        }

        if (enemy.attackState == AttackState::CoolingDown && enemy.attackCooldownRemainingMs == 0) {
            enemy.attackState = AttackState::Ready;
        }

        if (EnemyAiSystem::isAdjacent(enemy.position, target->position)) {
            if (enemy.attackState == AttackState::Ready && enemy.attackCooldownRemainingMs == 0) {
                enemy.attackState = AttackState::WindingUp;
                enemy.attackWindupRemainingMs = 250;
            }
            continue;
        }

        if (enemy.moveCooldownRemainingMs == 0) {
            m_occupancy.erase(keyFor(enemy.position));
            const Point next = EnemyAiSystem::chooseGreedyStep(enemy, *target, m_map, [&](Point point) {
                return isOccupied(point);
            });
            if (next != enemy.position) {
                enemy.facingDirection = next.x < enemy.position.x ? Direction::Left
                    : next.x > enemy.position.x ? Direction::Right
                    : next.y < enemy.position.y ? Direction::Up : Direction::Down;
                enemy.position = next;
            }
            enemy.moveCooldownRemainingMs = enemy.moveCooldownMs;
            m_occupancy[keyFor(enemy.position)] = enemy.id;
        }
    }
    const auto removed = std::remove_if(m_enemies.begin(), m_enemies.end(), [](const Unit &enemy) {
        return enemy.hp <= 0;
    });
    if (removed != m_enemies.end()) {
        m_enemies.erase(removed, m_enemies.end());
        rebuildOccupancy();
    }
    if(m_playerDead || m_upgradeChoicePending)return;
    spawnBossForReachedLevel();
    updateEnemySpawning(deltaMs);
    flushPendingEliteWaves();
}

std::optional<int> GameWorld::unitAt(Point position) const
{
    const auto found = m_occupancy.find(keyFor(position));
    if (found == m_occupancy.end()) {
        return std::nullopt;
    }
    return found->second;
}

bool GameWorld::isOccupied(Point position) const
{
    return unitAt(position).has_value();
}

std::optional<CombatEvent> GameWorld::lastCombatEvent() const
{
    return m_lastCombatEvent;
}

const std::vector<CombatEvent> &GameWorld::recentCombatEvents() const
{
    return m_recentCombatEvents;
}

std::optional<DashEvent> GameWorld::lastDashEvent() const
{
    return m_lastDashEvent;
}

std::optional<DeathEvent> GameWorld::lastDeathEvent() const
{
    return m_lastDeathEvent;
}

std::optional<RetributionEvent> GameWorld::lastRetributionEvent() const
{
    return m_lastRetributionEvent;
}

std::optional<FlashBombCastEvent> GameWorld::lastFlashBombCastEvent() const
{
    return m_lastFlashBombCastEvent;
}

std::optional<FlashBombDetonationEvent> GameWorld::lastFlashBombDetonationEvent() const
{
    return m_lastFlashBombDetonationEvent;
}

std::optional<StoneBreakEvent> GameWorld::lastStoneBreakEvent() const
{
    return m_lastStoneBreakEvent;
}

void GameWorld::rebuildOccupancy()
{
    m_occupancy.clear();
    m_occupancy[keyFor(m_player.position)] = m_player.id;
    for (const Unit &enemy : m_enemies) {
        m_occupancy[keyFor(enemy.position)] = enemy.id;
    }
    for (const Unit &ally : m_allies) {
        m_occupancy[keyFor(ally.position)] = ally.id;
    }
    for (const Unit &boss : m_bosses) {
        for (Point cell : occupiedCells(boss)) m_occupancy[keyFor(cell)] = boss.id;
    }
}

void GameWorld::initializeEncounter(int openingDrawCount)
{
    static constexpr std::array<Point, 12> directions = {
        Point{1, 0}, Point{1, 1}, Point{0, 1}, Point{-1, 1},
        Point{-1, 0}, Point{-1, -1}, Point{0, -1}, Point{1, -1},
        Point{2, 1}, Point{-2, 1}, Point{-2, -1}, Point{2, -1}
    };
    for (int i = 0; i < BalanceConfig::initialEnemyCount; ++i) {
        const int cycle = i / static_cast<int>(directions.size());
        const int radius = BalanceConfig::spawnMinDistance
            + (i + cycle) % (BalanceConfig::spawnMaxDistance - BalanceConfig::spawnMinDistance + 1);
        const Point direction = directions[static_cast<std::size_t>(i) % directions.size()];
        const int directionScale = std::max(std::abs(direction.x), std::abs(direction.y));
        Point candidate{m_player.position.x + direction.x * radius / directionScale,
                        m_player.position.y + direction.y * radius / directionScale};
        candidate.x = std::clamp(candidate.x, 0, m_map.width() - 1);
        candidate.y = std::clamp(candidate.y, 0, m_map.height() - 1);
        m_map.setTile(candidate, TileType::Floor);
        if (!isOccupied(candidate)) addEnemy(candidate);
    }
    if (!m_openingDrawCreated) {
        m_openingDrawsRemaining = std::clamp(openingDrawCount, 0, 10);
        if (m_openingDrawsRemaining > 0) {
            createBaseSkillUpgradeChoices();
            --m_openingDrawsRemaining;
        }
        m_openingDrawCreated = true;
    }
}

void GameWorld::updateAllies(int deltaMs)
{
    if(m_allies.empty())return;
    for (Unit &ally : m_allies) {
        if (ally.poisonDps > 0 && ally.poisonRemainingMs > 0) {
            const int active = std::min(deltaMs, ally.poisonRemainingMs);
            const int scaled = ally.poisonDps * active + ally.poisonDamageRemainder;
            ally.hp = std::max(0, ally.hp - scaled / 1000);
            ally.poisonDamageRemainder = scaled % 1000;
            ally.poisonRemainingMs -= active;
        }
        if(ally.hp<=0)continue;
        reduceCooldowns(ally, deltaMs);
        if (ally.moveCooldownRemainingMs == 0 && ally.attackCooldownRemainingMs == 0) {
            stepAlly(ally);
            if (m_victory) break;
        }
    }
    m_allies.erase(std::remove_if(m_allies.begin(), m_allies.end(), [](const Unit &ally) {
        return ally.hp <= 0;
    }), m_allies.end());
    rebuildOccupancy();
}

void GameWorld::stepAlly(Unit &ally)
{
    Unit *normalTarget = nullptr;
    Unit *bossTarget = nullptr;
    Point targetPoint;
    int nearestDistance = std::numeric_limits<int>::max();

    for (Unit &enemy : m_enemies) {
        const int distance = std::abs(enemy.position.x - ally.position.x)
            + std::abs(enemy.position.y - ally.position.y);
        if (enemy.hp > 0 && distance < nearestDistance) {
            nearestDistance = distance;
            normalTarget = &enemy;
            bossTarget = nullptr;
            targetPoint = enemy.position;
        }
    }
    for (Unit &boss : m_bosses) {
        if (m_victory) break;
        for (Point cell : occupiedCells(boss)) {
            const int distance = std::abs(cell.x - ally.position.x) + std::abs(cell.y - ally.position.y);
            if (boss.hp > 0 && distance < nearestDistance) {
                nearestDistance = distance;
                normalTarget = nullptr;
                bossTarget = &boss;
                targetPoint = cell;
            }
        }
    }

    if (normalTarget == nullptr && bossTarget == nullptr) return;
    if (EnemyAiSystem::isAdjacent(ally.position, targetPoint)) {
        Unit &target = normalTarget != nullptr ? *normalTarget : *bossTarget;
        Direction direction = Direction::Right;
        if (targetPoint.x < ally.position.x) direction = Direction::Left;
        else if (targetPoint.y < ally.position.y) direction = Direction::Up;
        else if (targetPoint.y > ally.position.y) direction = Direction::Down;
        ally.facingDirection = direction;
        const AttackResult result = CombatSystem::attack(ally, target);
        recordCombatEvent(ally, target, direction);
        addScoreForPlayerFactionDamage(ally.faction, result.damageDealt);
        ally.attackCooldownRemainingMs = ally.attackCooldownMs;
        if (normalTarget != nullptr && result.targetKilled) {
            const int id = normalTarget->id;
            handleEnemyDeath(*normalTarget, UnitKind::Ally);
            m_enemies.erase(std::remove_if(m_enemies.begin(), m_enemies.end(), [id](const Unit &enemy) {
                return enemy.id == id;
            }), m_enemies.end());
            rebuildOccupancy();
        }
        if (bossTarget != nullptr && result.targetKilled) {
            handleBossDeath(*bossTarget);
            const int id = bossTarget->id;
            m_bosses.erase(std::remove_if(m_bosses.begin(), m_bosses.end(), [id](const Unit &boss) {
                return boss.id == id;
            }), m_bosses.end());
            rebuildOccupancy();
        }
        return;
    }

    Unit movementTarget = normalTarget != nullptr ? *normalTarget : *bossTarget;
    movementTarget.position = targetPoint;
    m_occupancy.erase(keyFor(ally.position));
    const Point next = AllyAiSystem::chooseStep(ally, movementTarget, m_map, [&](Point point) {
        return isOccupied(point);
    });
    if (next.x < ally.position.x) ally.facingDirection = Direction::Left;
    else if (next.x > ally.position.x) ally.facingDirection = Direction::Right;
    else if (next.y < ally.position.y) ally.facingDirection = Direction::Up;
    else if (next.y > ally.position.y) ally.facingDirection = Direction::Down;
    ally.position = next;
    ally.moveCooldownRemainingMs = ally.moveCooldownMs;
    rebuildOccupancy();
}

bool GameWorld::moveBoss(Unit &boss, Direction direction)
{
    const Point next = boss.position + offsetFor(direction);
    Unit probe = boss;
    probe.position = next;
    for (Point cell : occupiedCells(probe)) {
        if (cell.x < 0 || cell.y < 0 || cell.x >= m_map.width() || cell.y >= m_map.height()) return false;
        const auto occupant = unitAt(cell);
        if (occupant.has_value() && *occupant != boss.id) return false;
    }
    std::vector<Point> destroyedStones;
    for (Point cell : occupiedCells(probe)) {
        if (m_map.tileAt(cell) != TileType::Stone) continue;
        m_map.setTile(cell, TileType::Floor);
        destroyedStones.push_back(cell);
    }
    recordStoneBreakEvent(destroyedStones);
    boss.position = next;
    boss.moveCooldownRemainingMs = boss.moveCooldownMs;
    rebuildOccupancy();
    return true;
}

void GameWorld::startBossAreaAttack(Unit &boss)
{
    boss.bossAreaWindupRemainingMs = BalanceConfig::bossAreaWindupMs;
    m_bossAttackTelegraphs.erase(std::remove_if(m_bossAttackTelegraphs.begin(), m_bossAttackTelegraphs.end(),
        [&](const BossAttackTelegraph &t) { return t.bossId == boss.id; }), m_bossAttackTelegraphs.end());
    ++boss.pattern;
    auto cells=BossSystem::attackAreaCells(boss.position);
    if(boss.pattern>1) {
        const int style=(boss.pattern+(boss.level==100?1:0))%3;
        cells.erase(std::remove_if(cells.begin(),cells.end(),[&](Point p){
            const int dx=std::abs(p.x-boss.position.x),dy=std::abs(p.y-boss.position.y);
            // The inner pocket, cross and diagonal lanes need distinct footwork.
            if(style==0)return dx*dx+dy*dy<16;
            if(style==1)return dx>1 && dy>1;
            return std::abs(dx-dy)>1;
        }),cells.end());
        boss.bossAreaWindupRemainingMs=850;
    }
    m_bossAttackTelegraphs.push_back({boss.id, std::move(cells), boss.bossAreaWindupRemainingMs});
}

void GameWorld::applyBossAreaAttack(Unit &boss)
{
    const auto warning=std::find_if(m_bossAttackTelegraphs.begin(),m_bossAttackTelegraphs.end(),[&](const auto &t){return t.bossId==boss.id;});
    if(warning==m_bossAttackTelegraphs.end())return;
    const auto cells=warning->cells;
    const auto contains = [&](Point point) { return std::find(cells.begin(), cells.end(), point) != cells.end(); };
    if (contains(m_player.position)) {
        damagePlayer(boss, boss.bossAreaDamage);
    }
    for (Unit &ally : m_allies) {
        if (!contains(ally.position)) continue;
        ally.hp = std::max(0, ally.hp - boss.bossAreaDamage);
    }
    m_bossAttackTelegraphs.erase(std::remove_if(m_bossAttackTelegraphs.begin(), m_bossAttackTelegraphs.end(),
        [&](const BossAttackTelegraph &t) { return t.bossId == boss.id; }), m_bossAttackTelegraphs.end());
}

void GameWorld::pushUnitsFromBoss(const Unit &boss, const std::vector<Point> &cells)
{
    const auto contains = [&](Point point) {
        return std::find(cells.begin(), cells.end(), point) != cells.end();
    };
    const auto sign = [](int value) { return value < 0 ? -1 : (value > 0 ? 1 : 0); };
    const std::vector<Point> bossCells = occupiedCells(boss);
    const auto blocksBoss = [&](Point point) {
        return std::find(bossCells.begin(), bossCells.end(), point) != bossCells.end();
    };
    const auto push = [&](Unit &unit) {
        if (!contains(unit.position)) return;
        const int dx = sign(unit.position.x - boss.position.x);
        const int dy = sign(unit.position.y - boss.position.y);
        const Point primary{dx == 0 && dy == 0 ? 0 : dx, dx == 0 && dy == 0 ? -1 : dy};
        const std::array<Point, 8> directions = {
            primary,
            Point{primary.x, 0}, Point{0, primary.y},
            Point{-primary.x, primary.y}, Point{primary.x, -primary.y},
            Point{1, 0}, Point{-1, 0}, Point{0, 1}
        };
        const Point original = unit.position;
        m_occupancy.erase(keyFor(original));
        bool moved = false;
        for (int distance = BalanceConfig::bossAreaRadius + 2; distance >= 1 && !moved; --distance) {
            for (const Point direction : directions) {
                if (direction.x == 0 && direction.y == 0) continue;
                const Point candidate{
                    boss.position.x + direction.x * distance,
                    boss.position.y + direction.y * distance};
                if (!m_map.inBounds(candidate) || !m_map.isPassable(candidate)
                        || blocksBoss(candidate) || isOccupied(candidate)) {
                    continue;
                }
                unit.position = candidate;
                m_occupancy[keyFor(candidate)] = unit.id;
                moved = true;
                break;
            }
        }
        if (!moved) m_occupancy[keyFor(original)] = unit.id;
    };

    push(m_player);
    for (Unit &ally : m_allies) push(ally);
    for (Unit &enemy : m_enemies) push(enemy);
    rebuildOccupancy();
}

void GameWorld::landBoss(Unit &boss)
{
    const auto cells = BossSystem::attackAreaCells(boss.position);
    std::vector<Point> destroyedStones;
    destroyedStones.reserve(cells.size());
    for (const Point cell : cells) {
        if (!m_map.inBounds(cell) || m_map.tileAt(cell) != TileType::Stone) continue;
        m_map.setTile(cell, TileType::Floor);
        destroyedStones.push_back(cell);
    }
    recordStoneBreakEvent(destroyedStones);

    if (std::find(cells.begin(), cells.end(), m_player.position) != cells.end()) {
        damagePlayer(boss, boss.bossAreaDamage);
    }
    for (Unit &ally : m_allies) {
        if (std::find(cells.begin(), cells.end(), ally.position) == cells.end()) continue;
        ally.hp = std::max(0, ally.hp - boss.bossAreaDamage);
    }

    boss.bossEntryRemainingMs = 0;
    boss.bossAreaWindupRemainingMs = 0;
    boss.bossAreaCooldownRemainingMs = BalanceConfig::bossAreaCooldownMs;
    pushUnitsFromBoss(boss, cells);
    m_lastBossLandingEvent = BossLandingEvent{
        m_nextBossLandingEventSequence++, boss.id, boss.position,
        BalanceConfig::bossAreaRadius, boss.bossAreaDamage, std::move(destroyedStones)};
}

void GameWorld::updateBosses(int deltaMs)
{
    for (BossAttackTelegraph &telegraph : m_bossAttackTelegraphs)
        telegraph.remainingMs = std::max(0, telegraph.remainingMs - deltaMs);
    for (Unit &boss : m_bosses) {
        reduceCooldowns(boss, deltaMs);
        if (boss.bossEntryRemainingMs > 0) {
            boss.bossEntryRemainingMs = std::max(0, boss.bossEntryRemainingMs - deltaMs);
            if (boss.bossEntryRemainingMs == 0) landBoss(boss);
            continue;
        }
        if (boss.bossAreaWindupRemainingMs > 0) {
            boss.bossAreaWindupRemainingMs = std::max(0, boss.bossAreaWindupRemainingMs - deltaMs);
            if (boss.bossAreaWindupRemainingMs == 0) {
                applyBossAreaAttack(boss);
                boss.bossAreaCooldownRemainingMs = boss.hp*2<boss.maxHp?2300:BalanceConfig::bossAreaCooldownMs;
                if (m_victory) break;
            }
        } else {
            boss.bossAreaCooldownRemainingMs -= deltaMs;
            if (boss.bossAreaCooldownRemainingMs <= 0) startBossAreaAttack(boss);
        }

        if (boss.hp <= 0) continue;

        if (boss.bossContactWindupRemainingMs > 0) {
            boss.bossContactWindupRemainingMs = std::max(0, boss.bossContactWindupRemainingMs - deltaMs);
            if (boss.bossContactWindupRemainingMs == 0) {
                const auto attackDirection = [&](const Point targetPosition) {
                    const int dx = targetPosition.x - boss.position.x;
                    const int dy = targetPosition.y - boss.position.y;
                    if (std::abs(dx) >= std::abs(dy))
                        return dx < 0 ? Direction::Left : Direction::Right;
                    return dy < 0 ? Direction::Up : Direction::Down;
                };
                auto inReach=[&](const Unit &u){return std::max(std::abs(u.position.x-boss.position.x),std::abs(u.position.y-boss.position.y))<=2;};
                if (boss.bossContactTargetId == m_player.id && inReach(m_player)) {
                    recordCombatEvent(boss, m_player, attackDirection(m_player.position));
                    damagePlayer(boss, BalanceConfig::bossAttackPower);
                } else {
                    auto ally = std::find_if(m_allies.begin(), m_allies.end(), [&](const Unit &u) {
                        return u.id == boss.bossContactTargetId;
                    });
                    if (ally != m_allies.end() && inReach(*ally)) {
                        recordCombatEvent(boss, *ally, attackDirection(ally->position));
                        CombatSystem::attack(boss, *ally);
                    }
                }
                boss.bossContactCooldownRemainingMs = BalanceConfig::bossContactCooldownMs;
                if (m_victory) break;
            }
        } else boss.bossContactCooldownRemainingMs = std::max(0, boss.bossContactCooldownRemainingMs - deltaMs);

        if (boss.bossContactCooldownRemainingMs == 0 && boss.bossContactWindupRemainingMs == 0) {
            Unit *contactTarget = &m_player;
            for (Unit &ally : m_allies) {
                const int allyDistance = std::max(std::abs(ally.position.x - boss.position.x),
                                                  std::abs(ally.position.y - boss.position.y));
                const int targetDistance = std::max(std::abs(contactTarget->position.x - boss.position.x),
                                                    std::abs(contactTarget->position.y - boss.position.y));
                if (allyDistance < targetDistance) contactTarget = &ally;
            }
            const int dx = std::abs(contactTarget->position.x - boss.position.x);
            const int dy = std::abs(contactTarget->position.y - boss.position.y);
            if (std::max(dx, dy) <= 2) {
                boss.bossContactTargetId = contactTarget->id;
                boss.bossContactWindupRemainingMs = BalanceConfig::bossContactWindupMs;
            }
        }

        if (boss.moveCooldownRemainingMs == 0
                && boss.bossAreaWindupRemainingMs == 0
                && boss.bossContactWindupRemainingMs == 0) {
            stepBossAiForTesting(boss.id);
        }
    }
    const auto deadBosses = std::remove_if(m_bosses.begin(), m_bosses.end(), [](const Unit &boss) {
        return boss.hp <= 0;
    });
    if (deadBosses != m_bosses.end()) {
        m_bosses.erase(deadBosses, m_bosses.end());
        rebuildOccupancy();
    }
}

bool GameWorld::spawnBoss(int maxHp)
{
    for (int radius = BalanceConfig::spawnMinDistance; radius <= BalanceConfig::spawnMaxDistance; ++radius) {
        for (Point direction : {Point{1,0}, Point{-1,0}, Point{0,1}, Point{0,-1}}) {
            Point center{m_player.position.x + direction.x * radius, m_player.position.y + direction.y * radius};
            Unit probe = Unit::createBoss(m_nextUnitId, center, maxHp);
            bool valid = true;
            for (Point cell : occupiedCells(probe)) {
                if (cell.x < 0 || cell.y < 0 || cell.x >= m_map.width() || cell.y >= m_map.height() || isOccupied(cell)) valid = false;
            }
            if (valid) {
                Unit boss = Unit::createBoss(m_nextUnitId++, center, maxHp);
                boss.bossEntryRemainingMs = boss.bossEntryDurationMs;
                m_bosses.push_back(boss);
                rebuildOccupancy();
                m_lastBossArrivalEvent = BossArrivalEvent{
                    m_nextBossArrivalEventSequence++, boss.id, center,
                    boss.bossEntryDurationMs};
                m_pendingEliteWaveCenters.push_back(center);
                return true;
            }
        }
    }
    return false;
}

void GameWorld::spawnBossForReachedLevel()
{
    if (m_upgradeChoicePending) return;
    if (m_playerLevel >= 50 && !m_level50BossSpawned) {
        m_level50BossSpawned = spawnBoss(BalanceConfig::level50BossHp);
    }
    if (m_playerLevel >= 100 && !m_level100BossSpawned) {
        m_level100BossSpawned = spawnBoss(BalanceConfig::level100BossHp);
    }
}

void GameWorld::recordCombatEvent(const Unit &attacker, const Unit &target, Direction direction)
{
    const CombatEvent event{
        m_nextCombatEventSequence++,
        attacker.id,
        target.id,
        attacker.position,
        target.position,
        direction,
    };
    m_lastCombatEvent = event;
    m_recentCombatEvents.push_back(event);
    constexpr std::size_t maxPresentationEvents = 64;
    if (m_recentCombatEvents.size() > maxPresentationEvents) {
        m_recentCombatEvents.erase(
            m_recentCombatEvents.begin(),
            m_recentCombatEvents.begin()
                + static_cast<std::ptrdiff_t>(m_recentCombatEvents.size() - maxPresentationEvents));
    }
}

void GameWorld::recordDashEvent(Point start, Point end, Direction direction, bool hitEnemy)
{
    m_lastDashEvent = DashEvent{
        m_nextDashEventSequence++,
        m_player.id,
        start,
        end,
        direction,
        hitEnemy,
    };
}

void GameWorld::recordDeathEvent(const Unit &unit)
{
    m_lastDeathEvent = DeathEvent{
        m_nextDeathEventSequence++,
        unit.id,
        unit.position,
        unit.kind == UnitKind::NormalEnemy,
    };
}

void GameWorld::recordRetributionEvent(const Unit &attacker)
{
    m_lastRetributionEvent = RetributionEvent{
        m_nextRetributionEventSequence++,
        attacker.id,
        m_player.position,
        attacker.position,
    };
}

void GameWorld::recordStoneBreakEvent(const std::vector<Point> &cells)
{
    if (cells.empty()) return;
    m_lastStoneBreakEvent = StoneBreakEvent{
        m_nextStoneBreakEventSequence++, cells};
}

void GameWorld::markPlayerDead()
{
    if (m_playerDead) return;
    m_chain = 0;
    m_night.combo=0;
    m_night.altar.held=0;
    m_playerDead = true;
    ++m_playerDeathCount;
    recordDeathEvent(m_player);
}

void GameWorld::reanimateEnemy(const Unit &enemy)
{
    Unit ally = enemy;
    ally.level = std::max(1, enemy.level - 5);
    const int reducedDifficulty = ally.level - 1;
    ally.maxHp = BalanceConfig::enemyHpAtDifficulty(reducedDifficulty);
    ally.attackPower = BalanceConfig::enemyAttackAtDifficulty(reducedDifficulty);
    ally.id = m_nextUnitId++;
    ally.kind = UnitKind::Ally;
    ally.role = SpiritRole::Hunter;
    ally.frozenMs=0;
    ally.faction = Faction::Player;
    ally.ownerId = m_player.id;
    ally.hp = ally.maxHp;
    ally.experienceReward = 0;
    ally.poisonDps = 0;
    ally.poisonRemainingMs = 0;
    ally.poisonDamageRemainder = 0;
    ally.poisonOwnerId = 0;
    ally.invulnerabilityRemainingMs = 0;
    ally.attackState = AttackState::Ready;
    ally.attackCooldownRemainingMs = 0;
    ally.moveCooldownRemainingMs = 0;
    // Replace the oldest summon once the party is full. No friendly body wall.
    if(m_allies.size()>=8)m_allies.erase(m_allies.begin());
    m_allies.push_back(ally);
}

void GameWorld::handleEnemyDeath(const Unit &enemy, UnitKind killerKind)
{
    recordDeathEvent(enemy);
    const bool killedByPlayer = killerKind == UnitKind::Player;
    if (killedByPlayer) {
        ++m_kills;
        m_night.charge(3);
        if(m_night.has(Relic::Seal) && m_kills%6==0)m_night.ward=true;
        if(enemy.kind==UnitKind::EliteEnemy || m_kills%(m_night.has(Relic::Harvest)?4:8)==0)
            m_night.motes.push_back({enemy.position,9000});
        m_chain = currentChain() + 1;
        m_bestChain = std::max(m_bestChain, m_chain);
        m_lastKillMs = m_elapsedMs;
        awardExperience(enemy.experienceReward);
    }
    const bool canReanimate = enemy.kind == UnitKind::NormalEnemy
        || enemy.kind == UnitKind::EliteEnemy;
    if (killedByPlayer && canReanimate && m_skills.poisonUnlocked && m_skills.reanimation) {
        reanimateEnemy(enemy);
    }
}

void GameWorld::handleBossDeath(const Unit &boss)
{
    recordDeathEvent(boss);
    if(boss.level==50)++m_night.redraws;
    m_bossAttackTelegraphs.erase(std::remove_if(m_bossAttackTelegraphs.begin(), m_bossAttackTelegraphs.end(),
        [&](const BossAttackTelegraph &t) { return t.bossId == boss.id; }), m_bossAttackTelegraphs.end());
    if (boss.level == 100 && boss.maxHp == BalanceConfig::level100BossHp) {
        m_victory = true;
    }
}

bool GameWorld::damageEnemy(Unit &attacker, std::vector<Unit>::iterator enemy,
                            Direction direction, bool recordAttackEvent)
{
    const double multiplier = attacker.kind == UnitKind::Player ? m_damageMultiplier*(m_night.has(Relic::Blood)?1.45:1.0) : 1.0;
    const AttackResult result = CombatSystem::attack(attacker, *enemy, multiplier);
    addScoreForPlayerFactionDamage(attacker.faction, result.damageDealt);
    if (recordAttackEvent) recordCombatEvent(attacker, *enemy, direction);
    if (m_skills.poisonUnlocked && result.damageDealt > 0) {
        enemy->poisonDps = m_skills.poisonDps;
        enemy->poisonRemainingMs = BalanceConfig::poisonDurationMs;
        enemy->poisonOwnerId = m_player.id;
    }
    if (result.targetKilled) {
        handleEnemyDeath(*enemy, attacker.kind);
    }
    return result.targetKilled;
}

bool GameWorld::damageBoss(Unit &attacker, Unit &boss, Direction direction,
                           bool recordAttackEvent)
{
    const double multiplier = attacker.kind == UnitKind::Player ? m_damageMultiplier*(m_night.has(Relic::Blood)?1.45:1.0) : 1.0;
    const AttackResult result = CombatSystem::attack(attacker, boss, multiplier);
    addScoreForPlayerFactionDamage(attacker.faction, result.damageDealt);
    if (recordAttackEvent) recordCombatEvent(attacker, boss, direction);
    if (m_skills.poisonUnlocked && result.damageDealt > 0) {
        boss.poisonDps = m_skills.poisonDps;
        boss.poisonRemainingMs = BalanceConfig::poisonDurationMs;
        boss.poisonOwnerId = m_player.id;
    }
    if (result.targetKilled) handleBossDeath(boss);
    return result.targetKilled;
}

int GameWorld::damagePlayer(Unit &attacker, int attemptedDamage)
{
    if (m_playerDead || attemptedDamage <= 0) return 0;
    if (m_player.invulnerabilityRemainingMs > 0) {
        return 0;
    }
    if (m_skills.retributionUnlocked && m_skills.retributionReady) {
        recordRetributionEvent(attacker);
        const int reflected = attemptedDamage * m_skills.retributionPercent / 100;
        const int previousHp = attacker.hp;
        attacker.hp = std::max(0, attacker.hp - reflected);
        addScoreForPlayerFactionDamage(Faction::Player, previousHp - attacker.hp);
        if (previousHp > 0 && attacker.hp == 0) {
            if (attacker.kind == UnitKind::Boss) handleBossDeath(attacker);
            else handleEnemyDeath(attacker, UnitKind::Player);
        }
        m_skills.retributionReady = false;
        m_skills.retributionCooldownRemainingMs = m_skills.retributionCooldownMs;
        m_player.invulnerabilityRemainingMs = BalanceConfig::retributionInvulnerabilityMs;
        return 0;
    }
    if(m_night.ward) {
        m_night.ward=false;broadcast(PulseKind::Ward,m_player.position,1);
        m_player.invulnerabilityRemainingMs=450;
        return 0;
    }
    if(m_night.has(Relic::Blood))attemptedDamage=int(std::lround(attemptedDamage*1.35));
    const int previousHp = m_player.hp;
    m_player.hp = std::max(0, m_player.hp - attemptedDamage);
    if (m_player.hp == 0) markPlayerDead();
    return previousHp - m_player.hp;
}

void GameWorld::updatePoisons(int deltaMs)
{
    const auto count=m_enemies.size()+m_bosses.size();
    for (auto enemy = m_enemies.begin(); enemy != m_enemies.end();) {
        if (enemy->poisonDps > 0 && enemy->poisonRemainingMs > 0) {
            const int activeDelta = std::min(deltaMs, enemy->poisonRemainingMs);
            const int scaledDamage = enemy->poisonDps * activeDelta + enemy->poisonDamageRemainder;
            const int damage = scaledDamage / 1000;
            enemy->poisonDamageRemainder = scaledDamage % 1000;
            const int previousHp = enemy->hp;
            enemy->hp = std::max(0, enemy->hp - damage);
            addScoreForPlayerFactionDamage(Faction::Player, previousHp - enemy->hp);
            enemy->poisonRemainingMs -= activeDelta;
            if (enemy->hp == 0) {
                const UnitKind killerKind = enemy->poisonOwnerId == m_player.id
                    ? UnitKind::Player : UnitKind::NormalEnemy;
                handleEnemyDeath(*enemy, killerKind);
                enemy = m_enemies.erase(enemy);
                continue;
            }
        }
        ++enemy;
    }
    for (auto boss = m_bosses.begin(); boss != m_bosses.end();) {
        if (boss->poisonDps > 0 && boss->poisonRemainingMs > 0) {
            const int active = std::min(deltaMs, boss->poisonRemainingMs);
            const int scaled = boss->poisonDps * active + boss->poisonDamageRemainder;
            const int previous = boss->hp;
            boss->hp = std::max(0, boss->hp - scaled / 1000);
            boss->poisonDamageRemainder = scaled % 1000;
            boss->poisonRemainingMs -= active;
            addScoreForPlayerFactionDamage(Faction::Player, previous - boss->hp);
            if (boss->hp == 0) {
                handleBossDeath(*boss);
                boss = m_bosses.erase(boss);
                if (m_victory) break;
                continue;
            }
        }
        ++boss;
    }
    if(count!=m_enemies.size()+m_bosses.size())rebuildOccupancy();
}

void GameWorld::updateEnemySpawning(int deltaMs)
{
    m_spawnCooldownRemainingMs -= deltaMs;
    while (m_spawnCooldownRemainingMs <= 0) {
        spawnEnemyWave();
        m_spawnCooldownRemainingMs += BalanceConfig::spawnIntervalMs;
    }
}

void GameWorld::spawnEnemyWave()
{
    // Disengaged enemies left behind on a long dash must not consume the
    // entire spawn budget. Keep elites and any active ally encounters intact.
    const auto retired = std::remove_if(m_enemies.begin(), m_enemies.end(), [&](const Unit &enemy) {
        auto distance = [&](const Unit &target) {
            return std::abs(enemy.position.x - target.position.x) + std::abs(enemy.position.y - target.position.y);
        };
        return enemy.kind == UnitKind::NormalEnemy && enemy.poisonRemainingMs == 0
            && distance(m_player) > BalanceConfig::recycleDistance
            && std::none_of(m_allies.begin(), m_allies.end(), [&](const Unit &ally) {
                return distance(ally) <= BalanceConfig::pursuitDistance;
            });
    });
    if (retired != m_enemies.end()) {
        m_enemies.erase(retired, m_enemies.end());
        rebuildOccupancy();
    }
    const int targetEnemyCount = BalanceConfig::targetEnemyCount(m_elapsedMs);
    const int waveSize = BalanceConfig::spawnWaveSize(m_elapsedMs);
    for (int i = 0; i < waveSize && static_cast<int>(m_enemies.size()) < targetEnemyCount; ++i) {
        spawnScaledEnemy();
    }
}

bool GameWorld::spawnScaledEnemy()
{
    constexpr int minDistance = BalanceConfig::spawnMinDistance;
    constexpr int maxDistance = BalanceConfig::spawnMaxDistance;
    constexpr std::array<Point, 8> directions = {
        Point{1, 0},
        Point{1, 1},
        Point{0, 1},
        Point{-1, 1},
        Point{-1, 0},
        Point{-1, -1},
        Point{0, -1},
        Point{1, -1},
    };

    for (int attempt = 0; attempt < 240; ++attempt) {
        const int cursor = m_spawnCursor++;
        const int radius = minDistance + (cursor % (maxDistance - minDistance + 1));
        const Point direction = directions[(cursor / 3) % directions.size()];
        const int tangent = (direction.x != 0 && direction.y != 0) ? 0 : ((cursor * 5) % 7) - 3;

        Point candidate{
            m_player.position.x + direction.x * radius + (direction.y != 0 ? tangent : 0),
            m_player.position.y + direction.y * radius + (direction.x != 0 ? tangent : 0),
        };

        if (m_map.isPassable(candidate) && !isOccupied(candidate)) {
            addEnemy(candidate);
            return true;
        }
    }

    return false;
}

Unit GameWorld::createScaledEnemy(int id, Point position) const
{
    const int difficultyLevel = m_elapsedMs / BalanceConfig::enemyDifficultyStepMs;
    return createEnemyAtDifficulty(id, position, difficultyLevel);
}

Unit GameWorld::createEnemyAtDifficulty(int id, Point position, int difficultyLevel) const
{
    Unit enemy = Unit::createEnemy(id, position);
    enemy.level = 1 + difficultyLevel;
    if(id%5==0)enemy.role=SpiritRole::Oracle;
    else if(id%7==0)enemy.role=SpiritRole::Charger;
    enemy.specialCooldown=850+(id%5)*180;
    enemy.maxHp = BalanceConfig::enemyHpAtDifficulty(difficultyLevel);
    enemy.hp = enemy.maxHp;
    enemy.attackPower = BalanceConfig::enemyAttackAtDifficulty(difficultyLevel);
    enemy.experienceReward = BalanceConfig::enemyExperienceAtDifficulty(difficultyLevel);
    enemy.moveCooldownMs = BalanceConfig::enemyMoveCooldownMs;
    enemy.attackCooldownMs = BalanceConfig::enemyAttackCooldownMs;
    return enemy;
}

Unit GameWorld::createEliteEnemy(int id, Point position) const
{
    const int currentDifficulty = m_elapsedMs / BalanceConfig::enemyDifficultyStepMs;
    Unit elite = createEnemyAtDifficulty(id, position,
        currentDifficulty + BalanceConfig::eliteDifficultyBonus);
    elite.kind = UnitKind::EliteEnemy;
    return elite;
}

void GameWorld::spawnEliteWave(Point bossCenter)
{
    const int targetCount = BalanceConfig::eliteWaveSize;
    int spawned = 0;
    const int maximumRadius = std::max(m_map.width(), m_map.height());
    for (int radius = 3; radius < maximumRadius && spawned < targetCount; ++radius) {
        for (int dy = -radius; dy <= radius && spawned < targetCount; ++dy) {
            for (int dx = -radius; dx <= radius && spawned < targetCount; ++dx) {
                if (std::max(std::abs(dx), std::abs(dy)) != radius) continue;
                const Point candidate{bossCenter.x + dx, bossCenter.y + dy};
                if (candidate.x < 0 || candidate.y < 0
                        || candidate.x >= m_map.width() || candidate.y >= m_map.height()
                        || isOccupied(candidate)) {
                    continue;
                }
                m_map.setTile(candidate, TileType::Floor);
                m_enemies.push_back(createEliteEnemy(m_nextUnitId++, candidate));
                ++spawned;
            }
        }
    }
    rebuildOccupancy();
}

void GameWorld::flushPendingEliteWaves()
{
    if (m_pendingEliteWaveCenters.empty()) return;
    const std::vector<Point> centers = std::move(m_pendingEliteWaveCenters);
    m_pendingEliteWaveCenters.clear();
    for (Point center : centers) {
        spawnEliteWave(center);
    }
}

void GameWorld::awardExperience(int amount)
{
    if (amount <= 0 || m_playerLevel >= BalanceConfig::maxPlayerLevel) {
        return;
    }

    const double scaledExperience = amount * m_experienceMultiplier + m_experienceRemainder;
    const int awardedExperience = static_cast<int>(std::floor(scaledExperience + 1e-9));
    m_experienceRemainder = scaledExperience - awardedExperience;
    if (awardedExperience <= 0) return;

    m_playerExperience += awardedExperience;
    processExperience();
}

// A multi-kill can grant several milestones at once. Preserve the pending deck
// and spend the carried XP after each choice, even if no further kill occurs.
void GameWorld::processExperience()
{
    while (!m_upgradeChoicePending && m_playerLevel < BalanceConfig::maxPlayerLevel
           && m_playerExperience >= m_playerExperienceToNextLevel) {
        m_playerExperience -= m_playerExperienceToNextLevel;
        applyLevelUp();
        if (m_upgradeChoicePending) {
            break;
        }
    }
}

void GameWorld::applyLevelUp()
{
    if (m_playerLevel >= BalanceConfig::maxPlayerLevel) {
        m_playerExperience = 0;
        m_playerExperienceToNextLevel = 0;
        return;
    }
    ++m_playerLevel;
    m_player.level = m_playerLevel;
    m_playerExperienceToNextLevel = BalanceConfig::experienceRequiredForLevel(m_playerLevel);
    if (m_playerLevel == BalanceConfig::maxPlayerLevel) m_playerExperience = 0;
    m_player.maxHp += BalanceConfig::playerHpPerLevel;
    m_player.attackPower += BalanceConfig::playerAttackPerLevel;
    m_player.moveCooldownMs = BalanceConfig::playerMoveCooldownMs(m_playerLevel);
    m_player.attackCooldownMs = BalanceConfig::playerAttackCooldownMs(m_playerLevel);

    if (m_playerLevel % 5 == 0) {
        createSkillUpgradeChoices();
    }
    spawnBossForReachedLevel();
}

void GameWorld::addScoreForPlayerFactionDamage(Faction sourceFaction, int actualDamage)
{
    if (sourceFaction == Faction::Player && actualDamage > 0) {
        m_score += actualDamage;
        if (m_skills.lifestealUnlocked && m_skills.lifestealPercent > 0
                && m_player.hp < m_player.maxHp) {
            const int scaledHealing = actualDamage * m_skills.lifestealPercent
                + m_lifestealHealingRemainder;
            int heal=scaledHealing/100;
            if(!m_bosses.empty()) {
                if(m_elapsedMs/1000 != m_healWindow) {m_healWindow=m_elapsedMs/1000;m_healedThisSecond=0;}
                heal=std::min(heal,std::max(0,m_player.maxHp*3/100-m_healedThisSecond));
                m_healedThisSecond+=heal;
            }
            m_player.hp = std::min(m_player.maxHp, m_player.hp + heal);
            m_lifestealHealingRemainder = m_player.hp == m_player.maxHp
                ? 0 : scaledHealing % 100;
        }
    }
}

bool GameWorld::respawnPlayer()
{
    if (!m_playerDead || !canRevive()) return false;
    if(m_night.revivals>0)--m_night.revivals;
    m_playerDead = false;
    m_player.hp = m_player.maxHp;
    m_player.poisonDps = 0;
    m_player.poisonRemainingMs = 0;
    m_player.poisonDamageRemainder = 0;
    m_player.poisonOwnerId = 0;
    m_player.invulnerabilityRemainingMs = BalanceConfig::playerRespawnInvulnerabilityMs;
    m_player.attackState = AttackState::Ready;
    m_player.attackCooldownRemainingMs = 0;
    m_player.moveCooldownRemainingMs = 0;
    return true;
}

void GameWorld::applySkillUpgrade(const SkillCard &option)
{
    SkillSystem::apply(m_skills, option.effect);
}

void GameWorld::reduceCooldowns(Unit &unit, int deltaMs)
{
    unit.moveCooldownRemainingMs = std::max(0, unit.moveCooldownRemainingMs - deltaMs);
    unit.attackCooldownRemainingMs = std::max(0, unit.attackCooldownRemainingMs - deltaMs);
    unit.attackWindupRemainingMs = std::max(0, unit.attackWindupRemainingMs - deltaMs);
}
