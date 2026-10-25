#include "shared_ui/qt/fonts.hpp"

#include <QSet>

namespace shared_ui::qt {
void register_fonts(const QStringList& paths) {
    static QSet<QString> registered;
    for (const QString& path : paths) {
        if (path.isEmpty() || registered.contains(path))
            continue;
        if (QFontDatabase::addApplicationFont(path) >= 0)
            registered.insert(path);
    }
}

QString first_family(
    const QStringList& wanted, const QFontDatabase::SystemFont fallback
) {
    const QStringList available = QFontDatabase::families();
    for (const QString& family : wanted)
        if (available.contains(family, Qt::CaseInsensitive))
            return family;
    return QFontDatabase::systemFont(fallback).family();
}
} // namespace shared_ui::qt
