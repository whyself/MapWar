#pragma once
#include <QQuickPaintedItem>
#include <QImage>
#include <map>
#include "model/world/GameWorld.h"

class BattleField : public QQuickPaintedItem
{
    Q_OBJECT
  public:
    BattleField();
    void paint(QPainter *) override;
    Q_INVOKABLE void sync(QObject *controller, int delta, bool reset, bool reduced);
  signals:
    void sound(const QString &cue);

  private:
    struct Actor
    {
        Unit unit;
        QPointF pos, from;
        int moved = -1000, hit = -1000, strike = -1000, duration = 180, lastSeen = 0;
    };
    enum Kind
    {
        Slash,
        Spark,
        Fall,
        Charge,
        Blast,
        Guard,
        Dash,
        Wave,
        Level,
        Halo,
        Moon,
        Impact,
        Ghost,
        Piercing,
        Soul,
        Ember,
        Debris
    };
    struct Effect
    {
        Kind kind;
        QPointF at, to;
        int born, life;
        double size;
        QColor color;
        QString label;
    };
    void fx(Kind kind, QPointF at, int life, QColor color, double size = 1, QPointF to = {},
            QString text = {});
    void drawEffect(QPainter &p, const Effect &effect);
    void drawUnit(QPainter &p, const Actor &actor);
    void drawCourtyard(QPainter &p, double scale);
    QImage floor, courtyard, shade;
    std::map<int, QImage> spirits;
    int spriteSize = 0;
    QPointF groundCenter;
    bool groundDirty = true;
    std::vector<Trap> traps;
    std::vector<Mote> motes;
    int lastPulse = 0;
    Altar altar;
    bool ward = false, charged = false, orbit = false;
    std::map<int, Actor> actors;
    std::vector<Effect> effects;
    std::vector<Point> stones;
    std::vector<BossAttackTelegraph> warnings;
    QPointF camera;
    int now = 0, frame = 0, combat = 0, dash = 0, cast = 0, blast = 0, guard = 0, landing = 0, broken = 0;
    int shakeUntil = 0, hurtUntil = 0, rushUntil = 0;
    bool reducedMotion = false;
    double cellSize() const;
};
