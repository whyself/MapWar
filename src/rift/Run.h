#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>
#include <cstdint>

namespace rift
{
constexpr double Pi = 3.141592653589793, Tau = 2 * Pi, Tick = 1. / 120;
struct V
{
    double x = 0, y = 0;
    V operator+(V b) const { return {x + b.x, y + b.y}; }
    V operator-(V b) const { return {x - b.x, y - b.y}; }
    V operator*(double n) const { return {x * n, y * n}; }
    double dot(V b) const { return x * b.x + y * b.y; }
    double length() const { return std::sqrt(dot(*this)); }
    V unit() const
    {
        double n = length();
        return n > .0001 ? *this * (1 / n) : V{1, 0};
    }
    V normal() const { return {-y, x}; }
    double angle() const { return std::atan2(y, x); }
};
inline V polar(double angle)
{
    return {std::cos(angle), std::sin(angle)};
}
inline double dist(V a, V b)
{
    return (a - b).length();
}
inline double lineDistance(V p, V a, V b)
{
    V d = b - a;
    return dist(p, a + d * std::clamp((p - a).dot(d) / std::max(.001, d.dot(d)), 0., 1.));
}
inline V bound(V p, double margin)
{
    return {std::clamp(p.x, margin, 1200 - margin), std::clamp(p.y, margin, 540 - margin)};
}
constexpr V Center{600, 270};
enum class Phase
{
    Fight,
    Reward,
    Fallen,
    Victory
};
enum class Path
{
    Blade,
    Stars,
    Wisp
};
enum class Role
{
    Grunt,
    Hound,
    Seer,
    Brute,
    Sentinel,
    Ram,
    Weaver,
    Emperor
};
enum class Shape
{
    Circle,
    Ring,
    Lane,
    Rush
};
enum class Impact
{
    Strike,
    Cleave,
    Dash,
    Death,
    Damage,
    Hurt,
    Parry,
    Charge,
    Blast,
    Burst,
    Bolt,
    Rank,
    Link,
    Pickup,
    Shatter,
    Warning,
    Streak,
    Capture,
    Enrage,
    Finish
};
enum class Gift
{
    Power,
    Haste,
    Chain,
    Shards,
    Leech,
    Ward,
    Quick,
    Burn,
    Storm,
    Echo,
    Scorch,
    Reach,
    Flow,
    Frost,
    Pulse,
    Heart,
    Blood,
    Mastery,
    Bloom,
    Ruin,
    Starfall,
    Count
};
struct GiftInfo
{
    const char *name, *effect;
    int art;
    int limit;
};
const GiftInfo &giftInfo(Gift gift);
struct Stage
{
    const char *title, *task;
    int goal;
    double hp, interval;
    Role boss;
};
const Stage &stage(int room);
struct Input
{
    V move, aim;
    bool dash = false, skill = false, ult = false;
};
struct Enemy
{
    int id = 0;
    Role role = Role::Grunt;
    V p, knock;
    double hp = 1, max = 1, r = 16, speed = 0, delay = 0, cd = 0, stun = 0, hurt = 0, burn = 0, ember = 0;
    double stagger = 0, broken = 0, orbCd = 0;
    int pattern = 0, phase = 0;
    bool boss() const { return role >= Role::Ram; }
    bool heavy() const { return role >= Role::Sentinel; }
};
struct Zone
{
    Shape shape;
    V a, b;
    double radius, inner, delay, span;
    int damage, owner;
};
struct Shot
{
    V p, vel;
    double r, ttl, power;
    int pierce, source;
    bool hostile;
    int last = -1;
};
struct Effect
{
    Impact kind;
    V a, b;
    double size, ttl, span;
    int number, id;
};
struct Orb
{
    V p;
    double time;
};
struct Stats
{
    int kills = 0, chain = 0, best = 0, perfect = 0, taken = 0, breaks = 0, score = 0;
    double time = 0, damage = 0;
};
class Run
{
  public:
    Phase phase = Phase::Fight;
    Path path = Path::Blade;
    int difficulty = 1, room = 1, rank = 1, xp = 0, progress = 0, hp = 100, maxHp = 100, dashes = 2,
        shields = 0, redraws = 2;
    int remainingRewards = 0, lastHit = 0, combo = 0, roomKills = 0, cleared = 0;
    bool risk = false, awaken = false;
    V player = Center, look{1, 0}, dashDir, velocity;
    double elapsed = 0, energy = 0, dashTime = 0, recharge = 0, skillCd = 0, invincible = 0, overdrive = 0;
    double freeze = 0, impact = 0, injury = 0, chainTime = 0, sealFill = 0, orbitAngle = 0, attackPose = 0,
           clearTimer = 0;
    V seal, well;
    double wellTime = 0;
    Stats stats;
    unsigned seed = 0;
    std::array<int, int(Gift::Count)> upgrades{};
    std::array<Gift, 3> choices{};
    std::vector<Enemy> enemies;
    std::vector<Zone> zones;
    std::vector<Shot> shots;
    std::vector<Effect> effects;
    std::vector<Orb> orbs;
    std::vector<V> flames;
    void start(unsigned worldSeed, Path style, int mode);
    void step(Input in);
    bool take(int index, bool wager = false);
    bool redraw();
    int count(Gift g) const { return upgrades[int(g)]; }
    int required() const { return 5 + rank * 2; }
    int dashMax() const { return 2 + count(Gift::Quick); }
    double dashPeriod() const { return 2.65 - .2 * count(Gift::Quick); }
    double skillPeriod() const { return 4.8 - count(Gift::Storm) * .85; }
    double power() const;
    double rate() const;
    double reach() const;
    bool bossRoom() const { return room % 3 == 0; }
    bool captureRoom() const { return room == 2 || room == 7; }
    bool huntRoom() const { return room == 1 || room == 5; }
    const Stage &current() const { return stage(room); }
    const Enemy *boss() const;
    int effectId() const { return eventId; }
    int levelGoal() const { return current().goal; }

  private:
    std::mt19937 random;
    int serial = 0, eventId = 0, waves = 0, eliteCount = 0, hitIndex = 0;
    double hazardCd = 0, attackCd = 0, waveCd = 0, stormCd = 0, healCd = 0, echoTime = 0, orbVolley = 0;
    bool bufferedDash = false, bufferedSkill = false, bufferedUlt = false;
    std::vector<int> passed;
    std::vector<V> blasts;
    double roll() { return random() / 4294967296.; }
    void beginRoom();
    void populate();
    void spawn(Role role, V at, double delay = .54);
    void rollGifts(bool replace);
    void endRoom();
    void updateEnemies();
    void attack(Enemy &e);
    void bossAttack(Enemy &e);
    void autoFire(V aim);
    void handleInput(Input in);
    void projectiles();
    void cleanup();
    void pickups();
    void zone(Shape shape, V a, V b, double radius, double warning, int amount, int owner = 0,
              double inner = 0);
    void shoot(V p, V dir, double speed, double damage, int owner, int pierce = 0, double radius = 7);
    void fan(Enemy &e, int n, double speed, double offset = 0);
    void hit(Enemy &e, double damage, V from, double push = 0, bool proc = true);
    void area(V center, double radius, double damage, Impact fx, double push = 100, bool proc = true);
    void hurt(int amount, V from);
    void gain(double amount);
    void fx(Impact kind, V a, V b = {}, double size = 1, double life = .3, int number = 0);
    void advanceSeal();
    void award(int amount);
    void stagger(Enemy &e, double amount);
};
} // namespace rift
