#include "Run.h"
namespace rift
{
namespace
{
void decay(double &t)
{
    t = std::max(0., t - Tick);
}
template <typename T, typename Predicate> void prune(std::vector<T> &list, Predicate finished)
{
    list.erase(std::remove_if(list.begin(), list.end(), finished), list.end());
}
} // namespace
void Run::step(Input in)
{
    if (phase != Phase::Fight)
        return;
    bufferedDash |= in.dash;
    bufferedSkill |= in.skill;
    bufferedUlt |= in.ult;
    stats.time += Tick;
    if (freeze > 0)
    {
        decay(freeze);
        return;
    }
    elapsed += Tick;
    for (auto &f : effects)
        f.ttl -= Tick;
    prune(effects, [](auto &f) { return f.ttl <= 0; });
    for (double *timer : {&impact, &injury, &attackPose, &chainTime, &invincible, &skillCd, &attackCd,
                          &overdrive, &healCd, &orbVolley})
        decay(*timer);
    if (!chainTime)
        stats.chain = 0;
    if (clearTimer > 0)
    {
        decay(clearTimer);
        if (!clearTimer)
            endRoom();
        return;
    }
    handleInput(in);
    autoFire(in.aim);
    updateEnemies();
    projectiles();
    pickups();
    cleanup();
    if (hp <= 0)
    {
        phase = Phase::Fallen;
        return;
    }
    if (captureRoom() && dist(player, seal) < 96)
    {
        sealFill += Tick / (room == 2 ? 4. : 5.);
        if (sealFill >= 1)
        {
            fx(Impact::Capture, seal, {}, 210, .56);
            ++progress;
            award(5);
            gain(25);
            invincible = .75;
            if (progress < levelGoal())
                advanceSeal();
        }
    }
    if (progress >= levelGoal())
    {
        clearTimer = bossRoom() ? .94 : .52;
        zones.clear();
        shots.clear();
        for (auto &e : enemies)
            fx(Impact::Death, e.p, {}, e.r, .35);
        enemies.clear();
        fx(Impact::Capture, player, {}, 450, .6);
        return;
    }
    populate();
}
void Run::stagger(Enemy &e, double amount)
{
    if (!e.boss() || e.broken > 0 || e.hp <= 0)
        return;
    e.stagger += amount;
    if (e.stagger >= 100)
    {
        e.stagger = 0;
        e.broken = 1.55 + count(Gift::Ruin);
        e.cd = .4;
        e.stun = 0;
        ++stats.breaks;
        impact = .26;
        freeze = .064;
        // A perfect dodge can break a boss while resolving this same list.
        for (auto &z : zones)
            if (z.owner == e.id)
                z.delay = -1;
        fx(Impact::Shatter, e.p, {}, 150, .76);
        gain(18);
    }
}
void Run::hit(Enemy &e, double amount, V from, double push, bool proc)
{
    if (e.hp <= 0 || e.delay > 0)
        return;
    if (e.broken > 0)
        amount *= count(Gift::Ruin) ? 3. : 2.;
    stats.damage += std::min(amount, e.hp);
    e.hp -= amount;
    if (!e.heavy())
        e.knock = e.knock + (e.p - from).unit() * push;
    if (e.hurt <= 0 || amount > power() || e.hp <= 0)
        fx(Impact::Damage, e.p, {}, e.r, .43, int(std::round(amount)));
    e.hurt = .085;
    if (!proc)
        return;
    if (count(Gift::Burn))
        e.burn = 2.;
    if (e.boss())
    {
        stagger(e, amount / e.max * 42);
        gain(190 * amount / e.max);
    }
    else
        gain(.5);
    if (count(Gift::Chain) && ++hitIndex % 5 == 0)
    {
        V p = e.p;
        int n = 0;
        for (auto &b : enemies)
            if (e.id != b.id && b.hp > 0 && b.delay <= 0 && dist(p, b.p) < 520)
            {
                fx(Impact::Link, p, b.p, 1, .22);
                hit(b, power() * .85, p, 40, false);
                p = b.p;
                if (++n == 3)
                    break;
            }
    }
}
void Run::area(V p, double radius, double damage, Impact kind, double push, bool proc)
{
    fx(kind, p, {}, radius, kind == Impact::Burst ? .65 : .37);
    for (auto &e : enemies)
        if (dist(p, e.p) <= radius + e.r)
            hit(e, damage, p, push, proc);
}
void Run::hurt(int amount, V from)
{
    if (hp <= 0)
        return;
    if (dashTime > 0 && invincible < .3)
    {
        invincible = .34;
        gain(count(Gift::Flow) ? 100 : 30);
        ++stats.perfect;
        stats.score += 100;
        fx(Impact::Parry, player, {}, 105, .55);
        freeze = .047;
        for (auto &e : enemies)
            stagger(e, 12);
    }
    if (invincible > 0 || dashTime > 0)
        return;
    if (shields)
    {
        --shields;
        invincible = .85;
        fx(Impact::Parry, player, {}, 90, .42, 1);
        return;
    }
    const int cost = int(std::round(amount *
                                    (difficulty == 0   ? .68
                                     : difficulty == 1 ? 1.
                                                       : 1.32) *
                                    (risk ? 1.22 : 1) * (1 + .25 * count(Gift::Blood))));
    lastHit = cost;
    hp = std::max(0, hp - cost);
    stats.taken += cost;
    invincible = .78;
    injury = .37;
    impact = .22;
    freeze = .036;
    fx(Impact::Hurt, player, from, 58, .52, cost);
    gain(11);
}
void Run::handleInput(Input in)
{
    if (dashes < dashMax())
    {
        decay(recharge);
        if (!recharge && ++dashes < dashMax())
            recharge = dashPeriod();
    }
    V dir = in.move.length() > .01 ? in.move.unit() : V{};
    if (bufferedDash && dashes && dashTime <= 0)
    {
        if (dashes-- == dashMax())
            recharge = dashPeriod();
        dashDir = dir.length() ? dir : look;
        dashTime = .158;
        passed.clear();
        invincible = std::max(invincible, .18);
        fx(Impact::Dash, player, bound(player + dashDir * 199.5, 24), 1, .31);
    }
    if (bufferedSkill && !skillCd)
    {
        skillCd = skillPeriod();
        well = player;
        wellTime = .47;
        fx(Impact::Charge, well, {}, 231, .47);
    }
    if (bufferedUlt && energy >= 100)
    {
        energy = 0;
        overdrive = 4 + count(Gift::Pulse) * 2;
        invincible = std::max(invincible, .45);
        hp = std::min(maxHp, hp + 10 * count(Gift::Pulse));
        prune(shots, [](auto &s) { return s.hostile; });
        area(player, 735, power() * 4.2, Impact::Burst, 300);
        impact = .32;
        freeze = .055;
        orbVolley = 0;
    }
    bufferedDash = bufferedSkill = bufferedUlt = false;
    decay(dashTime);
    if (dashTime > 0)
    {
        V prev = player;
        player = bound(player + dashDir * (1330 * Tick), 24);
        velocity = dir * 290;
        for (auto &e : enemies)
            if (e.hp > 0 && e.delay <= 0 && lineDistance(e.p, prev, player) < e.r + 29 &&
                std::find(passed.begin(), passed.end(), e.id) == passed.end())
            {
                passed.push_back(e.id);
                hit(e, power() * 2, prev, 160);
                stagger(e, count(Gift::Bloom) ? 35 : 15);
                if (count(Gift::Frost) && !e.heavy())
                    e.stun = 1.2;
                if (count(Gift::Bloom))
                    area(e.p, 100, power() * 1.25, Impact::Blast, 80, false);
            }
    }
    else
    {
        velocity = velocity * .8 + dir * (.2 * (overdrive ? 350 : 294));
        player = bound(player + velocity * Tick, 24);
    }
    if (echoTime)
    {
        decay(echoTime);
        if (!echoTime)
            area(well, 198, power() * 2.1, Impact::Blast);
    }
    if (wellTime)
    {
        decay(wellTime);
        for (auto &e : enemies)
            if (e.hp > 0 && e.delay <= 0 && dist(e.p, well) < 230 + e.r)
            {
                if (!e.heavy())
                {
                    e.p = e.p + (well - e.p) * .04;
                    e.stun = count(Gift::Frost) ? 1.2 : .12;
                }
                if (!wellTime)
                    stagger(e, 16);
            }
        if (!wellTime)
        {
            area(well, 205, power() * 3, Impact::Blast, 255);
            impact = .19;
            freeze = .032;
            if (count(Gift::Echo))
                echoTime = .38;
        }
    }
    if (overdrive > 0 && !orbVolley && count(Gift::Starfall))
    {
        orbVolley = .35;
        for (int i = 0; i < 12; ++i)
            shoot(player, polar(Tau * i / 12 + orbitAngle), 570, power() * .65, 0, 1);
    }
}
void Run::autoFire(V aim)
{
    bool mastery = count(Gift::Mastery);
    double range = reach();
    Enemy *target = nullptr;
    double best = path == Path::Stars ? 635 : path == Path::Blade ? range : range + 55;
    for (auto &e : enemies)
        if (e.hp > 0 && e.delay <= 0)
        {
            double d = dist(player, e.p) - e.r;
            if (d < best)
            {
                best = d;
                target = &e;
            }
        }
    flames.clear();
    orbitAngle += Tick * rate() * 3.6;
    if (path == Path::Wisp)
    {
        int n = mastery ? 6 : 3;
        for (int i = 0; i < n; ++i)
        {
            V p = player + polar(orbitAngle + Tau * i / n) * (range - 40);
            flames.push_back(p);
            for (auto &e : enemies)
                if (e.orbCd <= 0 && e.delay <= 0 && e.hp > 0 && dist(p, e.p) < e.r + 25)
                {
                    hit(e, power() * .91, player, 63);
                    e.orbCd = .19 / rate();
                }
        }
    }
    if (attackCd || !target)
        return;
    look = aim.length() > .01 ? aim.unit() : (target->p - player).unit();
    attackPose = .18;
    ++combo;
    if (path == Path::Blade)
    {
        attackCd = .335 / rate();
        bool spin = combo % 3 == 0;
        double radius = spin ? range * 1.34 : range;
        fx(spin ? Impact::Cleave : Impact::Strike, player, look, radius, .22, combo % 2);
        if (mastery)
            fx(Impact::Strike, player, look * (-1), radius, .24, 1 - combo % 2);
        for (auto &e : enemies)
            if (dist(e.p, player) < radius + e.r)
            {
                if (spin || (e.p - player).unit().dot(look) >= -.18)
                    hit(e, power() * (spin ? 1.92 : 1.32), player, spin ? 165 : 72);
                if (mastery && (spin || (e.p - player).unit().dot(look) < .18))
                    hit(e, power() * 1.12, player, 75);
            }
        if (spin)
        {
            impact = .09;
            freeze = .021;
        }
    }
    else if (path == Path::Stars)
    {
        attackCd = .39 / rate();
        int half = mastery ? 2 : 1;
        for (int i = -half; i <= half; ++i)
            shoot(player, polar(look.angle() + i * .16), 790, power() * (i == 0 ? 1.05 : .46), 0,
                  1 + 2 * count(Gift::Reach), 5);
        fx(Impact::Bolt, player, look, 55, .15);
    }
    else
    {
        attackCd = .59 / rate();
        area(player, range + 55, power() * .92, Impact::Cleave, 46);
    }
}
void Run::projectiles()
{
    for (auto &s : shots)
    {
        s.ttl -= Tick;
        V prev = s.p;
        if (!s.hostile && path == Path::Stars && count(Gift::Mastery) && s.r == 5)
        {
            double nearest = 290;
            V dir;
            for (auto &e : enemies)
                if (e.hp > 0 && e.delay <= 0 && e.id != s.last)
                {
                    V v = e.p - s.p;
                    if (v.length() < nearest && v.unit().dot(s.vel.unit()) > .36)
                    {
                        nearest = v.length();
                        dir = v.unit();
                    }
                }
            if (nearest < 290)
                s.vel = (s.vel + dir * 69).unit() * 790;
        }
        s.p = s.p + s.vel * Tick;
        if (s.hostile)
        {
            if (lineDistance(player, prev, s.p) < s.r + 12)
            {
                hurt(int(s.power), s.p);
                s.ttl = 0;
            }
        }
        else
            for (auto &e : enemies)
                if (e.id != s.last && e.hp > 0 && e.delay <= 0 && lineDistance(e.p, prev, s.p) < s.r + e.r)
                {
                    hit(e, s.power, prev, 40);
                    s.last = e.id;
                    if (s.pierce-- <= 0)
                    {
                        s.ttl = 0;
                        break;
                    }
                }
    }
    prune(shots,
          [](auto &s) { return s.ttl <= 0 || s.p.x < -20 || s.p.x > 1220 || s.p.y < -20 || s.p.y > 560; });
    for (auto &z : zones)
    {
        if (z.delay < 0)
            continue;
        z.delay -= Tick;
        if (z.delay > 0)
            continue;
        double d = lineDistance(player, z.a, z.b);
        if (d <= z.radius + 10 && d + 10 >= z.inner)
            hurt(z.damage, z.a);
        if (z.delay > -1 && z.shape == Shape::Rush)
            for (auto &e : enemies)
                if (e.id == z.owner)
                {
                    e.p = z.b;
                    e.stun = .32;
                }
        fx(Impact::Warning, z.a, z.b, z.radius, .26, int(z.inner));
    }
    prune(zones, [](auto &z) { return z.delay <= 0; });
}
void Run::pickups()
{
    for (auto &o : orbs)
    {
        o.time += Tick;
        double d = dist(o.p, player);
        if (d < 180 || o.time > 3)
            o.p = o.p + (player - o.p).unit() * std::min(d, Tick * (365 + o.time * 160));
        if (d < 24)
        {
            hp = std::min(maxHp, hp + 8);
            fx(Impact::Pickup, player, {}, 30, .48, 8);
            o.time = -1;
        }
    }
    prune(orbs, [](auto &o) { return o.time < 0; });
}
void Run::cleanup()
{
    for (auto &e : enemies)
        if (e.hp <= 0)
        {
            ++stats.kills;
            ++roomKills;
            stats.best = std::max(stats.best, ++stats.chain);
            chainTime = 2.1;
            if (stats.chain == 10 || stats.chain == 25 || stats.chain % 50 == 0)
            {
                fx(Impact::Streak, player, {}, 1, .77, stats.chain);
                gain(8);
                stats.score += stats.chain * 5;
            }
            if (e.boss())
            {
                fx(Impact::Finish, e.p, {}, 252, .88);
                freeze = .09;
                impact = .31;
            }
            stats.score += (e.boss() ? 1600 : e.heavy() ? 250 : 20) + std::min(30, stats.chain) * 2;
            if (huntRoom() || e.heavy())
                ++progress;
            if (e.heavy() || roomKills <= 72)
                award(e.boss() ? 12 : e.heavy() ? 5 : 1);
            gain(2.3);
            fx(Impact::Death, e.p, {}, e.r, .32);
            if (!healCd && count(Gift::Leech))
            {
                hp = std::min(maxHp, hp + 3);
                healCd = 5;
            }
            if (roomKills == 32)
                orbs.push_back({e.p, 0});
            if (count(Gift::Shards) && stats.kills % 3 == 0)
                for (int i = 0; i < 8; ++i)
                    shoot(e.p, polar(i * Tau / 8), 520, power() * .64, 0);
            if (e.burn && count(Gift::Scorch))
                blasts.push_back(e.p);
            prune(zones, [&](auto &z) { return z.owner == e.id; });
        }
    prune(enemies, [](auto &e) { return e.hp <= 0; });
    // Resolve death triggers in a separate pass. Any secondary deaths resolve next tick.
    for (V p : blasts)
        area(p, 105, power() * .94, Impact::Blast, 30, false);
    blasts.clear();
}
} // namespace rift
