#pragma once
#include "model/core/Point.h"
#include <vector>
#include <algorithm>

// All timers use simulation milliseconds. No UI clock, rendering dependency or global random state.
enum class Relic
{
    None,
    Blood,
    Echo,
    Gale,
    Rime,
    Harvest,
    Seal,
    Eclipse,
    Orbit,
    Wake
};
enum class PulseKind
{
    Sweep,
    Moonfall,
    Echo,
    Orbit,
    Wake,
    Hostile,
    Collect,
    Ward,
    Perfect,
    Blessing
};
struct Pulse
{
    int sequence;
    PulseKind kind;
    Point center;
    int radius;
};
struct Trap
{
    int caster;
    std::vector<Point> cells;
    int remaining, duration;
    bool line;
};
struct Mote
{
    Point position;
    int remaining;
};
struct EchoPoint
{
    Point position;
    int radius, remaining;
};
struct Altar
{
    Point center;
    int nextAt = 14000, remaining = 0, held = 0, completed = 0;
    static constexpr int captureMs = 2400;
};
struct NightState
{
    Altar altar;
    int redraws = 2, evolutionCredits = 0;
    int energy = 0, combo = 0, comboUntil = 0, nextOrbit = 0, pulseId = 0, perfectDodges = 0;
    int revivals = 1;
    bool ward = false;
    std::vector<Relic> relics;
    std::vector<Pulse> pulses;
    std::vector<Trap> traps;
    std::vector<Mote> motes;
    std::vector<EchoPoint> echoes;
    bool has(Relic r) const { return std::find(relics.begin(), relics.end(), r) != relics.end(); }
    int capacity() const { return has(Relic::Eclipse) ? 70 : 100; }
    int finishAt() const { return has(Relic::Gale) ? 2 : 3; }
    void charge(int count) { energy = std::min(capacity(), energy + count); }
};
