#ifndef SHARED_UI_QT_STYLE_SHEET_HPP
#define SHARED_UI_QT_STYLE_SHEET_HPP

#include <QColor>
#include <QList>
#include <QString>

namespace shared_ui::qt {
/// One `$name$` placeholder of a style-sheet template and its replacement.
struct style_token {
    QString name;
    QString value;
};

/// Replaces every `$name$` in @p sheet whose name has a token, in one pass:
/// replacements are not scanned again, and no token can consume a longer one
/// that shares its prefix. Unknown placeholders are left as written.
[[nodiscard]] QString
apply_style_tokens(const QString& sheet, const QList<style_token>& tokens);

/// Channel-wise blend from @p from towards @p to; @p amount 0 keeps @p from.
[[nodiscard]] QColor
mix_colors(const QColor& from, const QColor& to, qreal amount);

/// `rgba(r, g, b, a)` for style sheets, with @p alpha in [0, 1].
[[nodiscard]] QString css_rgba(const QColor& color, qreal alpha);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_STYLE_SHEET_HPP
