#include "BattleField.h"
#include "Actors.h"
#include "model/ai/BossSystem.h"
#include "controller/GameController.h"
#include <QPainterPath>
#include <QCache>
#include <algorithm>
#include <cmath>

namespace
{
const QColor gold(255, 211, 123), jade(93, 255, 232), scarlet(255, 75, 48), white(255, 248, 219);
QPointF xy(Point v)
{
    return QPointF(v.x, v.y);
}
double ease(double f)
{
    return 1 - std::pow(1 - std::clamp(f, 0., 1.), 3);
}
void ring(QPainter &p, QPointF center, double r, QColor color, double w = 1)
{
    p.setPen(QPen(color, w));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(center, r, r);
}
void centered(QPainter &p, QPointF at, QString text, QColor color, int size)
{
    // Cache recurring damage values and warnings. A bounded cache also handles
    // non-repeating high-damage numbers without growing throughout a run.
    static thread_local QCache<QString, QImage> labels(192);
    const auto key = text + QString::number(color.rgba()) + "/" + QString::number(size);
    auto image = labels.object(key);
    if (!image)
    {
        QFont font("Microsoft YaHei");
        font.setBold(true);
        font.setPixelSize(size * 2);
        const QFontMetrics metrics(font);
        auto dimensions = metrics.size(Qt::TextSingleLine, text) + QSize(14, 12);
        image = new QImage(dimensions, QImage::Format_ARGB32_Premultiplied);
        image->fill(Qt::transparent);
        QPainter glyph(image);
        glyph.setFont(font);
        glyph.setPen(QColor(3, 15, 20));
        glyph.drawText(image->rect().translated(2, 4), Qt::AlignCenter, text);
        glyph.setPen(color);
        glyph.drawText(image->rect(), Qt::AlignCenter, text);
        glyph.end();
        labels.insert(key, image);
    }
    const auto bounds = QSizeF(image->size()) * .5;
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRectF(at - QPointF(bounds.width() * .5, bounds.height() * .5), bounds), *image);
    p.restore();
}
} // namespace
BattleField::BattleField() : floor(":/MapWar/assets/eclipse/court.png")
{
    setOpaquePainting(true);
    floor = floor.convertToFormat(QImage::Format_RGB32);
}
void BattleField::fx(Kind kind, QPointF at, int life, QColor color, double size, QPointF to, QString text)
{
    effects.push_back({kind, at, to, now, life, size, color, text});
}
double BattleField::cellSize() const
{
    return std::max(20., std::min(width() / 21., height() / 12.));
}

// Capture a self-contained presentation snapshot on the GUI thread. The render
// thread only sees this copy during Qt Quick's synchronized paint phase.
void BattleField::sync(QObject *controller, int delta, bool reset, bool reduced)
{
    auto *game = qobject_cast<GameController *>(controller);
    if (!game)
        return;
    const auto &world = game->world();
    if (reset)
    {
        groundDirty = true;
        lastPulse = 0;
        charged = false;
        actors.clear();
        effects.clear();
        warnings.clear();
        now = frame = combat = dash = cast = blast = guard = landing = broken = 0;
        shakeUntil = hurtUntil = rushUntil = 0;
    }
    now += delta;
    ++frame;
    reducedMotion = reduced;
    effects.erase(
        std::remove_if(effects.begin(), effects.end(), [&](auto &e) { return now >= e.born + e.life; }),
        effects.end());
    const auto player = world.player().id;
    const auto &night = world.night();
    traps = night.traps;
    motes = night.motes;
    ward = night.ward;
    orbit = night.has(Relic::Orbit);
    altar = night.altar;
    bool ready = night.energy >= night.capacity();
    if (ready && !charged)
        emit sound("ready");
    charged = ready;
    for (const auto &signal : night.pulses)
    {
        if (signal.sequence <= lastPulse)
            continue;
        lastPulse = signal.sequence;
        const auto center = xy(signal.center);
        switch (signal.kind)
        {
        case PulseKind::Blessing:
            fx(Level, center, 1250, gold, 2, {}, "祭坛点亮  ·  重抽 +1");
            emit sound("level");
            break;
        case PulseKind::Perfect:
            fx(Level, center, 790, gold, 1, {}, "完美闪避   +25");
            emit sound("ready");
            break;
        case PulseKind::Collect:
            fx(Soul, center, 430, jade, 1, xy(world.player().position));
            emit sound("pickup");
            break;
        case PulseKind::Ward:
            fx(Guard, center, 400, gold, 1, center);
            emit sound("parry");
            break;
        case PulseKind::Hostile:
            fx(Impact, center, 285, scarlet);
            break;
        case PulseKind::Moonfall:
            fx(Moon, center, 650, jade, signal.radius);
            shakeUntil = now + 140;
            emit sound("moon");
            break;
        case PulseKind::Echo:
            fx(Blast, center, 375, gold, signal.radius);
            emit sound("burst");
            break;
        default:
            fx(Halo, center, 395,
               night.has(Relic::Rime)            ? QColor(136, 214, 255)
               : signal.kind == PulseKind::Orbit ? gold
                                                 : jade,
               signal.radius);
            emit sound("sweep");
            break;
        }
    }
    if (auto e = world.lastDashEvent(); e && dash != e->sequence)
    {
        dash = e->sequence;
        rushUntil = now + 230;
        const bool piercing = world.hasAdvancedDash();
        fx(piercing ? Piercing : Dash, xy(e->startPosition), piercing ? 470 : 310, piercing ? gold : jade, 1,
           xy(e->endPosition));
        emit sound(piercing ? "pierce" : "dash");
    }
    bool injured = false, advanced = false;
    auto capture = [&](const Unit &u) {
        auto [it, fresh] = actors.try_emplace(u.id);
        auto &a = it->second;
        const auto dest = xy(u.position);
        const bool hero = u.id == player, boss = u.kind == UnitKind::Boss;
        if (fresh)
        {
            a.pos = a.from = dest;
            if (boss)
                emit sound("boss");
            if (u.kind == UnitKind::Ally)
            {
                fx(Ghost, dest, 560, jade);
                emit sound("spirit");
            }
        }
        else
        {
            if (dest != xy(a.unit.position))
            {
                a.from = a.pos;
                a.moved = now;
                a.duration = hero ? (rushUntil > now ? 210 : u.moveCooldownMs) : (boss ? 380 : 265);
            }
            if (hero && u.level > a.unit.level)
                advanced = true;
            if (boss && u.bossAreaWindupRemainingMs && !a.unit.bossAreaWindupRemainingMs)
                emit sound("fuse");
            if (boss && !u.bossAreaWindupRemainingMs && a.unit.bossAreaWindupRemainingMs)
            {
                fx(Wave, dest, 450, scarlet, BalanceConfig::bossAreaRadius);
                emit sound("burst");
            }
            const int lost = a.unit.hp - u.hp;
            if (lost > 0 && (lost > 2 || now - a.hit > 370))
            {
                a.hit = now;
                injured |= hero;
                fx(Spark, dest, 485,
                   hero                  ? scarlet
                   : u.poisonRemainingMs ? QColor(234, 135, 255)
                                         : white,
                   1, {}, QString::number(lost));
            }
        }
        a.unit = u;
        a.lastSeen = frame;
        const double fraction = std::clamp(double(now - a.moved) / a.duration, 0., 1.);
        // Ordinary steps keep their velocity across cell boundaries. A short
        // ease at the end avoids the old stop/start rhythm when holding a key.
        const double f =
            hero && rushUntil > now ? ease(fraction) : fraction + .095 * std::sin(3.14159265 * fraction);
        a.pos = a.from + (dest - a.from) * f;
    };
    capture(world.player());
    for (auto &u : world.enemies())
        capture(u);
    for (auto &u : world.allies())
        capture(u);
    for (auto &u : world.bosses())
        capture(u);
    camera = actors.at(player).pos;
    if (injured)
    {
        hurtUntil = now + 260;
        shakeUntil = now + 96;
        emit sound("hurt");
    }
    if (advanced)
    {
        fx(Level, camera, 810, gold, 1, {}, QString("LV. %1").arg(world.playerLevel()));
        emit sound("level");
    }
    bool strike = false;
    for (auto &e : world.recentCombatEvents())
    {
        if (e.sequence <= combat)
            continue;
        combat = e.sequence;
        auto it = actors.find(e.attackerId);
        if (it != actors.end())
        {
            it->second.strike = now;
            it->second.unit.facingDirection = e.direction;
        }
        if (e.attackerId == player && !strike && rushUntil <= now)
        {
            strike = true;
            fx(Slash, xy(e.attackerPosition), 190, white, 1, xy(offsetFor(e.direction)));
        }
    }
    if (strike)
        emit sound("hit");
    for (auto it = actors.begin(); it != actors.end();)
    {
        if (it->second.lastSeen == frame)
        {
            ++it;
            continue;
        }
        auto &a = it->second;
        if (a.unit.kind != UnitKind::Ally && (a.pos - camera).manhattanLength() < 24)
            fx(Fall, a.pos, 510, a.unit.kind == UnitKind::Ally ? jade : gold, a.unit.footprintSize, {},
               QString::number(a.unit.hp));
        it = actors.erase(it);
    }
    if (auto e = world.lastRetributionEvent(); e && guard != e->sequence)
    {
        guard = e->sequence;
        fx(Guard, xy(e->playerPosition), 310, gold, 1, xy(e->attackerPosition));
        emit sound("parry");
    }
    if (auto e = world.lastFlashBombCastEvent(); e && cast != e->sequence)
    {
        cast = e->sequence;
        emit sound("fuse");
        for (auto c : e->centers)
            fx(Charge, xy(c), e->fuseMs, gold, e->range, xy(e->origin));
    }
    if (auto e = world.lastFlashBombDetonationEvent(); e && blast != e->sequence)
    {
        blast = e->sequence;
        shakeUntil = now + 155;
        emit sound("burst");
        for (auto c : e->centers)
            fx(Blast, xy(c), 420, e->evolved ? QColor(255, 91, 33) : gold, e->range);
        if (e->evolved)
        {
            fx(Ember, xy(e->origin), 530, gold, e->range + 1);
            emit sound("pierce");
        }
    }
    if (auto e = world.lastBossLandingEvent(); e && landing != e->sequence)
    {
        landing = e->sequence;
        shakeUntil = now + 240;
        fx(Wave, xy(e->position), 650, scarlet, e->radius);
        emit sound("burst");
    }
    if (auto e = world.lastStoneBreakEvent(); e && broken != e->sequence)
    {
        broken = e->sequence;
        groundDirty = true;
        for (auto c : e->cells)
            fx(Debris, xy(c), 440, QColor(136, 178, 172));
    }
    warnings = world.bossAttackTelegraphs();
    for (const auto &boss : world.bosses())
    {
        if (boss.bossEntryRemainingMs > 0)
            warnings.push_back(
                {boss.id, BossSystem::attackAreaCells(boss.position), boss.bossEntryRemainingMs});
    }
    if (groundDirty || std::abs(camera.x() - groundCenter.x()) > 3 ||
        std::abs(camera.y() - groundCenter.y()) > 3 ||
        courtyard.width() != int(std::ceil(width() + 8 * cellSize())) ||
        courtyard.height() != int(std::ceil(height() + 8 * cellSize())))
    {
        groundCenter = QPointF(std::round(camera.x()), std::round(camera.y()));
        groundDirty = true;
        int rx = int(width() / cellSize() / 2) + 7, ry = int(height() / cellSize() / 2) + 7;
        stones.clear();
        for (int y = int(camera.y()) - ry; y <= int(camera.y()) + ry; y++)
            for (int x = int(camera.x()) - rx; x <= int(camera.x()) + rx; x++)
                if (!world.map().isPassable({x, y}))
                    stones.push_back({x, y});
    }
    update();
}

void BattleField::drawUnit(QPainter &p, const Actor &a)
{
    const auto &u = a.unit;
    const bool hero = u.kind == UnitKind::Player, boss = u.kind == UnitKind::Boss;
    const double t = now * .001, walk = double(now - a.moved) / a.duration;
    const double stride =
        walk < 1 ? std::sin(walk * 3.14159) * (u.position.x % 2 == u.position.y % 2 ? 1 : -1) : 0;
    const double hit = std::max(0., 1 - (now - a.hit) / 135.);
    const double beat = std::clamp((now - a.strike) / 160., 0., 1.);
    const double swing = std::sin(beat * 3.14159) * (1.4 - beat * .85);
    p.save();
    p.translate((a.pos - camera) * 64);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(1, 9, 16, 154));
    if (hero || boss)
        p.drawEllipse(QPointF(0, 19), boss ? 77 : 24, boss ? 37 : 10);
    if (hero)
    {
        Art::glow(p, {}, 80, QColor(58, 250, 242, 67));
        ring(p, {0, 16}, 26 + std::sin(t * 3) * 2, jade, 1.4);
        if (ward)
            ring(p, {}, 42, gold, 1.7);
        if (charged || orbit)
        {
            p.save();
            p.rotate(t * 110);
            for (int i = 0; i < 3; i++)
            {
                p.rotate(120);
                Art::glow(p, {0, 42}, 13, charged ? jade : gold);
                p.setBrush(white);
                p.drawEllipse(QPointF(0, 42), 2.5, 2.5);
            }
            p.restore();
        }
        if (u.invulnerabilityRemainingMs > 0)
            ring(p, {}, 39, gold, 2.5);
    }
    if (boss && u.bossEntryRemainingMs > 0)
    {
        const double f = double(u.bossEntryRemainingMs) / u.bossEntryDurationMs;
        ring(p, {}, 90 + 350 * f, scarlet, 4);
        p.translate(0, -620 * f * f);
    }
    p.translate(xy(offsetFor(u.facingDirection)) * swing * (hero ? 15 : 10));
    if (hero)
        Art::fox(p, u.facingDirection, t, stride, swing, rushUntil > now ? 1 : 0);
    else if (boss)
        Art::spirit(p, u, t, stride, swing);
    else
    {
        // Shared animation frames only for the tiny masks. World position,
        // step arc, strike direction and elemental hit feedback remain continuous.
        const int phase = (now / 92 + u.id) % 10;
        const int tint = u.frozenMs > 0 ? 2 : u.poisonRemainingMs > 0 ? 1 : 0;
        const int key =
            phase +
            10 * (int(u.role) + 3 * (int(u.kind) + 5 * (tint + 3 * int(u.attackWindupRemainingMs > 0))));
        auto &image = spirits[key];
        if (image.isNull())
        {
            image = QImage(spriteSize, spriteSize, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter sprite(&image);
            sprite.setRenderHint(QPainter::Antialiasing);
            sprite.translate(spriteSize * .5, spriteSize * .5);
            sprite.scale(spriteSize / 96., spriteSize / 96.);
            sprite.setBrush(QColor(1, 9, 16, 154));
            sprite.setPen(Qt::NoPen);
            sprite.drawEllipse(QPointF(0, 19), 24, 10);
            Unit pose = u;
            pose.id = 0;
            pose.facingDirection = Direction::Down;
            const double moment = phase * .08976;
            sprite.translate(0, -std::sin(moment * 4) * 2.3);
            Art::spirit(sprite, pose, moment, 0, 0);
        }
        const auto pixel =
            p.deviceTransform().map(QPointF(offsetFor(u.facingDirection).x * 1.4,
                                            std::sin(t * 4 + u.id) * 2.3 + 3 * swing - 5 * std::abs(stride)));
        p.save();
        p.resetTransform();
        const auto factor = p.deviceTransform().m11();
        p.scale(1. / factor, 1. / factor);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.drawImage(pixel.toPoint() - QPoint(spriteSize / 2, spriteSize / 2), image);
        p.restore();
    }
    if (u.frozenMs > 0)
    {
        p.setPen(QPen(QColor(166, 241, 255), 1.6));
        p.setBrush(QColor(85, 181, 255, 96));
        p.drawPolygon(QPolygonF{{-24, 16}, {-17, -20}, {0, -37}, {22, -19}, {25, 17}, {1, 23}});
    }
    if (hit > 0)
        Art::glow(p, {}, boss ? 105 : 32, QColor(255, 235, 177, int(hit * 220)));
    if (!hero && !boss && u.hp < u.maxHp)
    {
        p.fillRect(-19, -34, 38, 5, QColor(5, 14, 24));
        p.fillRect(-18, -33, 36. * u.hp / u.maxHp, 3,
                   u.poisonRemainingMs        ? QColor(222, 137, 255)
                   : u.kind == UnitKind::Ally ? jade
                                              : scarlet);
    }
    if (!hero && (u.attackWindupRemainingMs || u.bossContactWindupRemainingMs))
        centered(p, {0, boss ? -119. : -45.}, "!", gold, 24);
    p.restore();
}

void BattleField::drawEffect(QPainter &p, const Effect &e)
{
    const double f = double(now - e.born) / e.life, travel = ease(f), fade = 1 - f;
    const auto loc = (e.at - camera) * 64;
    const double reach = e.size + 2;
    if (e.kind != Piercing && e.kind != Dash &&
        (std::abs(loc.x()) > (width() * .5 / cellSize() + reach) * 64 ||
         std::abs(loc.y()) > (height() * .5 / cellSize() + reach) * 64))
        return;
    p.save();
    p.translate(loc);
    p.setOpacity(std::min(1., fade * 1.6));
    const auto target = (e.to - e.at) * 64;
    if (e.kind == Halo || e.kind == Moon)
    {
        const bool moon = e.kind == Moon;
        const double r = (e.size + .40) * 64 * ease(std::min(f * 1.65, 1.));
        if (moon)
        {
            Art::glow(p, {}, r + 1, QColor(71, 255, 240, int(fade * 140)));
            ring(p, {}, r, gold, fade * 5);
            ring(p, {}, r * .83, jade, 2);
        }
        p.rotate(f * 175);
        const int arms = moon ? 8 : 3;
        for (int i = 0; i < arms; ++i)
        {
            p.rotate(360. / arms);
            QPainterPath arc;
            arc.moveTo(-r * .42, -r * .84);
            arc.quadTo(r * .3, -r * 1.35, r * .79, -r * .5);
            arc.quadTo(r * .25, -r * 1.16, -r * .42, -r * .84);
            p.fillPath(arc, i % 2 ? white : e.color);
            if (moon)
            {
                p.setPen(QPen(gold, 2));
                p.drawLine(QPointF(0, -r * .87), QPointF(0, -r * 1.04));
            }
        }
    }
    else if (e.kind == Impact)
    {
        Art::glow(p, {}, 45, QColor(255, 77, 31, 207));
        ring(p, {}, travel * 32, scarlet, 2.5);
    }
    else if (e.kind == Soul || e.kind == Ghost)
    {
        if (e.kind == Soul)
            p.translate(target * travel);
        Art::glow(p, {}, 48, QColor(74, 252, 176, 155));
        for (int i = 0; i < 3; ++i)
        {
            p.rotate(120);
            p.setBrush(jade);
            p.drawEllipse(QPointF(std::sin(f * 9) * 10, -travel * 42), 3, 6);
        }
        ring(p, {}, travel * 31, jade, 2);
        if (e.kind == Ghost)
            centered(p, {0, -34 - 34 * f}, "转生", jade, 16);
    }
    else if (e.kind == Piercing)
    {
        const double len = std::hypot(target.x(), target.y());
        p.rotate(std::atan2(target.y(), target.x()) * 57.29578);
        QLinearGradient tint(0, 0, len, 0);
        tint.setColorAt(0, QColor(79, 245, 208, 18));
        tint.setColorAt(.62, jade);
        tint.setColorAt(1, white);
        p.setPen(Qt::NoPen);
        p.setBrush(tint);
        const double x = len * std::min(1., travel * 1.3), tail = x * f;
        p.drawPolygon(QPolygonF{{tail, -16 * fade}, {x + 40, 0}, {tail, 16 * fade}});
        for (int i = 0; i < 6; ++i)
        {
            double pos = x - i * len * .13;
            if (pos < tail)
                break;
            p.setPen(QPen(i % 2 ? jade : gold, 2.4));
            p.drawLine(QPointF(pos - 25, -25), QPointF(pos, 0));
            p.drawLine(QPointF(pos - 25, 25), QPointF(pos, 0));
        }
    }
    else if (e.kind == Ember)
    {
        for (int i = 0; i < 4; ++i)
        {
            p.rotate(90);
            p.setPen(QPen(gold, 9 * fade));
            p.drawLine(QPointF(), QPointF(e.size * 64 * travel, 0));
        }
    }
    else if (e.kind == Slash)
    {
        p.rotate(std::atan2(e.to.y(), e.to.x()) * 57.2958 - 60 + travel * 100);
        QPainterPath arc;
        arc.moveTo(22, -74);
        arc.cubicTo(112, -38, 86, 50, 7, 77);
        arc.cubicTo(69, 40, 90, -24, 22, -74);
        p.fillPath(arc, e.color);
        p.scale(.87, .87);
        p.fillPath(arc, jade);
    }
    else if (e.kind == Dash || e.kind == Guard)
    {
        if (e.kind == Guard)
            ring(p, {}, 27 + travel * 31, gold, 4 * fade);
        for (int i = 0; i < 4; ++i)
        {
            p.setPen(QPen(i ? e.color : white, (i ? 3 : 12) * fade, Qt::SolidLine, Qt::RoundCap));
            const auto d = target.isNull() ? QPointF()
                                           : QPointF(-target.y(), target.x()) /
                                                 std::hypot(target.x(), target.y()) * (i - 1) * 7;
            p.drawLine(d + target * f, d + target);
        }
    }
    else if (e.kind == Charge)
    {
        int r = int(e.size);
        for (int y = -r; y <= r; ++y)
            for (int x = -r + std::abs(y); x <= r - std::abs(y); ++x)
                p.fillRect(x * 64 - 31, y * 64 - 31, 62, 62, QColor(255, 172, 45, 72));
        const double h = std::min(1., f * 2);
        if (!target.isNull())
            p.translate(target * (1 - h) + QPointF(0, -std::sin(h * 3.14159) * 85));
        Art::glow(p, {}, 52, QColor(255, 99, 22, 194));
        ring(p, {}, 23 - 15 * f, gold, 3);
        p.rotate(180 * f);
        p.fillRect(-8, -8, 16, 16, white);
    }
    else if (e.kind == Wave || e.kind == Blast || e.kind == Level)
    {
        double r = travel * (e.size + .45) * 64;
        ring(p, {}, r, e.color, 7 * fade);
        ring(p, {}, r * .90, white, 1.6);
        if (e.kind == Blast)
        {
            Art::glow(p, {}, r + 25, QColor(255, 116, 23, 190));
            p.save();
            p.rotate(89 * travel);
            for (int j = 0; j < 14; ++j)
            {
                p.rotate(360. / 14);
                const double length = r * (.7 + .28 * std::sin(3.6 * j));
                QPainterPath flame;
                flame.moveTo(7, -length * .22);
                flame.quadTo(32, -length * .56, -11, -length);
                flame.quadTo(15, -length * .76, -12, -length * .25);
                flame.closeSubpath();
                p.fillPath(flame, j % 2 ? QColor(255, 116, 37, 194) : QColor(255, 238, 136, 215));
            }
            p.restore();
        }
        if (e.kind == Level)
            centered(p, {0, -61 - 32 * f}, e.label, gold, 24);
    }
    if (e.kind == Spark || e.kind == Debris || e.kind == Fall || e.kind == Blast)
    {
        p.setPen(Qt::NoPen);
        const int fragments = effects.size() > 10 ? 4 : (e.kind == Spark ? 5 : 11);
        for (int j = 0; j < fragments; ++j)
        {
            const double a = j * 2.4 + e.born, r = (12 + j % 6 * 6) * travel * e.size + 8;
            if (effects.size() > 10)
            {
                p.fillRect(QRectF(r * std::cos(a), r * std::sin(a), 4, 3), j % 2 ? white : e.color);
                continue;
            }
            p.save();
            p.translate(r * std::cos(a), r * std::sin(a) + (e.kind == Debris ? 46 * f * f : 0));
            p.rotate(57.3 * a + f * 75);
            p.setBrush(j % 3 ? e.color : white);
            p.drawRect(QRectF(-3, -1, fade * 11, fade * (e.kind == Debris ? 7 : 3)));
            p.restore();
        }
        if (!e.label.isEmpty())
            centered(p, {9 + 12 * f, -28 - travel * 37}, e.label, e.color, 20);
    }
    p.restore();
}

void BattleField::drawCourtyard(QPainter &dest, double scale)
{
    if (groundDirty)
    {
        const QSize pixels(int(std::ceil(width() + 8 * cellSize())),
                           int(std::ceil(height() + 8 * cellSize())));
        if (courtyard.size() != pixels)
            courtyard = QImage(pixels, QImage::Format_RGB32);
        QPainter p(&courtyard);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(pixels.width() * .5, pixels.height() * .5);
        p.scale(scale, scale);
        const double w = pixels.width() * .5 / scale, h = pixels.height() * .5 / scale;
        constexpr int size = 832;
        const int ox = int(std::round(groundCenter.x() * 64)), oy = int(std::round(groundCenter.y() * 64));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        for (int y = int(std::floor((oy - h - 6) / size)); y * size < oy + h + 6; ++y)
            for (int x = int(std::floor((ox - w - 6) / size)); x * size < ox + w + 6; ++x)
            {
                p.save();
                p.translate(x * size - ox + size / 2, y * size - oy + size / 2);
                p.scale(x % 2 ? -1 : 1, y % 2 ? -1 : 1);
                p.drawImage(QRect(-size / 2, -size / 2, size + 1, size + 1), floor);
                p.restore();
            }
        // Fine intersections mark exact movement cells independently of the paving.
        for (int y = int(groundCenter.y() - h / 64) - 1; y <= groundCenter.y() + h / 64 + 1; ++y)
            for (int x = int(groundCenter.x() - w / 64) - 1; x <= groundCenter.x() + w / 64 + 1; ++x)
            {
                const QPointF v = (QPointF(x + .5, y + .5) - groundCenter) * 64;
                p.fillRect(QRectF(v.x() - 1, v.y() - 1, 2, 2), QColor(168, 237, 224, 43));
            }
        for (auto s : stones)
        {
            p.save();
            p.translate((xy(s) - groundCenter) * 64);
            Art::stone(p, int((unsigned(s.x) * 2654435761u ^ unsigned(s.y) * 905441u) % 101), now * .001);
            p.restore();
        }
        groundDirty = false;
    }
    dest.save();
    dest.scale(1. / scale, 1. / scale);
    auto top =
        (groundCenter - camera) * cellSize() - QPointF(courtyard.width() * .5, courtyard.height() * .5);
    dest.drawImage(top, courtyard);
    dest.restore();
}

void BattleField::paint(QPainter *painter)
{
    auto &p = *painter;
    if (actors.empty())
    {
        p.fillRect(boundingRect(), QColor(6, 23, 32));
        return;
    }
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(width() / 2, height() / 2);
    if (!reducedMotion && shakeUntil > now)
        p.translate(std::sin(now * 1.19) * 4, std::cos(now * .72) * 3);
    const double scale = cellSize() / 64;
    p.scale(scale, scale);
    const double w = width() / (2 * scale), h = height() / (2 * scale);
    const int target = std::clamp(int(std::round(96 * p.deviceTransform().m11())), 30, 240);
    if (spriteSize != target)
    {
        spirits.clear();
        spriteSize = target;
    }
    drawCourtyard(p, scale);
    if (altar.remaining > 0)
    {
        const auto dir = (xy(altar.center) - camera) * 64;
        const double bound = std::max(std::abs(dir.x()) / (w - 70), std::abs(dir.y()) / (h - 150));
        p.save();
        p.translate(dir / std::max(1., bound));
        if (bound > 1)
        {
            p.rotate(std::atan2(dir.y(), dir.x()) * 57.29578);
            p.setBrush(jade);
            p.setPen(QPen(white, 2));
            p.drawPolygon(QPolygonF{{18, 0}, {-11, -12}, {-4, 0}, {-11, 12}});
        }
        else
        {
            Art::glow(p, {}, 106, QColor(45, 226, 205, 95));
            for (auto d : {QPointF(), QPointF(1, 0), QPointF(-1, 0), QPointF(0, 1), QPointF(0, -1)})
            {
                p.setPen(QPen(QColor(121, 234, 202, 148), 1.3));
                p.setBrush(QColor(53, 192, 178, 36));
                p.drawRect(QRectF(d.x() * 64 - 30, d.y() * 64 - 30, 60, 60));
            }
            p.save();
            p.rotate(now * .045);
            ring(p, {}, 57, jade, 1.4);
            for (int i = 0; i < 8; ++i)
            {
                p.rotate(45);
                p.setBrush(gold);
                p.drawPolygon(QPolygonF{{0, -67}, {-4, -57}, {0, -51}, {4, -57}});
            }
            p.restore();
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(gold, 6));
            p.drawArc(QRectF(-64, -64, 128, 128), 90 * 16, -int(5760. * altar.held / Altar::captureMs));
            if (dir.manhattanLength() > 64)
                centered(p, {0, -6}, "祭", gold, 35);
        }
        p.restore();
    }
    for (const auto &m : motes)
    {
        QPointF v = (xy(m.position) - camera) * 64 + QPointF(0, std::sin(now * .006 + m.position.x) * 5);
        p.save();
        p.translate(v);
        p.setOpacity(std::clamp(m.remaining / 1500., 0., 1.));
        Art::glow(p, {}, 31, QColor(20, 246, 190, 165));
        p.rotate(45);
        p.setPen(QPen(white, 1.6));
        p.setBrush(jade);
        p.drawRect(-6, -6, 12, 12);
        p.restore();
    }
    for (const auto &trap : traps)
    {
        const double f = 1 - double(trap.remaining) / trap.duration;
        for (auto cell : trap.cells)
        {
            const auto v = (xy(cell) - camera) * 64;
            p.fillRect(QRectF(v.x() - 30, v.y() - 30, 60, 60), QColor(222, 30, 44, 55 + int(95 * f)));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(trap.line ? gold : QColor(255, 124, 158), 1.8));
            const double r = 29 - 24 * f;
            p.drawRect(QRectF(v.x() - r, v.y() - r, r * 2, r * 2));
        }
    }
    for (auto &warning : warnings)
        for (auto cell : warning.cells)
        {
            auto c = (xy(cell) - camera) * 64;
            p.fillRect(QRectF(c.x() - 31, c.y() - 31, 62, 62),
                       QColor(255, 46, 28, std::clamp(150 - warning.remainingMs / 8, 46, 148)));
        }
    for (auto &e : effects)
        if (e.kind == Charge || e.kind == Dash || e.kind == Piercing)
            drawEffect(p, e);
    std::vector<const Actor *> draw;
    const Actor *hero = nullptr;
    for (auto &[id, a] : actors)
    {
        if (a.unit.kind == UnitKind::Player)
        {
            hero = &a;
            continue;
        }
        if (std::abs(a.pos.x() - camera.x()) * 64 < w + 145 &&
            std::abs(a.pos.y() - camera.y()) * 64 < h + 150)
            draw.push_back(&a);
    }
    std::stable_sort(draw.begin(), draw.end(), [](auto a, auto b) { return a->pos.y() < b->pos.y(); });
    for (auto a : draw)
        drawUnit(p, *a);
    // The boss may land beyond the short axis of the window. Pin a bearing
    // to the edge of the unobstructed battlefield while it is out of sight.
    for (const auto &[id, a] : actors)
    {
        if (a.unit.kind != UnitKind::Boss)
            continue;
        const auto dir = (a.pos - camera) * 64;
        const double bound = std::max(std::abs(dir.x()) / (w - 54), std::abs(dir.y()) / (h - 135));
        if (bound <= 1)
            continue;
        p.save();
        p.translate(dir / bound);
        Art::glow(p, {}, 39, QColor(255, 47, 26, 157));
        p.rotate(std::atan2(dir.y(), dir.x()) * 57.29578);
        p.setBrush(gold);
        p.setPen(QPen(QColor(104, 23, 9), 2));
        p.drawPolygon(QPolygonF{{19, 0}, {-11, -14}, {-4, 0}, {-11, 14}});
        p.restore();
    }
    if (hero)
        drawUnit(p, *hero);
    for (auto &e : effects)
        if (e.kind != Charge && e.kind != Dash && e.kind != Piercing)
            drawEffect(p, e);
    if (!reducedMotion)
    {
        for (int i = 0; i < (draw.size() > 55 ? 8 : 30); ++i)
        {
            const double k = now * .0001 * (.6 + .2 * (i % 5));
            double x = std::fmod(i * .382 + 10 - k * .44 - camera.x() * .009, 1.);
            if (x < 0)
                x += 1;
            const double y = std::fmod(i * .617 + k + 10 - camera.y() * .009, 1.);
            p.save();
            p.translate(w * (x * 2 - 1) + std::sin(k * 19 + i) * 34, h * (y * 2 - 1));
            p.rotate(540 * k + i * 29);
            p.setOpacity(.58 * std::sin(y * 3.14159));
            p.setPen(Qt::NoPen);
            if (i % 4 == 0)
            {
                p.setBrush(QColor(243, 77, 30));
                p.drawPolygon(QPolygonF{
                    {0, 7}, {-6, 1}, {-3, 1}, {-6, -5}, {-1, -3}, {1, -9}, {3, -3}, {7, -4}, {4, 1}, {7, 1}});
            }
            else
            {
                p.setBrush(gold);
                p.drawEllipse(QPointF(0, 0), 2.7, 1.3);
            }
            p.restore();
        }
    }
    p.restore();
    if (shade.size() == boundingRect().size().toSize() && now >= hurtUntil)
    {
        p.drawImage(0, 0, shade);
        return;
    }
    QRadialGradient edge(width() / 2, height() / 2, std::hypot(width(), height()) * .5);
    edge.setColorAt(.32, Qt::transparent);
    edge.setColorAt(1, QColor(0, 9, 19, 225));
    if (hurtUntil > now)
        edge.setColorAt(.88, QColor(188, 29, 16, (hurtUntil - now) / 2));
    if (hurtUntil > now)
        p.fillRect(boundingRect(), edge);
    else
    {
        shade = QImage(boundingRect().size().toSize(), QImage::Format_ARGB32_Premultiplied);
        QPainter mask(&shade);
        mask.setCompositionMode(QPainter::CompositionMode_Source);
        mask.fillRect(shade.rect(), edge);
        mask.end();
        p.drawImage(0, 0, shade);
    }
}
