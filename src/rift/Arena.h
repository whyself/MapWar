#pragma once
#include "Run.h"
#include <QQuickPaintedItem>
#include <QVariantMap>
#include <QImage>
class Arena : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap hud READ hud NOTIFY changed)
    Q_PROPERTY(bool steady MEMBER steady NOTIFY optionsChanged)
  public:
    explicit Arena(QQuickItem *parent = nullptr);
    void paint(QPainter *) override;
    QVariantMap hud() const;
    Q_INVOKABLE void begin(int path, int mode, uint seed);
    Q_INVOKABLE void frame(double seconds, int x, int y);
    Q_INVOKABLE void press(int index);
    Q_INVOKABLE void select(int i, bool risk);
    Q_INVOKABLE void redraw();
    Q_INVOKABLE void resetInput();
    const rift::Run &state() const { return g; }
    void advance(double seconds, rift::Input input);
  signals:
    void changed();
    void optionsChanged();
    void sound(QString cue);

  private:
    bool steady = false;
    rift::Run g;
    rift::Input keys;
    double remainder = 0, hudAge = 0, hitSound = 0;
    int lastEffect = 0;
    QImage ground;
};
