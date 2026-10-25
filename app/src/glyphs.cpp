#include "shared_ui/qt/glyphs.hpp"

#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include <algorithm>

namespace shared_ui::qt {
void paint_glyph(
    QPainter& painter, const glyph shape, const QRectF& box, const QColor& color
) {
    const qreal side = std::min(box.width(), box.height());
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(
        box.x() + (box.width() - side) / 2, box.y() + (box.height() - side) / 2
    );
    painter.scale(side / 16, side / 16);
    if (painter.layoutDirection() == Qt::RightToLeft
        && shape == glyph::chevron) {
        painter.translate(16, 0);
        painter.scale(-1, 1);
    }
    QPen pen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    QPainterPath path;
    switch (shape) {
    case glyph::chevron:
        path.moveTo(6, 3);
        path.lineTo(11, 8);
        path.lineTo(6, 13);
        break;
    case glyph::check:
        path.moveTo(3, 8.5);
        path.lineTo(6.2, 11.5);
        path.lineTo(13, 4.5);
        break;
    case glyph::cross:
        path.moveTo(4, 4);
        path.lineTo(12, 12);
        path.moveTo(12, 4);
        path.lineTo(4, 12);
        break;
    case glyph::info:
        path.addEllipse(QPointF(8, 8), 6, 6);
        path.moveTo(8, 7);
        path.lineTo(8, 11);
        path.moveTo(8, 4.8);
        path.lineTo(8, 5);
        break;
    case glyph::warning:
        path.moveTo(8, 1.8);
        path.lineTo(15, 14);
        path.lineTo(1, 14);
        path.closeSubpath();
        path.moveTo(8, 6.5);
        path.lineTo(8, 10.1);
        path.moveTo(8, 12);
        path.lineTo(8, 12.1);
        break;
    case glyph::plus:
        path.moveTo(8, 3);
        path.lineTo(8, 13);
        path.moveTo(3, 8);
        path.lineTo(13, 8);
        break;
    case glyph::minus:
        path.moveTo(3, 8);
        path.lineTo(13, 8);
        break;
    case glyph::expand:
        path.moveTo(2, 6);
        path.lineTo(2, 2);
        path.lineTo(6, 2);
        path.moveTo(14, 10);
        path.lineTo(14, 14);
        path.lineTo(10, 14);
        path.moveTo(2, 2);
        path.lineTo(7, 7);
        path.moveTo(14, 14);
        path.lineTo(9, 9);
        break;
    case glyph::progress:
        path.moveTo(8, 2);
        path.arcTo(QRectF(2, 2, 12, 12), 90, 270);
        break;
    case glyph::more:
    case glyph::pause:
    case glyph::dot:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        if (shape == glyph::more)
            for (const qreal x : { 3.0, 8.0, 13.0 })
                painter.drawEllipse(QPointF(x, 8), 1.4, 1.4);
        else if (shape == glyph::pause) {
            painter.drawRect(QRectF(3, 2, 3.5, 12));
            painter.drawRect(QRectF(9.5, 2, 3.5, 12));
        } else
            painter.drawEllipse(QPointF(8, 8), 3.5, 3.5);
        painter.restore();
        return;
    }
    painter.drawPath(path);
    painter.restore();
}

QIcon glyph_icon(const glyph shape, const QColor& color, const int size) {
    const qreal ratio = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
    const auto render = [&](const QColor& ink) {
        QPixmap pixmap(QSize(size, size) * ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        paint_glyph(painter, shape, QRectF(0, 0, size, size), ink);
        return pixmap;
    };
    QColor dim = color;
    dim.setAlphaF(color.alphaF() * 0.4f);
    QIcon icon;
    icon.addPixmap(render(color), QIcon::Normal);
    icon.addPixmap(render(color), QIcon::Active);
    icon.addPixmap(render(dim), QIcon::Disabled);
    return icon;
}
} // namespace shared_ui::qt
