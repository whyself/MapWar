#pragma once
#include <QPainter>
#include "model/core/Unit.h"

namespace Art
{
void glow(QPainter &p, QPointF center, double radius, QColor light);
void fox(QPainter &p, Direction facing, double t, double stride, double strike, double rush);
void spirit(QPainter &p, const Unit &u, double t, double stride, double strike);
void stone(QPainter &p, int variation, double time);
} // namespace Art
