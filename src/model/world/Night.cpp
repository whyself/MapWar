#include "GameWorld.h"
#include <algorithm>
#include <cmath>

namespace
{
int distance(Point a, Point b)
{
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}
bool contains(const std::vector<Point> &cells, Point p)
{
    return std::find(cells.begin(), cells.end(), p) != cells.end();
}
} // namespace

void GameWorld::grantRelic(Relic r)
{
    if (r == Relic::None || m_night.has(r))
        return;
    m_night.relics.push_back(r);
    if (r == Relic::Echo)
        m_skills.explosionUnlocked = true;
    if (r == Relic::Wake)
        m_skills.dashUnlocked = true;
    if (r == Relic::Orbit)
        m_night.nextOrbit = m_elapsedMs + 1100;
    if (r == Relic::Seal)
        m_night.ward = true;
    m_night.charge(0);
}

void GameWorld::broadcast(PulseKind kind, Point pos, int radius)
{
    auto &log = m_night.pulses;
    log.push_back({++m_night.pulseId, kind, pos, radius});
    if (log.size() > 48)
        log.erase(log.begin(), log.begin() + 16);
}

// Snapshot attack strength once. Level-ups during an area hit are permanent
// and never modify the remaining targets of that same hit.
void GameWorld::pulse(PulseKind kind, Point pos, int radius, double strength)
{
    if (m_victory || m_playerDead)
        return;
    broadcast(kind, pos, radius);
    Unit source = m_player;
    source.attackPower = std::max(1, int(std::lround(m_player.attackPower * strength)));
    auto inside = [&](Point p) {
        const int dx = p.x - pos.x, dy = p.y - pos.y;
        return dx * dx + dy * dy <= radius * radius;
    };
    for (auto it = m_enemies.begin(); it != m_enemies.end();)
    {
        if (it->hp <= 0 || !inside(it->position))
        {
            ++it;
            continue;
        }
        if (m_night.has(Relic::Rime))
            it->frozenMs = 900;
        if (damageEnemy(source, it, Direction::Right, false))
            it = m_enemies.erase(it);
        else
            ++it;
    }
    for (auto it = m_bosses.begin(); it != m_bosses.end() && !m_victory;)
    {
        auto cells = occupiedCells(*it);
        if (it->hp > 0 && std::any_of(cells.begin(), cells.end(), inside) &&
            damageBoss(source, *it, Direction::Right, false))
            it = m_bosses.erase(it);
        else
            ++it;
    }
    rebuildOccupancy();
    flushPendingEliteWaves();
}

void GameWorld::onMelee()
{
    if (m_victory)
        return;
    m_night.charge(7);
    if (m_elapsedMs > m_night.comboUntil)
        m_night.combo = 0;
    m_night.comboUntil = m_elapsedMs + 1450;
    if (++m_night.combo >= m_night.finishAt())
    {
        m_night.combo = 0;
        pulse(PulseKind::Sweep, m_player.position, 2, 1.15);
    }
}

bool GameWorld::tryMelee()
{
    if (m_playerDead || m_victory || m_upgradeChoicePending || m_player.attackCooldownRemainingMs > 0)
        return false;
    for (auto d :
         {m_player.facingDirection, Direction::Left, Direction::Up, Direction::Right, Direction::Down})
    {
        const Point cell = m_player.position + offsetFor(d);
        if (!isOccupied(cell) ||
            std::any_of(m_allies.begin(), m_allies.end(), [&](auto &a) { return a.position == cell; }))
            continue;
        if (tryPlayerAction(d))
            return true;
    }
    return false;
}

bool GameWorld::tryMoonfall()
{
    if (m_playerDead || m_victory || m_upgradeChoicePending || m_night.energy < m_night.capacity())
        return false;
    m_night.energy = 0;
    m_night.traps.clear();
    m_player.invulnerabilityRemainingMs = std::max(850, m_player.invulnerabilityRemainingMs);
    pulse(PulseKind::Moonfall, m_player.position, 5, 6.0);
    return true;
}

bool GameWorld::imminentDanger() const
{
    auto soon = [](int ms) { return ms > 0 && ms <= 280; };
    for (const auto &t : m_night.traps)
        if (soon(t.remaining) && contains(t.cells, m_player.position))
            return true;
    for (const auto &t : m_bossAttackTelegraphs)
        if (soon(t.remainingMs) && contains(t.cells, m_player.position))
            return true;
    for (const auto &b : m_bosses)
        if (b.bossContactTargetId == m_player.id && soon(b.bossContactWindupRemainingMs) &&
            std::max(std::abs(b.position.x - m_player.position.x),
                     std::abs(b.position.y - m_player.position.y)) <= 2)
            return true;
    for (const auto &e : m_enemies)
        if (soon(e.attackWindupRemainingMs) && distance(e.position, m_player.position) == 1)
            return true;
    return false;
}

void GameWorld::collectMotes()
{
    for (auto it = m_night.motes.begin(); it != m_night.motes.end();)
    {
        if (it->remaining <= 0)
        {
            it = m_night.motes.erase(it);
            continue;
        }
        if (distance(it->position, m_player.position) > (m_night.has(Relic::Harvest) ? 4 : 1))
        {
            ++it;
            continue;
        }
        broadcast(PulseKind::Collect, it->position, 1);
        m_player.hp = std::min(m_player.maxHp, m_player.hp + std::max(1, m_player.maxHp / 20));
        m_night.charge(12);
        it = m_night.motes.erase(it);
    }
}

void GameWorld::scheduleTrap(Unit &caster, Point target)
{
    const bool line = caster.role == SpiritRole::Charger;
    const int duration = line ? 780 : 960;
    Trap trap{caster.id, {}, duration, duration, line};
    if (line)
    {
        Point p = caster.position;
        const int dx = target.x - p.x, dy = target.y - p.y;
        Direction dir = std::abs(dx) > std::abs(dy) ? (dx > 0 ? Direction::Right : Direction::Left)
                                                    : (dy > 0 ? Direction::Down : Direction::Up);
        caster.facingDirection = dir;
        for (int i = 0; i < 7; ++i)
        {
            p = p + offsetFor(dir);
            if (!m_map.isPassable(p))
                break;
            trap.cells.push_back(p);
        }
    }
    else
    {
        for (Point d : {Point{0, 0}, Point{-1, 0}, Point{1, 0}, Point{0, -1}, Point{0, 1}})
            trap.cells.push_back(target + d);
    }
    if (!trap.cells.empty())
        m_night.traps.push_back(std::move(trap));
    caster.specialCooldown = 3200 + caster.id % 4 * 250;
}

bool GameWorld::castPattern(Unit &unit, const Unit &target, int delta)
{
    if (unit.role == SpiritRole::Hunter || unit.attackState == AttackState::WindingUp)
        return false;
    unit.specialCooldown = std::max(0, unit.specialCooldown - delta);
    if (std::any_of(m_night.traps.begin(), m_night.traps.end(), [&](auto &v) { return v.caster == unit.id; }))
        return true;
    int d = distance(unit.position, target.position);
    if (unit.specialCooldown > 0 || d < 2 || d > 7 || m_night.traps.size() >= 5)
        return false;
    if (unit.role == SpiritRole::Charger && unit.position.x != target.position.x &&
        unit.position.y != target.position.y)
        return false;
    scheduleTrap(unit, target.position);
    return true;
}

void GameWorld::updateAltar(int delta)
{
    auto &a = m_night.altar;
    if (!a.remaining)
    {
        if (m_elapsedMs < a.nextAt)
            return;
        // Search the reachable neighbourhood, without advancing the draft RNG.
        std::vector<Point> frontier{m_player.position};
        std::set<std::pair<int, int>> seen{{m_player.position.x, m_player.position.y}};
        std::vector<Point> sites;
        for (size_t i = 0; i < frontier.size(); ++i)
        {
            const Point current = frontier[i];
            if (distance(current, m_player.position) == 5)
            {
                if (!isOccupied(current))
                    sites.push_back(current);
                continue;
            }
            for (auto d : {Direction::Left, Direction::Right, Direction::Up, Direction::Down})
            {
                auto n = current + offsetFor(d);
                if (m_map.isPassable(n) && seen.emplace(n.x, n.y).second)
                    frontier.push_back(n);
            }
        }
        a.nextAt = m_elapsedMs + 38000;
        if (!sites.empty())
        {
            a.center = sites[(m_spawnCursor + 7 * a.completed) % sites.size()];
            a.remaining = 13000;
            a.held = 0;
        }
        return;
    }
    const int spent = std::min(delta, a.remaining);
    a.remaining -= spent;
    if (distance(m_player.position, a.center) <= 1)
        a.held += spent;
    else
        a.held = std::max(0, a.held - spent);
    if (a.held < Altar::captureMs)
        return;
    ++a.completed;
    a.remaining = 0;
    ++m_night.redraws;
    m_night.charge(100);
    m_player.hp = std::min(m_player.maxHp, m_player.hp + m_player.maxHp / 4);
    broadcast(PulseKind::Blessing, a.center, 2);
}

void GameWorld::updateNight(int delta)
{
    updateAltar(delta);
    if (m_elapsedMs > m_night.comboUntil)
        m_night.combo = 0;
    for (auto &m : m_night.motes)
        m.remaining -= delta;
    collectMotes();
    for (auto it = m_night.traps.begin(); it != m_night.traps.end();)
    {
        auto caster = std::find_if(m_enemies.begin(), m_enemies.end(),
                                   [&](auto &e) { return e.id == it->caster && e.hp > 0; });
        if (caster == m_enemies.end() || caster->frozenMs > 0)
        {
            it = m_night.traps.erase(it);
            continue;
        }
        it->remaining -= delta;
        if (it->remaining > 0)
        {
            ++it;
            continue;
        }
        for (Point p : it->cells)
            broadcast(PulseKind::Hostile, p, 1);
        if (contains(it->cells, m_player.position))
            damagePlayer(*caster, caster->attackPower * 3 + 6);
        for (auto &ally : m_allies)
            if (contains(it->cells, ally.position))
                ally.hp = std::max(0, ally.hp - caster->attackPower * 3);
        if (it->line && caster->hp > 0)
        {
            for (Point p : it->cells)
            {
                if (isOccupied(p) || !m_map.isPassable(p))
                    break;
                caster->position = p;
            }
            caster->moveCooldownRemainingMs = caster->moveCooldownMs;
            rebuildOccupancy();
        }
        const bool fallen = caster->hp <= 0;
        if (fallen)
        {
            m_enemies.erase(caster);
            rebuildOccupancy();
        }
        it = m_night.traps.erase(it);
        if (m_playerDead || m_upgradeChoicePending)
            return;
    }
    for (auto it = m_night.echoes.begin(); it != m_night.echoes.end();)
    {
        it->remaining -= delta;
        if (it->remaining > 0)
        {
            ++it;
            continue;
        }
        const auto echo = *it;
        it = m_night.echoes.erase(it);
        pulse(PulseKind::Echo, echo.position, echo.radius, 2.5);
        if (m_upgradeChoicePending || m_victory)
            return;
    }
    if (m_night.has(Relic::Orbit) && m_elapsedMs >= m_night.nextOrbit)
    {
        m_night.nextOrbit = m_elapsedMs + 1800;
        pulse(PulseKind::Orbit, m_player.position, 3, 1.2);
    }
}
