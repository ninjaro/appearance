#include "shared_ui/qt/status_badge.hpp"

#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyle>

namespace shared_ui::qt {
status_colors
status_colors_for(const status_kind kind, const material_tokens& tokens) {
    const QColor panel = flatten(tokens.panel, tokens.surface);
    const bool dark = panel.lightnessF() < 0.5;
    QColor base;
    switch (kind) {
    case status_kind::positive:
    case status_kind::live:
        base = tokens.positive;
        break;
    case status_kind::negative:
        base = tokens.negative;
        break;
    case status_kind::warning:
        base = tokens.warning;
        break;
    case status_kind::progress:
    case status_kind::neutral:
        return { panel, flatten(tokens.line, panel), tokens.muted, false };
    }
    status_colors colors;
    colors.dashed = kind == status_kind::warning;
    if (dark) {
        colors.fill = mix_colors(panel, base, 0.14);
        colors.edge = mix_colors(base, panel, 0.25);
        colors.ink = mix_colors(base, tokens.text, 0.3);
    } else {
        const QColor ground = flatten(tokens.surface, Qt::white);
        colors.fill = mix_colors(ground, base, 0.1);
        colors.edge = mix_colors(base, ground, 0.55);
        colors.ink = base.darker(115);
    }
    return colors;
}

status_badge::status_badge(QWidget* parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
}

status_badge::status_badge(
    const status_kind kind, const QString& text, QWidget* parent
)
    : status_badge(parent) {
    set_status(kind, text);
}

void status_badge::set_status(const status_kind kind, const QString& text) {
    kind_ = kind;
    text_ = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

void status_badge::set_presentation(
    const material value, const platform_profile profile,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    updateGeometry();
    update();
}

QFont status_badge::label_font() const {
    QFont font = resolve_material(material_, profile_) == material::system
        ? this->font()
        : QFont(tokens_.font_family);
    if (resolve_material(material_, profile_) == material::system)
        return font;
    const qreal base
        = resolve_material(material_, profile_) == material::felt ? 12.5 : 12;
    font.setPixelSize(qRound(base * type_scale(profile_)));
    return font;
}

bool status_badge::has_icon() const {
    switch (kind_) {
    case status_kind::positive:
    case status_kind::negative:
    case status_kind::progress:
    case status_kind::live:
        return true;
    case status_kind::warning:
    case status_kind::neutral:
        break;
    }
    return false;
}

int status_badge::icon_size() const {
    return qRound(12 * type_scale(profile_));
}

QMargins status_badge::padding() const {
    const qreal m = type_scale(profile_);
    return { qRound(10 * m), qRound(4 * m), qRound(10 * m), qRound(4 * m) };
}

QSize status_badge::sizeHint() const {
    const QFontMetrics fm(label_font());
    const QMargins p = padding();
    int w = fm.horizontalAdvance(text_) + p.left() + p.right();
    if (has_icon())
        w += icon_size() + qRound(6 * type_scale(profile_));
    return { w, std::max(fm.height(), icon_size()) + p.top() + p.bottom() };
}

QSize status_badge::minimumSizeHint() const { return sizeHint(); }

void status_badge::paintEvent(QPaintEvent*) {
    const status_colors c = status_colors_for(kind_, tokens_);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setLayoutDirection(layoutDirection());
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal r = resolve_material(material_, profile_) == material::system
        ? tokens_.radius
        : box.height() / 2;
    const auto shade = [this](const QColor& color) {
        return isEnabled() ? color : mix_colors(color, tokens_.panel, 0.5);
    };
    p.setPen(QPen(shade(c.edge), 1, c.dashed ? Qt::DashLine : Qt::SolidLine));
    p.setBrush(c.fill);
    p.drawRoundedRect(box, r, r);

    const QMargins pad = padding();
    QRect content = rect().marginsRemoved(pad);
    if (has_icon()) {
        const int s = icon_size();
        const QRect icon(
            content.left(), content.top() + (content.height() - s) / 2, s, s
        );
        const glyph shape = kind_ == status_kind::positive ? glyph::check
            : kind_ == status_kind::negative               ? glyph::cross
            : kind_ == status_kind::progress               ? glyph::progress
                                                           : glyph::dot;
        // The live dot is the positive colour itself, like a signal lamp.
        const QColor ink = kind_ == status_kind::live ? c.edge : c.ink;
        paint_glyph(
            p, shape, QStyle::visualRect(layoutDirection(), rect(), icon),
            shade(ink)
        );
        content.setLeft(icon.right() + 1 + qRound(6 * type_scale(profile_)));
    }
    p.setFont(label_font());
    p.setPen(shade(c.ink));
    p.drawText(
        QStyle::visualRect(layoutDirection(), rect(), content),
        static_cast<int>(
            QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft).toInt()
        ) | Qt::AlignVCenter
            | Qt::TextSingleLine,
        text_
    );
}

void status_badge::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange) {
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        updateGeometry();
        update();
    }
}
} // namespace shared_ui::qt
