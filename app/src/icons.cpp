#include "shared_ui/qt/icons.hpp"

#include <QApplication>

namespace shared_ui::qt {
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
} // namespace shared_ui::qt
