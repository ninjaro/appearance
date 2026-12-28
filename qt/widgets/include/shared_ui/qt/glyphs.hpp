#ifndef SHARED_UI_QT_GLYPHS_HPP
#define SHARED_UI_QT_GLYPHS_HPP

#include <QColor>
#include <QIcon>
#include <QRectF>

class QPainter;

namespace shared_ui::qt {
/// Small generic glyphs owned by Appearance: one stroke set, recoloured by
/// material. Domain artwork stays with the hosts.
enum class glyph {
    chevron, // points to the inline end
    check,
    cross,
    info,
    warning,
    plus,
    minus,
    more, // three dots
    pause,
    progress, // open arc
    dot, // filled status dot
    expand,
};

/// Draws @p shape into @p box (a 16-unit grid scaled to fit) in @p color.
void paint_glyph(
    QPainter& painter, glyph shape, const QRectF& box, const QColor& color
);

/// @p shape as an icon of @p size logical pixels in @p color, with a dimmed
/// disabled mode.
[[nodiscard]] QIcon glyph_icon(glyph shape, const QColor& color, int size = 16);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_GLYPHS_HPP
