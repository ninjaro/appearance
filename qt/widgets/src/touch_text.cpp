#include "shared_ui/qt/touch_text.hpp"

#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QApplication>
#include <QEvent>
#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace shared_ui::qt {
namespace {
    struct tag_look {
        QColor fill;
        QColor edge;
        QColor ink;
        qreal pixels {};
        int weight {};
        qreal tracking {};
        qreal radius {};
        QMarginsF padding;
    };

    tag_look look_of(const touch_tokens& t, touch_tag_style style) {
        const QMarginsF tag(7, 3, 7, 3);
        switch (style) {
        case touch_tag_style::solid:
            return { t.text, {}, t.ground, 10, 600, 0.12, 5, tag };
        case touch_tag_style::outline:
            return { {}, t.line, t.muted, 10, 600, 0.12, 5, tag };
        case touch_tag_style::accent:
            return { t.accent, {},   t.on_accent, 11,
                     600,      0.14, 6,           QMarginsF(8, 4, 8, 4) };
        case touch_tag_style::positive:
            return { t.positive, {},   t.on_status, 12,
                     700,        0.14, 6,           QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::negative:
            return { t.negative, {},   t.on_status, 12,
                     700,        0.14, 6,           QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::chip:
            return { t.raised, {}, t.text, 12,
                     500,      0,  999,    QMarginsF(10, 4, 10, 4) };
        }
        return {};
    }
} // namespace

QSizeF touch_tag_size(
    const touch_tokens& tokens, const QString& text,
    const touch_tag_style style, const qreal scale
) {
    const auto look = look_of(tokens, style);
    const QFont font = touch_font(
        tokens, look.pixels * scale, look.weight, touch_face::mono,
        look.tracking
    );
    const QFontMetricsF metrics(font);
    // Tracking adds trailing space after the last glyph; trim it.
    const qreal width
        = metrics.horizontalAdvance(text) - look.pixels * scale * look.tracking;
    return {
        std::ceil(width + (look.padding.left() + look.padding.right()) * scale),
        std::ceil(
            metrics.height()
            + (look.padding.top() + look.padding.bottom()) * scale
        )
    };
}

QRectF paint_touch_tag(
    QPainter& painter, const touch_tokens& tokens, const QPointF& origin,
    const QString& text, const touch_tag_style style, const qreal scale
) {
    const auto look = look_of(tokens, style);
    const QRectF box(origin, touch_tag_size(tokens, text, style, scale));
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = std::min(look.radius * scale, box.height() / 2.0);
    painter.setPen(
        look.edge.isValid() ? QPen(look.edge, 1.0) : QPen(Qt::NoPen)
    );
    painter.setBrush(look.fill.isValid() ? QBrush(look.fill) : Qt::NoBrush);
    painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    painter.setPen(look.ink);
    painter.setFont(touch_font(
        tokens, look.pixels * scale, look.weight, touch_face::mono,
        look.tracking
    ));
    painter.drawText(
        box.adjusted(look.padding.left() * scale, 0, 0, 0),
        Qt::AlignLeft | Qt::AlignVCenter, text
    );
    painter.restore();
    return box;
}

touch_tag::touch_tag(
    const QString& text, const touch_tag_style style, QWidget* parent
)
    : QWidget(parent)
    , text_(text)
    , style_(style) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleName(text);
}

void touch_tag::set_text(const QString& text) {
    text_ = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

void touch_tag::set_style(const touch_tag_style style) {
    style_ = style;
    updateGeometry();
    update();
}

QSize touch_tag::sizeHint() const {
    return touch_tag_size(touch_tokens_for(*this), text_, style_)
        .toSize()
        .expandedTo({ 1, 1 });
}

void touch_tag::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto tokens = touch_tokens_for(*this);
    const QSizeF size = touch_tag_size(tokens, text_, style_);
    paint_touch_tag(
        painter, tokens, QPointF(0, (height() - size.height()) / 2.0), text_,
        style_
    );
}

QFont touch_type_font(const touch_tokens& t, const touch_type type) {
    switch (type) {
    case touch_type::display:
        return touch_font(t, 24, QFont::Bold, touch_face::display);
    case touch_type::heading:
        return touch_font(t, 22, QFont::Bold, touch_face::display);
    case touch_type::title:
        return touch_font(t, 19, QFont::DemiBold, touch_face::display);
    case touch_type::lead:
        return touch_font(t, 20, QFont::DemiBold, touch_face::display);
    case touch_type::item:
        return touch_font(t, 17, QFont::DemiBold);
    case touch_type::item_plain:
        return touch_font(t, 16);
    case touch_type::strong:
        return touch_font(t, 16, QFont::DemiBold);
    case touch_type::body:
        return touch_font(t, 15);
    case touch_type::small:
        return touch_font(t, 13);
    case touch_type::note:
        return touch_font(t, 12);
    case touch_type::caption:
        return touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
    case touch_type::caption_small:
        return touch_font(t, 10, QFont::Medium, touch_face::mono, 0.16);
    case touch_type::mono:
        return touch_font(t, 12, QFont::Normal, touch_face::mono);
    case touch_type::mono_body:
        return touch_font(t, 13, QFont::Normal, touch_face::mono);
    case touch_type::value:
        return touch_font(t, 16, QFont::Medium, touch_face::mono);
    case touch_type::figure:
        return touch_font(t, 44, QFont::DemiBold, touch_face::mono);
    }
    return touch_font(t, 15);
}

QColor touch_ink_color(const touch_tokens& t, const touch_ink ink) {
    switch (ink) {
    case touch_ink::text:
        return t.text;
    case touch_ink::muted:
        return t.muted;
    case touch_ink::label:
        return t.label;
    case touch_ink::accent:
        return t.accent;
    case touch_ink::positive:
        return t.positive;
    case touch_ink::negative:
        return t.negative;
    case touch_ink::danger:
        return t.danger;
    case touch_ink::on_accent:
        return t.on_accent;
    }
    return t.text;
}

touch_label::touch_label(
    const QString& text, const touch_type type, const touch_ink ink,
    QWidget* parent
)
    : QLabel(parent)
    , type_(type)
    , ink_(ink) {
    setText(
        type == touch_type::caption || type == touch_type::caption_small
            ? text.toUpper()
            : text
    );
    setTextFormat(Qt::PlainText);
    restyle();
}

void touch_label::set_type(const touch_type type, const touch_ink ink) {
    type_ = type;
    ink_ = ink;
    restyle();
}

void touch_label::set_custom_font(const QFont& font) {
    custom_ = font;
    restyle();
}

void touch_label::set_dimmed(const bool dimmed) {
    dimmed_ = dimmed;
    restyle();
}

bool touch_label::event(QEvent* event) {
    const bool handled = QLabel::event(event);
    // Show as well: a label may be polished before its row joins the scope
    // that decides its material.
    if (!restyling_
        && (event->type() == QEvent::ParentChange
            || event->type() == QEvent::Polish || event->type() == QEvent::Show
            || event->type() == QEvent::StyleChange
            || event->type() == QEvent::PaletteChange))
        restyle();
    return handled;
}

void touch_label::restyle() {
    restyling_ = true;
    // The label writes its derived ink into its own palette. Read the host
    // palette so showing or rescaling the label cannot tint that ink again.
    const auto scope = presentation_for(*this);
    const auto host_palette = parentWidget() ? parentWidget()->palette()
                                             : QApplication::palette(this);
    const auto tokens
        = touch_tokens_for(scope.value, host_palette, scope.context);
    setFont(custom_ ? *custom_ : touch_type_font(tokens, type_));
    QPalette colours = palette();
    QColor ink = touch_ink_color(tokens, ink_);
    if (dimmed_)
        ink = touch_alpha(ink, 0.45);
    colours.setColor(QPalette::WindowText, ink);
    colours.setColor(QPalette::Text, ink);
    setPalette(colours);
    restyling_ = false;
}

QString touch_signed(const qint64 value, const bool plus) {
    QString text = QString::number(value);
    if (value < 0)
        text[0] = QChar(0x2212);
    else if (plus && value > 0)
        text.prepend(u'+');
    return text;
}
} // namespace shared_ui::qt
