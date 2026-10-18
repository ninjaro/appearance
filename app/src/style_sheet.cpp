#include "shared_ui/qt/style_sheet.hpp"

namespace shared_ui::qt {
QString
apply_style_tokens(const QString& sheet, const QList<style_token>& tokens) {
    const auto find = [&tokens](QStringView name) -> const style_token* {
        for (const style_token& token : tokens)
            if (token.name == name)
                return &token;
        return nullptr;
    };
    const QStringView source(sheet);
    QString result;
    result.reserve(sheet.size());
    qsizetype at = 0;
    while (at < source.size()) {
        const qsizetype open = source.indexOf(u'$', at);
        if (open < 0) {
            result += source.mid(at);
            break;
        }
        result += source.mid(at, open - at);
        const qsizetype close = source.indexOf(u'$', open + 1);
        if (close < 0) {
            result += source.mid(open);
            break;
        }
        if (const style_token* token
            = find(source.mid(open + 1, close - open - 1))) {
            result += token->value;
            at = close + 1;
        } else {
            // Keep the `$` and resume inside: it may open the next token.
            result += u'$';
            at = open + 1;
        }
    }
    return result;
}

QColor mix_colors(const QColor& from, const QColor& to, const qreal amount) {
    const auto channel = [amount](int a, int b) {
        return static_cast<int>(a + (b - a) * amount + 0.5);
    };
    return { channel(from.red(), to.red()), channel(from.green(), to.green()),
             channel(from.blue(), to.blue()) };
}

QString css_rgba(const QColor& color, const qreal alpha) {
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(alpha, 0, 'f', 2);
}
} // namespace shared_ui::qt
