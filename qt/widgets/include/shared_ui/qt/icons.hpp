#ifndef SHARED_UI_QT_ICONS_HPP
#define SHARED_UI_QT_ICONS_HPP

#include <QColor>
#include <QIcon>
#include <QStyle>

#include <initializer_list>

namespace shared_ui::qt {
/// The first of @p names found in the desktop icon theme, else @p fallback
/// from the application style. Android skips theme lookup by design.
[[nodiscard]] QIcon themed_icon(
    std::initializer_list<const char*> names, QStyle::StandardPixmap fallback
);

/// @p icon's shape in one @p color at the usual desktop sizes, so platform
/// glyphs drawn for a light theme stay visible on a kit's dark surface.
[[nodiscard]] QIcon tinted_icon(const QIcon& icon, const QColor& color);
[[nodiscard]] QIcon color_swatch(const QColor& color);
[[nodiscard]] QIcon transport_icon(bool pause, const QColor& color);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_ICONS_HPP
