#ifndef SHARED_UI_QT_FONTS_HPP
#define SHARED_UI_QT_FONTS_HPP

#include <QFontDatabase>
#include <QString>
#include <QStringList>

namespace shared_ui::qt {
/// Adds bundled font files to the application font database, once per path.
/// Empty, missing or unreadable paths are skipped. Clients own the file list
/// (asset paths or Qt resources). Failed loads may be retried. GUI thread only.
void register_fonts(const QStringList& paths);

/// The first family of @p wanted that the font database knows, compared
/// case-insensitively, else the platform's @p fallback family.
[[nodiscard]] QString
first_family(const QStringList& wanted, QFontDatabase::SystemFont fallback);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_FONTS_HPP
