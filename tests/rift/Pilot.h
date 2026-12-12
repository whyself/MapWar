#pragma once
#include "rift/Run.h"
namespace rift::pilot
{
// Three input policies. No world mutations, visibility shortcuts or changes to combat stats.
inline Input play(const Run &g, int mode)
{
    Input in{};
    if (!mode)
        return in;
    const Enemy *focus = nullptr;
    double best = 1e6;
    V p = g.player;
    for (auto &e : g.enemies)
        if (e.hp > 0 && e.delay <= 0)
        {
            double k = dist(p, e.p) - (e.heavy() ? 1400 : 0);
            if (k < best)
            {
                best = k;
                focus = &e;
            }
        }
    V aim = focus ? focus->p - p : Center - p;
    double keep = g.path == Path::Stars ? 245 : 94;
    V v = aim.unit() * std::clamp((aim.length() - keep) / 44, -1., 1.) + aim.unit().normal() * .76;
    if (g.captureRoom())
        v = dist(p, g.seal) > 57 ? g.seal - p : (g.seal - p).unit().normal();
    if (mode == 1)
    {
        in.move = v;
        return in;
    }
    bool danger = false;
    for (auto &z : g.zones)
        if (z.delay < .115)
        {
            double d = lineDistance(p, z.a, z.b);
            if (d <= z.radius + 14 && d + 14 >= z.inner)
                danger = true;
        }
    for (auto &s : g.shots)
        if (s.hostile && lineDistance(p, s.p, s.p + s.vel * .092) < s.r + 13)
            danger = true;
    for (auto &e : g.enemies)
        if (!e.heavy() && e.delay <= 0 && e.cd <= 0 && dist(e.p, p) < e.r + 23)
            danger = true;
    in.dash =
        g.invincible <= .02 && g.dashes &&
        (danger || (focus && focus->heavy() && g.dashes >= 2 && aim.length() < 190 && focus->broken <= 0));
    if (in.dash && focus && aim.length() < 220)
        v = aim;
    in.move = v;
    in.skill = focus && aim.length() < 177;
    in.ult = g.energy >= 100 && focus && aim.length() < 480;
    return in;
}
inline int pick(const Run &g)
{
    for (Gift gift : {Gift::Mastery, Gift::Ruin, Gift::Ward, Gift::Pulse, Gift::Power, Gift::Heart,
                      Gift::Haste, Gift::Burn, Gift::Leech, Gift::Chain, Gift::Quick, Gift::Echo})
        for (int i = 0; i < 3; ++i)
            if (g.choices[i] == gift)
                return i;
    return 0;
}
} // namespace rift::pilot
