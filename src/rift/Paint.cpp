#include "Arena.h"
#include "view/Actors.h"
#include <QPainterPath>
using namespace rift;
namespace
{
const QColor amber("#ffc356"), white("#fff9d9"), mint("#61ffe1"), violet("#d084ff"), red("#ff523d"),
    sky("#6ee6ff");
QPointF pt(V v)
{
    return {v.x, v.y};
}
QColor alpha(QColor color, double opacity)
{
    color.setAlphaF(std::clamp(opacity, 0., 1.));
    return color;
}
void circle(QPainter &p, V c, double r, QColor ink, double width = 2, QColor fill = Qt::transparent)
{
    p.setPen(QPen(ink, width));
    p.setBrush(fill);
    p.drawEllipse(pt(c), r, r);
}
void line(QPainter &p, V a, V b, QColor color, double width)
{
    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(pt(a), pt(b));
}
void text(QPainter &p, V c, QString s, int size, QColor color)
{
    QFont font("Microsoft YaHei");
    font.setPixelSize(size);
    font.setBold(true);
    p.setFont(font);
    QRectF rect(std::clamp(c.x, 42., 1158.) - 130, std::clamp(c.y, 16., 524.) - 26, 260, 52);
    p.setPen(QColor(5, 15, 28));
    p.drawText(rect.translated(1, 2), Qt::AlignCenter, s);
    p.setPen(color);
    p.drawText(rect, Qt::AlignCenter, s);
}
void warning(QPainter &p, V a, V b, double r, double inner, double q, bool fire)
{
    auto outline = fire ? white : q > .78 ? QColor("#ffac57") : red;
    auto fill = alpha(red, fire ? .46 : .11 + .21 * q);
    if (dist(a, b) > 1)
    {
        V normal = (b - a).unit().normal() * r;
        for (double side : {-1., 1.})
            line(p, a + normal * side, b + normal * side, outline, 2);
        line(p, a, b, QColor(75, 18, 36, 58), r * 2);
        line(p, a, b, fill, r * 2);
        line(p, a, b, alpha(outline, .26), std::max(.5, r * 2 * q));
        line(p, a, b, alpha(white, .52), 1);
    }
    else
    {
        QPainterPath shape;
        shape.addEllipse(pt(a), r, r);
        if (inner)
            shape.addEllipse(pt(a), inner, inner);
        p.setPen(QPen(outline, 2.2));
        p.setBrush(fill);
        p.drawPath(shape);
        if (!fire)
            circle(p, a, inner + (r - inner) * q, alpha(outline, .76), 3);
    }
}
void splinters(QPainter &p, V a, double t, double r, int seed, QColor tint, int n)
{
    for (int i = 0; i < n; i++)
    {
        V d = polar(i * 2.4 + seed) * r * (.62 + .33 * std::sin(i * 44. + seed));
        V tip = a + d * (1 - (1 - t) * (1 - t));
        line(p, tip, tip - d * (.2 * (1 - t)), i % 3 ? tint : white, i % 3 ? 2.2 : 1.4);
    }
}
void crescent(QPainter &p, const Effect &f, double t, QColor tint)
{
    double r = f.size * (.77 + .23 * std::sin(t * 1.8));
    bool full = f.kind == Impact::Cleave;
    double span = full ? Tau : 3.5;
    double dir = f.number ? 1. : -1.;
    double start = f.b.angle() - dir * span * .5;
    // Sweep a tapered ribbon instead of layering translucent line caps.
    double progress = std::min(1., t * 3.9 + .16);
    QPolygonF outer, inner, edge, trail;
    for (int i = 0; i <= 84; i++)
    {
        double u = i / 84., wave = std::sin(u * Pi);
        V normal = polar(start + dir * span * progress * u);
        outer << pt(f.a + normal * (r + wave * 9));
        inner.prepend(pt(f.a + normal * (r - wave * 23)));
        edge << pt(f.a + normal * r);
        trail << pt(f.a + normal * (r - wave * 13));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(alpha(tint, .32));
    p.drawPolygon(outer + inner);
    p.setPen(QPen(tint, 5.5));
    p.drawPolyline(trail);
    p.setPen(QPen(white, 2.8));
    p.drawPolyline(edge);
    if (progress < 1.)
        Art::glow(p, edge.last(), 32, tint);
}
void effect(QPainter &p, const Effect &f, QColor tint, bool steady)
{
    double t = 1 - f.ttl / f.span, r = f.size;
    V a = f.a, b = f.b;
    p.save();
    p.setOpacity(std::min(1., (1 - t) * 1.5));
    switch (f.kind)
    {
    case Impact::Strike:
    case Impact::Cleave:
        crescent(p, f, t, tint);
        break;
    case Impact::Dash:
        for (int i = -2; i <= 2; ++i)
        {
            V offset = (b - a).unit().normal() * (i * 6);
            line(p, a + offset, b + offset, alpha(i ? tint : white, i ? .53 : 1), i ? 3 : 5);
        }
        splinters(p, a, t, 85, f.id, tint, 10);
        break;
    case Impact::Finish:
        splinters(p, a, t, r * 1.58, f.id, amber, 68);
        for (int i : {-1, 1})
        {
            V v = {420., i * 143.};
            line(p, a - v, a + v, alpha(amber, .52), 16 * (1 - t));
            line(p, a - v, a + v, white, 4 * (1 - t));
        }
        text(p, Center, "斩  破", 44, white);
        break;
    case Impact::Streak:
        text(p, {1078, 74 - 19 * t}, QString("%1 连斩").arg(f.number), 30, amber);
        break;
    case Impact::Death:
        splinters(p, a, t, r * 3.7, f.id, amber, 12);
        break;
    case Impact::Damage:
        if (!steady)
            text(p, a + V{(f.id % 5 - 2) * 9., -23 - t * 38}, QString::number(f.number),
                 f.number >= 95 ? 21 : 15, f.number >= 95 ? amber : white);
        break;
    case Impact::Hurt:
        text(p, a + V{0, 40 + t * 25}, QString("−%1").arg(f.number), 23, red);
        break;
    case Impact::Pickup:
        text(p, a + V{0, -57 - t * 20}, "+8", 22, mint);
        break;
    case Impact::Rank:
        text(p, a + V{0, -73 - t * 28}, QString("升阶  %1").arg(f.number), 18, amber);
        break;
    case Impact::Enrage:
    case Impact::Shatter:
    case Impact::Parry: {
        auto color = f.kind == Impact::Enrage ? red : f.kind == Impact::Shatter ? amber : mint;
        text(p, a + V{0, -68 - 28 * t},
             f.kind == Impact::Enrage    ? "狂暴"
             : f.kind == Impact::Shatter ? "破势"
             : f.number                  ? "护盾"
                                         : "完美闪避",
             24, color);
        circle(p, a, r * t, color, 4 * (1 - t));
        splinters(p, a, t, r * 1.5, f.id, color, 24);
        break;
    }
    case Impact::Blast:
    case Impact::Burst:
    case Impact::Capture: {
        QColor hue = f.kind == Impact::Capture ? mint : f.kind == Impact::Blast ? sky : amber;
        double d = r * (1 - std::pow(1 - t, 3));
        circle(p, a, d, hue, 2 + 6 * (1 - t), alpha(hue, steady ? .03 : .1));
        circle(p, a, d * .9, white, 1.6);
        splinters(p, a, t, r * 1.36, f.id, hue, 48);
        break;
    }
    case Impact::Charge:
        circle(p, a, r, sky, 1, alpha(sky, .09));
        for (int i = 0; i < 12; i++)
        {
            V dir = polar(i * Tau / 12 + 3 * t);
            line(p, a + dir * (r * (1 - t)), a + dir * (r * (1 - t) * .6), sky, 3);
        }
        break;
    case Impact::Link: {
        V mid = (a + b) * .5 + (a - b).unit().normal() * 19;
        for (int w : {7, 2})
        {
            line(p, a, mid, w == 2 ? white : violet, w);
            line(p, mid, b, w == 2 ? white : violet, w);
        }
        break;
    }
    case Impact::Warning:
        warning(p, a, b, r, f.number, 1, true);
        break;
    case Impact::Bolt:
        Art::glow(p, pt(a), r, f.number ? red : sky);
        break;
    default:
        break;
    }
    p.restore();
}
void drawEnemy(QPainter &p, const Enemy &e, V player, double t)
{
    V c = e.p;
    double r = e.r;
    if (e.delay > 0)
    {
        circle(p, c, r + e.delay * 28, alpha(e.heavy() ? amber : red, .85), 1.6);
        if (e.delay > .22)
            return;
    }
    Unit u;
    u.id = e.id;
    u.level = e.role == Role::Emperor ? 100 : 1;
    u.kind = e.boss()                                            ? UnitKind::Boss
             : e.role == Role::Sentinel || e.role == Role::Brute ? UnitKind::EliteEnemy
                                                                 : UnitKind::NormalEnemy;
    u.role = e.role == Role::Weaver || e.role == Role::Seer ? SpiritRole::Oracle
             : e.role == Role::Hound || e.role == Role::Ram ? SpiritRole::Charger
                                                            : SpiritRole::Hunter;
    u.facingDirection = player.x < c.x ? Direction::Left : Direction::Right;
    if (e.stun > 0 && !e.heavy() && e.role != Role::Brute)
        u.frozenMs = 1;
    if (e.stun > 0 && e.heavy())
        u.attackWindupRemainingMs = 1;
    if (e.heavy())
    {
        circle(p, c, r + 6, e.broken ? mint : amber, 1.4, alpha(amber, .08));
        if (e.role == Role::Weaver)
        {
            p.save();
            p.translate(pt(c));
            p.rotate(34 * t);
            for (int i = 0; i < 8; ++i)
            {
                p.rotate(45);
                double length = 86 + 9 * std::sin(t * 5 + i * Pi);
                QPainterPath petal;
                petal.moveTo(0, 19);
                petal.cubicTo(-25, 58, -9, 65, 0, length);
                petal.cubicTo(12, 70, 24, 55, 0, 19);
                p.setBrush(QColor(86, 27, 110, 218));
                p.setPen(QPen(violet, 1.5));
                p.drawPath(petal);
                line(p, {0, 35}, {0, length - 7}, violet, 2);
                circle(p, {0, length}, 3.2, white, 1, violet);
            }
            p.restore();
        }
    }
    p.save();
    p.translate(pt(c));
    double scale = e.boss() ? r / 70. : r / (e.role == Role::Sentinel ? 25. : 22.);
    if (e.delay > 0)
        scale *= 1 - e.delay * 4;
    p.scale(scale, scale);
    if (e.broken > 0)
        p.rotate(19);
    Art::spirit(p, u, t, .42 * std::sin(t * 10 + e.id), e.hurt * 10);
    p.restore();
    if (e.hurt)
        Art::glow(p, pt(c), r * 1.55, alpha(white, e.hurt * 8));
    if (e.burn)
        circle(p, c, r + 2, amber, 2);
    if (!e.boss() && (e.heavy() || (e.hp < e.max && e.max > 60)))
    {
        V a = c + V{-r, r + 6};
        line(p, a, a + V{2 * r, 0}, QColor("#1f1324"), 6);
        line(p, a, a + V{2 * r * e.hp / e.max, 0}, e.heavy() ? amber : red, 3);
    }
}
} // namespace
void Arena::paint(QPainter *painter)
{
    QPainter &p = *painter;
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(width() / 1200., height() / 540.);
    auto c = g.player;
    double t = g.elapsed;
    QColor tint = g.path == Path::Blade ? amber : g.path == Path::Stars ? sky : violet;
    p.drawImage(0, 0, ground);
    if (g.room > 3)
        p.fillRect(0, 0, 1200, 540, g.room > 6 ? QColor(80, 9, 50, 75) : QColor(25, 26, 96, 72));
    if (!steady)
    {
        for (int i = 0; i < 48; i++)
        {
            double f = std::fmod(t * (12 + i % 6 * 4) + i * 215., 557.);
            V a{std::fmod(2000 + i * 462.7 - .33 * f + sin(f * .025) * 22, 1200.), f};
            line(p, a, a + polar(i + t) * 4, alpha(i % 3 ? amber : red, .66), i % 3 ? 1.8 : 3.7);
        }
        p.translate(g.impact * 15 * std::cos(t * 121), g.impact * 12 * std::sin(t * 91));
    }
    if (g.captureRoom() && !g.clearTimer)
    {
        circle(p, g.seal, 96, mint, 1.5, alpha(mint, .16));
        circle(p, g.seal, 87, mint, 1);
        p.setPen(QPen(mint, 8));
        p.drawArc(QRectF(g.seal.x - 91, g.seal.y - 91, 182, 182), 90 * 16, int(-5760 * g.sealFill));
        text(p, g.seal + V{0, -64}, QString("驻守 %1%").arg(int(g.sealFill * 100)), 16, mint);
    }
    for (auto &z : g.zones)
        warning(p, z.a, z.b, z.radius, z.inner, 1 - z.delay / z.span, false);
    for (auto &o : g.orbs)
    {
        Art::glow(p, pt(o.p), 28, mint);
        line(p, o.p - V{6, 0}, o.p + V{6, 0}, white, 4);
        line(p, o.p - V{0, 6}, o.p + V{0, 6}, white, 4);
    }
    for (auto &e : g.enemies)
        if (e.hp > 0)
        {
            Enemy pose = e;
            if (e.heavy() && !steady)
                for (auto &f : g.effects)
                    if (f.kind == Impact::Warning && dist(f.b, e.p) < .01 && dist(f.a, f.b) > 1)
                    {
                        double u = std::min(1., (f.span - f.ttl) / .105);
                        pose.p = f.b + (f.a - f.b) * std::pow(1 - u, 2);
                        break;
                    }
            drawEnemy(p, pose, c, t);
        }
    for (auto &f : g.effects)
        if (f.kind != Impact::Damage && f.kind != Impact::Finish)
            effect(p, f, tint, steady);
    for (auto v : g.flames)
    {
        V d = (v - c).unit();
        Art::glow(p, pt(v), 34, violet);
        for (int i = 6; i > 0; i--)
            circle(p, c + polar(d.angle() - i * .088) * dist(v, c), 11 - i * 1.5, alpha(violet, .5), 1,
                   alpha(violet, .68));
        circle(p, v, 9, violet, 2, white);
    }
    if (!steady && g.dashTime > 0)
    {
        for (int i = 3; i >= 1; --i)
        {
            V echo = bound(c - g.dashDir * (i * 24), 24);
            p.save();
            p.setOpacity(.34 - i * .07);
            p.translate(pt(echo));
            p.scale(.82, .82);
            Art::fox(p, g.dashDir.x < 0 ? Direction::Left : Direction::Right, t - i * .018, 0, .2, 1);
            p.restore();
        }
    }
    if (g.overdrive > 0 || g.shields > 0 || g.invincible > 0)
    {
        auto hue = g.overdrive > 0 ? amber : mint;
        circle(p, c, 38 + sin(t * 9) * 2, hue, 2, alpha(hue, .14));
        if (g.overdrive > 0)
            for (int i = 0; i < 8; ++i)
            {
                V dir = polar(t * 2 + Tau * i / 8);
                line(p, c + dir * 43, c + dir * 49, amber, 3);
            }
    }
    p.save();
    p.translate(pt(c));
    p.scale(.82, .82);
    V dir = g.dashTime ? g.dashDir : g.attackPose ? g.look : g.velocity.length() > 1 ? g.velocity : g.look;
    Art::fox(p, dir.x < 0 ? Direction::Left : Direction::Right, t,
             std::sin(t * 19) * std::min(1., g.velocity.length() / 270), g.attackPose * 5.,
             g.dashTime ? 1. : 0.);
    p.restore();
    circle(p, c, 4.2, QColor("#16242e"), 1.4, white);
    for (auto &s : g.shots)
    {
        QColor hue = s.hostile ? red : sky;
        V v = s.vel.unit();
        line(p, s.p, s.p - v * (s.hostile ? 16 : 34), alpha(hue, .63), s.r);
        line(p, s.p, s.p - v * 17, white, 2);
        if (s.hostile)
        {
            circle(p, s.p, s.r + 1, QColor("#480d19"), 2, red);
            circle(p, s.p, s.r * .52, white, 1, white);
        }
        else
            circle(p, s.p, s.r, hue, 1.4, white);
    }
    for (auto &f : g.effects)
        if (f.kind == Impact::Damage || f.kind == Impact::Finish)
            effect(p, f, tint, steady);
    if (g.injury > 0 && !steady)
    {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(alpha(red, g.injury * 2), 12));
        p.drawRect(0, 0, 1200, 540);
    }
}
