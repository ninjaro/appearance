#include "shared_ui/qt/icons.hpp"

#include <QApplication>
#include <QPainter>
#include <QPixmap>

namespace shared_ui::qt {
QIcon color_swatch(const QColor& color) {
    QPixmap sample(32, 32);
    sample.fill(color);
    return QIcon(sample);
}

QIcon themed_icon(
    const std::initializer_list<const char*> names,
    const QStyle::StandardPixmap fallback
) {
#ifndef Q_OS_ANDROID
    for (const char* name : names) {
        QIcon icon = QIcon::fromTheme(QString::fromLatin1(name));
        if (!icon.isNull())
            return icon;
    }
#else
    Q_UNUSED(names);
#endif
    return QApplication::style()->standardIcon(fallback);
}

QIcon tinted_icon(const QIcon& icon, const QColor& color) {
    QIcon result;
    for (const int extent : { 16, 22, 24, 32, 48 }) {
        const QPixmap source = icon.pixmap(QSize(extent, extent));
        if (source.isNull())
            continue;
        QPixmap tinted(source.size());
        tinted.setDevicePixelRatio(source.devicePixelRatio());
        tinted.fill(Qt::transparent);
        QPainter painter(&tinted);
        painter.drawPixmap(0, 0, source);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(tinted.rect(), color);
        painter.end();
        result.addPixmap(tinted);
    }
    return result;
}

QIcon transport_icon(bool pause, const QColor& color) {
    QPixmap pixmap(QSize(22, 22));
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    if (pause) {
        painter.drawRect(QRectF(5.0, 3.0, 4.5, 16.0));
        painter.drawRect(QRectF(12.5, 3.0, 4.5, 16.0));
    } else {
        const QPointF triangle[]
            = { { 4.0, 2.0 }, { 20.0, 11.0 }, { 4.0, 20.0 } };
        painter.drawPolygon(triangle, 3);
    }
    painter.end();
    return { pixmap };
}

} // namespace shared_ui::qt
