#include "shared_ui/qt/touch_icon.hpp"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace shared_ui::qt {
namespace {
    // Stroke icons on the kit's 24-unit grid.
    void stroke(QPainter& painter, const QPainterPath& path, qreal width) {
        QPen pen = painter.pen();
        pen.setWidthF(width);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }

    QPainterPath polyline(std::initializer_list<QPointF> points) {
        QPainterPath path;
        bool first = true;
        for (const auto& point : points) {
            if (first)
                path.moveTo(point);
            else
                path.lineTo(point);
            first = false;
        }
        return path;
    }

    void rays(QPainterPath& path, qreal inner, qreal outer, int count) {
        for (int i = 0; i < count; ++i) {
            const qreal angle = i * 2.0 * std::acos(-1.0) / count;
            path.moveTo(
                12 + inner * std::cos(angle), 12 + inner * std::sin(angle)
            );
            path.lineTo(
                12 + outer * std::cos(angle), 12 + outer * std::sin(angle)
            );
        }
    }
} // namespace

void paint_touch_icon(
    QPainter& painter, const touch_icon icon, const QRectF& box,
    const QColor& color
) {
    if (icon == touch_icon::none || box.isEmpty())
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal side = std::min(box.width(), box.height());
    painter.translate(box.center() - QPointF(side / 2.0, side / 2.0));
    painter.scale(side / 24.0, side / 24.0);
    painter.setPen(QPen(color));
    QPainterPath path;
    switch (icon) {
    case touch_icon::none:
        break;
    case touch_icon::back:
        stroke(painter, polyline({ { 15, 6 }, { 9, 12 }, { 15, 18 } }), 2);
        break;
    case touch_icon::chevron:
        stroke(painter, polyline({ { 9, 6 }, { 15, 12 }, { 9, 18 } }), 2);
        break;
    case touch_icon::close:
        path.moveTo(6, 6);
        path.lineTo(18, 18);
        path.moveTo(18, 6);
        path.lineTo(6, 18);
        stroke(painter, path, 2);
        break;
    case touch_icon::plus:
        path.moveTo(12, 5);
        path.lineTo(12, 19);
        path.moveTo(5, 12);
        path.lineTo(19, 12);
        stroke(painter, path, 2.2);
        break;
    case touch_icon::minus:
        stroke(painter, polyline({ { 5, 12 }, { 19, 12 } }), 2.2);
        break;
    case touch_icon::pause:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(6, 5, 4, 14), 1, 1);
        painter.drawRoundedRect(QRectF(14, 5, 4, 14), 1, 1);
        break;
    case touch_icon::play:
        path.moveTo(7, 4.5);
        path.lineTo(7, 19.5);
        path.lineTo(19, 12);
        path.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.fillPath(path, color);
        break;
    case touch_icon::sun:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9.5, 8);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::appearance:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9, 4);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::chart:
        path.moveTo(4, 20);
        path.lineTo(4, 10);
        path.moveTo(10, 20);
        path.lineTo(10, 4);
        path.moveTo(16, 20);
        path.lineTo(16, 13);
        path.moveTo(22, 20);
        path.lineTo(2, 20);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::book:
        path.addRoundedRect(QRectF(4, 3, 12, 17), 2, 2);
        path.moveTo(8, 7);
        path.lineTo(12, 7);
        path.moveTo(8, 11);
        path.lineTo(12, 11);
        path.moveTo(19, 7);
        path.lineTo(19, 20);
        path.quadTo(19, 21, 18, 21);
        path.lineTo(8, 21);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::search:
        path.addEllipse(QPointF(11, 11), 6.5, 6.5);
        path.moveTo(16, 16);
        path.lineTo(20.5, 20.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::swap:
        path = polyline({ { 7, 4 }, { 3, 8 }, { 7, 12 } });
        path.moveTo(3, 8);
        path.lineTo(17, 8);
        path.moveTo(17, 20);
        path.lineTo(21, 16);
        path.lineTo(17, 12);
        path.moveTo(21, 16);
        path.lineTo(7, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::details:
        path.addRoundedRect(QRectF(5, 3, 14, 18), 2, 2);
        path.moveTo(9, 8);
        path.lineTo(15, 8);
        path.moveTo(9, 12);
        path.lineTo(15, 12);
        path.moveTo(9, 16);
        path.lineTo(12, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::corrections:
        path.moveTo(4, 6);
        path.lineTo(20, 6);
        path.moveTo(4, 12);
        path.lineTo(14, 12);
        path.moveTo(4, 18);
        path.lineTo(11, 18);
        path.addEllipse(QPointF(18, 17), 3, 3);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::lock:
        path.addRoundedRect(QRectF(5, 11, 14, 9), 2, 2);
        path.moveTo(8, 11);
        path.lineTo(8, 8);
        path.arcTo(QRectF(8, 4, 8, 8), 180, -180);
        path.lineTo(16, 11);
        stroke(painter, path, 2);
        break;
    case touch_icon::timer:
        path.addEllipse(QPointF(12, 13), 8, 8);
        path.moveTo(12, 9);
        path.lineTo(12, 13);
        path.lineTo(14.5, 15.5);
        path.moveTo(9.5, 2.5);
        path.lineTo(14.5, 2.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::keypad:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                painter.drawEllipse(
                    QPointF(6.0 + 6 * column, 6.0 + 6 * row), 1.7, 1.7
                );
        break;
    case touch_icon::info:
        path.addEllipse(QPointF(12, 12), 9, 9);
        path.moveTo(12, 11);
        path.lineTo(12, 17);
        path.moveTo(12, 7.5);
        path.lineTo(12, 8);
        stroke(painter, path, 2);
        break;
    case touch_icon::backspace:
        path = polyline(
            { { 9, 5 }, { 21, 5 }, { 21, 19 }, { 9, 19 }, { 2.5, 12 } }
        );
        path.closeSubpath();
        path.moveTo(12, 9);
        path.lineTo(17, 15);
        path.moveTo(17, 9);
        path.lineTo(12, 15);
        stroke(painter, path, 2);
        break;
    case touch_icon::check:
        stroke(painter, polyline({ { 5, 12.5 }, { 10, 17 }, { 19, 7 } }), 2.4);
        break;
    case touch_icon::settings:
        path.moveTo(4, 6);
        path.lineTo(13.8, 6);
        path.moveTo(18.2, 6);
        path.lineTo(20, 6);
        path.moveTo(4, 12);
        path.lineTo(7.8, 12);
        path.moveTo(12.2, 12);
        path.lineTo(20, 12);
        path.moveTo(4, 18);
        path.lineTo(15.8, 18);
        path.addEllipse(QPointF(16, 6), 2.2, 2.2);
        path.addEllipse(QPointF(10, 12), 2.2, 2.2);
        path.addEllipse(QPointF(18, 18), 2.2, 2.2);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::more:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (const qreal x : { 5.0, 12.0, 19.0 })
            painter.drawEllipse(QPointF(x, 12), 1.9, 1.9);
        break;
    case touch_icon::sound_on:
    case touch_icon::sound_off:
        path.addPolygon(QPolygonF(
            { { 11, 5 },
              { 6, 9 },
              { 3, 9 },
              { 3, 15 },
              { 6, 15 },
              { 11, 19 },
              { 11, 5 } }
        ));
        if (icon == touch_icon::sound_on) {
            path.arcMoveTo(QRectF(7, 7, 10, 10), 45);
            path.arcTo(QRectF(7, 7, 10, 10), 45, -90);
            path.arcMoveTo(QRectF(3, 3, 18, 18), 45);
            path.arcTo(QRectF(3, 3, 18, 18), 45, -90);
        } else {
            path.moveTo(16, 9);
            path.lineTo(22, 15);
            path.moveTo(22, 9);
            path.lineTo(16, 15);
        }
        stroke(painter, path, 1.8);
        break;
    case touch_icon::undo:
    case touch_icon::redo:
        path.moveTo(9, 14);
        path.lineTo(4, 9);
        path.lineTo(9, 4);
        path.moveTo(4, 9);
        path.lineTo(14.5, 9);
        path.arcTo(QRectF(9, 9, 11, 11), 90, -180);
        path.lineTo(11, 20);
        if (icon == touch_icon::redo)
            path = QTransform(-1, 0, 0, 1, 24, 0).map(path);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::hint:
        path.moveTo(9, 18);
        path.lineTo(15, 18);
        path.moveTo(10, 21);
        path.lineTo(14, 21);
        path.moveTo(9.6, 15.6);
        path.lineTo(9.6, 14.4);
        path.arcTo(QRectF(6, 3, 12, 12), 232, -284);
        path.lineTo(14.4, 15.6);
        path.lineTo(9.6, 15.6);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::flip:
        path.moveTo(7, 4);
        path.lineTo(7, 20);
        path.addPath(polyline({ { 4, 17 }, { 7, 20 }, { 10, 17 } }));
        path.moveTo(17, 20);
        path.lineTo(17, 4);
        path.addPath(polyline({ { 14, 7 }, { 17, 4 }, { 20, 7 } }));
        stroke(painter, path, 1.8);
        break;
    case touch_icon::save:
        path.addPolygon(QPolygonF(
            { { 5, 4 }, { 16, 4 }, { 19, 7 }, { 19, 20 }, { 5, 20 }, { 5, 4 } }
        ));
        path.addPath(polyline({ { 8, 4 }, { 8, 9 }, { 15, 9 }, { 15, 4 } }));
        path.addPath(
            polyline({ { 8, 20 }, { 8, 14 }, { 16, 14 }, { 16, 20 } })
        );
        stroke(painter, path, 1.8);
        break;
    case touch_icon::folder:
        path.addPolygon(QPolygonF(
            { { 3, 6 },
              { 9, 6 },
              { 11, 8 },
              { 21, 8 },
              { 21, 19 },
              { 3, 19 },
              { 3, 6 } }
        ));
        stroke(painter, path, 1.8);
        break;
    case touch_icon::monitor:
        path.addRoundedRect(QRectF(3, 4, 18, 13), 2, 2);
        path.moveTo(9, 21);
        path.lineTo(15, 21);
        path.moveTo(12, 17);
        path.lineTo(12, 21);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::grid:
        for (const QPointF& corner :
             { QPointF(4, 4), QPointF(13, 4), QPointF(4, 13), QPointF(13, 13) })
            path.addRoundedRect(QRectF(corner, QSizeF(7, 7)), 1.5, 1.5);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::list:
        for (const qreal y : { 6.0, 12.0, 18.0 }) {
            path.moveTo(9, y);
            path.lineTo(20, y);
        }
        stroke(painter, path, 1.8);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (const qreal y : { 6.0, 12.0, 18.0 })
            painter.drawEllipse(QPointF(5, y), 1.4, 1.4);
        break;
    case touch_icon::lines:
        path.addRoundedRect(QRectF(3, 4, 18, 16), 2, 2);
        stroke(painter, path, 1.6);
        stroke(
            painter, polyline({ { 6, 16 }, { 10, 10 }, { 14, 13 }, { 18, 7 } }),
            2
        );
        break;
    }
    painter.restore();
}
} // namespace shared_ui::qt
