#include "Actors.h"
#include <QCache>
#include <QPainterPath>
#include <cmath>

namespace Art
{
namespace
{
const QColor ink(7, 17, 29), snow(255, 249, 224), red(255, 58, 34), gold(251, 194, 95);
void shape(QPainter &p, QColor fill, std::initializer_list<QPointF> points, double border = 0)
{
    if (border)
        p.setPen(QPen(ink, border, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    else
        p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawPolygon(points.begin(), int(points.size()));
}
} // namespace
void glow(QPainter &p, QPointF center, double radius, QColor light)
{
    if (radius <= 0)
        return;
    if (radius <= 90)
    {
        static thread_local QCache<QRgb, QImage> lights(36);
        auto tile = lights.object(light.rgb());
        if (!tile)
        {
            tile = new QImage(96, 96, QImage::Format_ARGB32_Premultiplied);
            QPainter texture(tile);
            texture.setCompositionMode(QPainter::CompositionMode_Source);
            QRadialGradient stops(48, 48, 48);
            stops.setColorAt(0, QColor(light.rgb()));
            stops.setColorAt(1, Qt::transparent);
            texture.fillRect(tile->rect(), stops);
            texture.end();
            lights.insert(light.rgb(), tile);
        }
        const double alpha = p.opacity();
        p.setOpacity(alpha * light.alphaF());
        p.drawImage(QRectF(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius), *tile);
        p.setOpacity(alpha);
        p.setPen(Qt::NoPen);
        return;
    }
    QRadialGradient g(center, radius);
    g.setColorAt(0, light);
    light.setAlpha(0);
    g.setColorAt(1, light);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(center, radius, radius);
}

// Local coordinates span one 64-unit cell. Feet, coat, tail, scarf and head
// articulate independently so a change of facing doesn't restart the gait.
void fox(QPainter &p, Direction facing, double t, double stride, double strike, double rush)
{
    const bool back = facing == Direction::Up, side = facing == Direction::Left || facing == Direction::Right;
    const double wind = std::sin(t * 6), lean = strike * 9 + rush * 13;
    p.save();
    if (facing == Direction::Left)
        p.scale(-1, 1);
    p.translate(0, 1 - std::abs(stride) * 4 + std::sin(t * 4));
    for (double leg : {-1., 1.})
    {
        p.save();
        p.translate(6 * leg, 11);
        p.rotate(stride * leg * 38 + lean);
        shape(p, ink, {{-5, 0}, {5, 0}, {4, 12}, {8, 15}, {6, 17}, {-5, 17}});
        shape(p, gold, {{-5, 6}, {5, 5}, {4, 8}, {-5, 9}});
        p.restore();
    }
    p.rotate(lean);
    p.save();
    p.translate(-8, 12);
    p.rotate(wind * 10 - lean * 1.6 - stride * 8);
    QPainterPath tail;
    tail.cubicTo(-14, 12, -40, 5, -36, -20);
    tail.quadTo(-33, -14, -23, -15);
    tail.cubicTo(-15, -16, -16, -5, 0, -4);
    tail.closeSubpath();
    p.setBrush(QColor(186, 204, 206));
    p.setPen(QPen(ink, 2));
    p.drawPath(tail);
    shape(p, snow,
          {{-36, -19},
           {-29, -15},
           {-21, -14},
           {-15, -9},
           {-23, -8},
           {-19, -3},
           {-29, -5},
           {-28, 0},
           {-34, -7}});
    p.restore();
    shape(p, QColor(17, 35, 53),
          {{-12, -7}, {8, -9}, {19, 13}, {10, 10}, {13, 20}, {-4, 17}, {-21, 21}, {-15, 14}, {-25, 14}}, 2);
    shape(p, QColor(54, 88, 99), {{-9, -5}, {-19, 13}, {-11, 10}, {-12, 16}, {-4, 12}});
    shape(p, gold, {{-19, 18}, {-4, 13}, {11, 16}, {10, 18}, {-4, 15}});
    p.setPen(QPen(gold, 2));
    p.drawArc(QRectF(-6, 0, 12, 11), 160 * 16, 218 * 16);
    p.save();
    p.translate(-7, -6);
    p.rotate(-wind * 7 - lean);
    const double end = wind * 7 - 8;
    QPainterPath ribbon;
    ribbon.cubicTo(-16, 7, -28, -15, -49, end);
    ribbon.cubicTo(-35, end - 13, -20, -7, 0, -8);
    p.fillPath(ribbon, red);
    shape(p, QColor(173, 20, 29), {{0, -3}, {-22, 3}, {-41, 1 + wind * 5}, {-28, -3}, {-9, -6}});
    p.restore();
    p.translate(side ? 5 : 0, -20 - strike * 2);
    shape(p, snow,
          {{-18, 1},
           {-20, -26},
           {-6, -14},
           {4, -16},
           {8, -13},
           {20, -26},
           {18, -3},
           {24, 6},
           {17, 5},
           {21, 10},
           {4, 16},
           {-16, 12},
           {-24, 7},
           {-19, 6},
           {-24, 0}},
          2.2);
    for (int sign : {-1, 1})
    {
        p.save();
        p.scale(sign, 1);
        shape(p, ink, {{9, -12}, {20, -26}, {19, -10}, {16, -15}});
        shape(p, back ? QColor(137, 158, 174) : QColor(200, 58, 54), {{10, -10}, {16, -17}, {16, -6}});
        if (!back)
        {
            shape(p, red, {{5, 5}, {18, -4}, {14, 4}, {11, 6}});
            shape(p, ink, {{4, 4}, {16, -2}, {11, 6}, {6, 6}});
            shape(p, red, {{10, 8}, {17, 5}, {13, 9}});
        }
        p.restore();
    }
    if (!back)
    {
        shape(p, red, {{-3, -5}, {0, -12}, {3, -5}, {0, 0}});
        if (side)
            shape(p, snow, {{7, 8}, {19, 4}, {27, 7}, {12, 15}, {2, 13}});
        p.translate(side ? 23 : 0, 0);
        shape(p, ink, {{-3, 8}, {3, 8}, {0, 12}});
        p.translate(side ? -23 : 0, 0);
    }
    else
        shape(p, QColor(173, 196, 204),
              {{-20, 7}, {-8, 7}, {-13, 3}, {0, 7}, {10, 5}, {7, 9}, {19, 8}, {0, 15}});
    shape(p, red, {{-18, 10}, {0, 14}, {14, 11}, {11, 18}, {-3, 21}, {-17, 17}}, 1);
    shape(p, QColor(255, 138, 74), {{-16, 11}, {0, 14}, {11, 12}, {-3, 16}});
    p.restore();
}

void spirit(QPainter &p, const Unit &u, double t, double stride, double strike)
{
    const bool ally = u.kind == UnitKind::Ally, elite = u.kind == UnitKind::EliteEnemy;
    const bool boss = u.kind == UnitKind::Boss, king = boss && u.level >= 100;
    const bool charging = u.attackWindupRemainingMs > 0 || u.bossContactWindupRemainingMs > 0;
    QColor fire = ally    ? QColor(83, 255, 198)
                  : king  ? QColor(218, 114, 255)
                  : elite ? gold
                          : QColor(252, 80, 60);
    if (u.role == SpiritRole::Oracle)
        fire = QColor(255, 119, 204);
    if (u.role == SpiritRole::Charger)
        fire = QColor(255, 177, 55);
    if (u.frozenMs > 0)
        fire = QColor(94, 222, 255);
    else if (u.poisonRemainingMs > 0)
        fire = QColor(209, 90, 255);
    const double bob = std::sin(t * 4 + u.id) * 2.3;
    p.save();
    p.translate(0, bob + strike * 3 - std::abs(stride) * 5);
    if (boss || elite)
        p.scale(boss ? 3.25 : 1.14, boss ? 3.25 : 1.14);
    if (u.role == SpiritRole::Oracle)
    {
        p.save();
        p.translate(0, -22);
        p.setPen(QPen(fire, 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(), 18, 7);
        p.rotate(std::sin(t * 4) * 20);
        shape(p, fire, {{0, -13}, {6, -6}, {0, 3}, {-6, -6}}, 1);
        p.restore();
    }
    if (u.role == SpiritRole::Charger)
    {
        for (int i : {-1, 1})
        {
            p.save();
            p.scale(i, 1);
            shape(p, gold, {{11, -10}, {32, -18}, {25, 1}, {21, -3}, {18, 11}, {10, 5}}, 2);
            p.restore();
        }
    }
    if (charging)
        glow(p, {}, 45, QColor(255, 81, 31, 202));
    if (boss)
    {
        glow(p, {}, 49, king ? QColor(150, 30, 220, 145) : QColor(215, 38, 15, 130));
        if (king)
        {
            // Separate moving layers for the two fans of night feathers.
            for (int side : {-1, 1})
            {
                p.save();
                p.scale(side, 1);
                p.translate(17, 0);
                p.rotate(7 * std::sin(t * 3));
                for (int j = 0; j < 5; ++j)
                {
                    p.rotate(14);
                    QPainterPath plume;
                    plume.moveTo(-3, 1);
                    plume.quadTo(12, -17, 7, -39 + j * 3);
                    plume.cubicTo(18, -28, 23, -11, 5, 1);
                    plume.closeSubpath();
                    p.setPen(QPen(QColor(189, 124, 244), .48));
                    p.setBrush(QColor(39 + 7 * j, 23, 69 + 10 * j));
                    p.drawPath(plume);
                    shape(p, fire, {{4, -5}, {11, -26. + j * 2}, {10, -15}});
                }
                p.restore();
            }
        }
        p.save();
        p.rotate(t * 16);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(gold, .65));
        p.drawEllipse(QPointF(0, 0), 31, 31);
        for (int i = 0; i < 12; ++i)
        {
            p.rotate(30);
            shape(p, fire, {{-1, 31}, {0, 36}, {1, 31}, {0, 28}});
        }
        p.restore();
    }
    for (int side : {-1, 1})
    {
        p.save();
        p.scale(side, 1);
        double tip = std::sin(t * 7 + side * 2 + u.id) * 5;
        shape(p, fire.darker(145),
              {{10, 12}, {26, 5}, {23, -5}, {27 + tip, -22}, {17, -11}, {19, -17}, {7, -10}});
        shape(p, fire, {{15, 5}, {23, 3}, {22, -7}, {26 + tip, -20}, {16, -5}});
        if (boss)
        {
            shape(p, ink, {{10, 1}, {32, 9 + tip}, {26, 23}, {23, 16}, {18, 25}, {15, 15}, {10, 18}});
            shape(p, gold, {{16, 7}, {31, 10 + tip}, {25, 14 + tip}, {18, 11}});
        }
        p.restore();
    }
    shape(p, ink,
          {{-21, 1},
           {-13, -15},
           {0, -20},
           {14, -14},
           {21, 1},
           {16, 14},
           {20, 21},
           {7, 18},
           {-1, 25},
           {-8, 19},
           {-21, 22},
           {-16, 12}},
          1.7);
    p.translate(offsetFor(u.facingDirection).x * 2, 0);
    const QColor mask = ally    ? QColor(168, 246, 222)
                        : king  ? QColor(76, 48, 111)
                        : boss  ? QColor(200, 47, 31)
                        : elite ? QColor(249, 160, 60)
                                : QColor(192, 168, 174);
    for (int side : {-1, 1})
    {
        p.save();
        p.scale(side, 1);
        shape(p, mask, {{0, -13}, {10, -11}, {17, -4}, {13, 8}, {5, 13}, {0, 16}, {-1, 6}}, 0);
        shape(p, mask.darker(145), {{7, -9}, {17, -4}, {13, 8}, {5, 13}, {10, 5}});
        shape(p, boss || elite ? gold : fire,
              {{7, -10}, {15, -13}, {19, boss ? -32. : -21.}, {18, -8}, {13, -2}}, 1.1);
        shape(p, ink, {{1, 2}, {15, -4}, {10, 6}, {4, 6}});
        shape(p, charging ? snow : fire, {{3, 3}, {12, 0}, {9, 4}, {5, 5}});
        if (boss || elite)
            shape(p, snow, {{4, 9}, {9, 7}, {6, 16}});
        p.restore();
    }
    if (boss)
    {
        for (int side : {-1, 1})
        {
            p.save();
            p.scale(side, 1);
            shape(p, gold, {{0, -17}, {5, -24}, {6, -13}, {12, -18}, {9, -7}, {4, -10}});
            shape(p, fire.lighter(140), {{11, 6}, {17, 2}, {14, 9}, {8, 13}});
            shape(p, ink, {{11, -9}, {16, -5}, {5, -4}});
            p.restore();
        }
    }
    shape(p, fire, {{0, -11}, {3, -6}, {0, 0}, {-3, -6}});
    shape(p, ink, {{-5, 8}, {0, 6}, {6, 8}, {0, 11}});
    p.restore();
}

void stone(QPainter &p, int v, double t)
{
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(1, 9, 17, 145));
    p.drawEllipse(QPointF(3, 14), 32, 15);
    if (v % 5 == 0)
    {
        shape(p, QColor(45, 64, 74),
              {{-23, 18}, {-17, 9}, {-9, 8}, {-8, -13}, {9, -13}, {10, 8}, {19, 10}, {23, 18}, {0, 23}}, 2);
        shape(p, QColor(92, 122, 127), {{-22, 16}, {-15, 9}, {0, 12}, {18, 10}, {22, 16}, {0, 19}});
        glow(p, {0, -16}, 68, QColor(255, 142, 54, 105 + int(15 * std::sin(t * 6 + v))));
        p.fillRect(-13, -28, 26, 23, ink);
        p.fillRect(-10, -26, 20, 17, QColor(255, 165, 51));
        p.fillRect(-7, -25, 12, 15, QColor(255, 236, 151));
        p.fillRect(3, -26, 3, 17, ink);
        shape(p, QColor(27, 45, 58), {{-23, -25}, {-11, -32}, {0, -44}, {11, -32}, {23, -25}, {0, -20}}, 2);
        shape(p, QColor(119, 160, 155), {{-23, -25}, {-10, -33}, {0, -42}, {-5, -31}, {12, -26}, {-3, -28}});
        return;
    }
    if (v % 2)
        p.scale(-1, 1);
    const double h = -19 - v % 11;
    shape(p, QColor(18, 34, 49),
          {{-28, 11}, {-25, -11}, {-14, h}, {6, h - 4}, {24, -11}, {27, 10}, {9, 22}, {-14, 20}}, 2);
    shape(p, QColor(51, 79, 90),
          {{-27, 8}, {-24, -11}, {-14, h}, {7, h - 3}, {18, -13}, {6, -5}, {2, 12}, {-13, 18}});
    shape(p, QColor(95, 133, 135), {{-24, -10}, {-14, h}, {7, h - 3}, {17, -14}, {-2, -11}, {-11, -5}});
    shape(p, QColor(46, 102, 91),
          {{-24, -10}, {-16, h - 1}, {7, h - 4}, {12, h}, {3, h - 1}, {-2, -14}, {-8, -16}, {-18, -8}});
    shape(p, QColor(142, 177, 158), {{-18, h + 3}, {-11, h - 2}, {6, h - 4}, {-1, h}, {-12, h + 1}});
    shape(p, ink, {{-9, -12}, {-11, -6}, {-7, -1}, {-14, 12}, {-9, -1}, {-15, -5}});
    if (v % 3 == 1)
        shape(p, QColor(229, 189, 119), {{5, -12}, {14, -13}, {12, 5}, {3, 3}});
}
} // namespace Art
