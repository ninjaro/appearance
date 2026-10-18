#ifndef SHARED_UI_QT_ICONS_HPP
#define SHARED_UI_QT_ICONS_HPP

#include <QIcon>
#include <QStyle>

#include <initializer_list>

namespace shared_ui::qt {
// The first of @p names found in the desktop icon theme, else @p fallback
// from the application style. Android skips theme lookup by design.
[[nodiscard]] QIcon themed_icon(
    std::initializer_list<const char*> names, QStyle::StandardPixmap fallback
);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_ICONS_HPP
