#include "Run.h"
namespace rift
{
void Run::spawn(Role role, V at, double delay)
{
    Enemy e;
    e.role = role;
    e.id = ++serial;
    e.delay = delay;
    constexpr double base[] = {23, 16, 33, 65, 375, 3100, 5200, 8600};
    constexpr double radii[] = {15, 12, 17, 23, 29, 43, 39, 48};
    constexpr double speed[] = {90, 159, 64, 69, 82, 83, 69, 99};
    int i = int(role);
    e.r = radii[i];
    e.p = bound(at, e.r + 4);
    e.max = e.hp = base[i] * current().hp * (risk ? 1.22 : 1) *
                   (difficulty == 0   ? .82
                    : difficulty == 1 ? 1.
                                      : 1.31);
    e.speed = speed[i] * (.91 + .044 * room + roll() * .16) *
              (difficulty == 0   ? .9
               : difficulty == 1 ? 1.
                                 : 1.1);
    e.cd = e.boss() ? .65 : .28 + roll() * .74;
    enemies.push_back(e);
}
void Run::populate()
{
    waveCd -= Tick;
    stormCd -= Tick;
    hazardCd -= Tick;
    // Cross the bright lanes between volleys. Their rotation follows the hero's last position.
    if (hazardCd <= 0 && room >= 3)
    {
        hazardCd = (bossRoom() ? 4.7 : 5.6) - room * .19 - (difficulty - 1) * .68;
        V axis = polar(roll() * Pi);
        for (int i = -2; i <= 2; i++)
        {
            V point = player + axis.normal() * (i * 154);
            zone(Shape::Lane, point - axis * 700, point + axis * 700, room >= 7 ? 33 : 26, 1.18,
                 room >= 7 ? 20 : 14);
        }
    }
    if (!huntRoom() && !captureRoom() && !bossRoom() && eliteCount < levelGoal() &&
        elapsed > eliteCount * 4.4)
    {
        ++eliteCount;
        spawn(Role::Sentinel, {player.x < 600 ? 917. : 283., 110 + roll() * 320}, .85);
    }
    if (waveCd <= 0 && enemies.size() < 60)
    {
        ++waves;
        waveCd = current().interval * (risk ? .83 : 1) * std::max(.54, 1. - elapsed * .005);
        int n = bossRoom() ? 1 + room / 4 : 3 + room / 3 + (waves % 4 == 0 ? 3 : 0);
        double angle = roll() * Tau;
        for (int i = 0; i < n; ++i)
        {
            V p = bound(player + polar(angle + i * 2.4) * (275 + roll() * 195), 30);
            if (dist(p, player) < 206)
                p = bound(player - (p - player).unit() * 337, 35);
            double r = roll();
            Role k = Role::Grunt;
            if (room > 1 && r < .17)
                k = Role::Seer;
            else if (room >= 4 && r > .88 && !bossRoom())
                k = Role::Brute;
            else if (r < .42)
                k = Role::Hound;
            spawn(k, p, .55 + i * .065);
        }
    }
    if (stormCd <= 0 && (risk || room >= 4 || elapsed > 34))
    {
        stormCd = (risk ? 1.9 : 2.84) * std::max(.56, 1 - elapsed * .004);
        zone(Shape::Circle, player, player, risk ? 102 : 80, .92, 16);
        if (room >= 5 || risk)
        {
            V p = player + velocity.unit() * 170;
            zone(Shape::Circle, p, p, 80, 1.24, 15);
        }
    }
}
void Run::zone(Shape shape, V a, V b, double radius, double warning, int amount, int owner, double inner)
{
    zones.push_back({shape, a, b, radius, inner, warning, warning, amount, owner});
}
void Run::shoot(V p, V dir, double speed, double damage, int owner, int pierce, double radius)
{
    if (shots.size() < 480)
        shots.push_back({p, dir * speed, radius, owner ? 6. : 1.4, damage, pierce, owner, owner != 0});
}
void Run::fan(Enemy &e, int n, double speed, double offset)
{
    for (int i = 0; i < n; ++i)
        shoot(e.p, polar(offset + Tau * i / n), speed, e.boss() ? 14 : 11, e.id, 0, 8);
}
void Run::attack(Enemy &e)
{
    V d = player - e.p;
    switch (e.role)
    {
    case Role::Seer:
        if (d.length() < 570)
        {
            shoot(e.p, d.unit(), 236, 10, e.id);
            e.cd = 2.02;
            fx(Impact::Bolt, e.p, d.unit(), 36, .22, 1);
        }
        break;
    case Role::Brute:
        if (d.length() < 133)
        {
            zone(Shape::Circle, e.p, e.p, 124, .77, 17, e.id);
            e.stun = .89;
            e.cd = 2;
        }
        break;
    case Role::Sentinel:
        if (e.pattern++ % 2)
        {
            fan(e, 10, 168, d.angle());
            e.cd = 2.02;
        }
        else
        {
            zone(Shape::Rush, e.p, bound(e.p + d.unit() * std::min(515., d.length() + 100), 33), 40, .82, 19,
                 e.id);
            e.stun = .9;
            e.cd = 2.18;
        }
        break;
    default:
        if (d.length() < e.r + 16)
        {
            hurt(e.role == Role::Hound ? 10 : 8, e.p);
            e.knock = d.unit() * -405;
            e.cd = .96;
        }
    }
}
void Run::bossAttack(Enemy &e)
{
    const int turn = e.pattern++;
    bool rage = e.phase > 0;
    V d = player - e.p;
    double angle = d.angle();
    auto rush = [&](double warn) {
        zone(Shape::Rush, e.p, bound(player + d.unit() * 145, e.r), e.r + 15, warn, 23, e.id);
        e.stun = warn + .05;
        e.cd = warn + .84;
    };
    auto ring = [&]() {
        zone(Shape::Circle, e.p, e.p, 139, .85, 20, e.id);
        zone(Shape::Ring, e.p, e.p, 322, 1.52, 19, e.id, 132);
        e.stun = 1.53;
        e.cd = 1.95;
    };
    auto lanes = [&](bool horizontal) {
        int n = horizontal ? 5 : 10;
        double stride = (horizontal ? 540. : 1200.) / n;
        for (int i = 0; i < n; ++i)
        {
            double v = (i + .5) * stride;
            V a = horizontal ? V{0, v} : V{v, 0};
            V b = horizontal ? V{1200, v} : V{v, 540};
            zone(Shape::Lane, a, b, 29, .99 + .064 * i, 18, e.id);
        }
        e.cd = 1.78;
    };
    if (e.role == Role::Ram)
    {
        switch (turn % 4)
        {
        case 0:
        case 1:
            rush(rage ? .65 : .88);
            break;
        case 2:
            ring();
            break;
        default:
            fan(e, rage ? 18 : 12, 182, angle);
            e.cd = 1.34;
        }
    }
    else if (e.role == Role::Weaver)
    {
        switch (turn % 7)
        {
        case 0:
        case 1:
        case 2:
        case 3:
            fan(e, rage ? 12 : 9, 155, turn * .23);
            e.cd = .44;
            break;
        case 4:
            lanes((turn / 7) % 2);
            break;
        case 5:
            zone(Shape::Circle, player, player, 129, .88, 17, e.id);
            e.cd = .86;
            break;
        default:
            ring();
        }
    }
    else
    {
        switch (turn % 6)
        {
        case 0:
            lanes((turn / 6) % 2);
            break;
        case 1:
        case 4:
            rush(rage ? .58 : .74);
            break;
        case 2:
            ring();
            break;
        case 3:
        case 5:
            fan(e, rage ? 22 : 16, 205, angle);
            e.cd = 1.12;
            break;
        }
        if (rage && turn % 2 == 0)
            fan(e, 13, 149, angle + .1);
    }
}
void Run::updateEnemies()
{
    for (auto &e : enemies)
    {
        if (e.hp <= 0)
            continue;
        if (e.delay > 0)
        {
            e.delay -= Tick;
            continue;
        }
        e.hurt = std::max(0., e.hurt - Tick);
        e.orbCd -= Tick;
        if (e.burn > 0)
        {
            e.burn = std::max(0., e.burn - Tick);
            e.ember -= Tick;
            if (e.ember <= 0)
            {
                hit(e, power() * .24, player, 0, false);
                e.ember = .4;
                if (e.hp <= 0)
                    continue;
            }
        }
        if (e.boss() && !e.phase && e.hp < .5 * e.max)
        {
            e.phase = 1;
            fan(e, 16, 206);
            fx(Impact::Enrage, e.p, {}, 185, .68);
        }
        if (e.broken > 0)
        {
            e.broken = std::max(0., e.broken - Tick);
            continue;
        }
        e.cd -= Tick;
        e.p = bound(e.p + e.knock * Tick, e.r);
        e.knock = e.knock * .90;
        if (e.stun > 0)
        {
            e.stun = std::max(0., e.stun - Tick);
            continue;
        }
        V diff = player - e.p;
        double d = diff.length();
        V dir = diff.unit();
        if (e.role == Role::Seer || e.role == Role::Weaver)
            dir = dir * std::clamp((d - 275) / 50, -.82, 1.) + dir.normal() * (e.id % 2 ? .37 : -.37);
        else if (d < e.r + 8)
            dir = dir * -.4;
        if (!e.heavy())
            for (auto &b : enemies)
                if (b.id != e.id && b.delay <= 0)
                {
                    V v = e.p - b.p;
                    double r = e.r + b.r;
                    if (v.dot(v) < r * r)
                        dir = dir + v.unit() * (1. - v.length() / r) * 1.7;
                }
        e.p = bound(e.p + dir * (e.speed * Tick), e.r);
        if (e.cd <= 0)
        {
            if (e.boss())
                bossAttack(e);
            else
                attack(e);
        }
    }
}
} // namespace rift
