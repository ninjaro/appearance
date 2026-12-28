#include "shared_ui/qt/touch_buttons.hpp"

#include "shared_ui/qt/touch_kit.hpp"

#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace shared_ui::qt {
namespace {
    struct button_look {
        QColor fill;
        QColor edge;
        QColor ink;
        qreal radius = 12;
        int height = 52;
        qreal pixels = 15;
        int weight = QFont::Medium;
        bool mono = false;
    };

    button_look
    button_look_of(const touch_tokens& t, const touch_button_style style) {
        switch (style) {
        case touch_button_style::primary:
            return { t.accent, {}, t.on_accent, 12, 52, 16, QFont::DemiBold };
        case touch_button_style::secondary:
            return { t.raised, t.line, t.text, 12, 52, 16, QFont::Medium };
        case touch_button_style::outline:
            return { {}, t.line, t.text, 12, 52, 15, QFont::Medium };
        case touch_button_style::accent_outline:
            return { {},           touch_alpha(t.accent, 0.55),
                     t.accent,     10,
                     40,           14,
                     QFont::Medium };
        case touch_button_style::danger:
            return { {},
                     touch_alpha(t.danger, 0.55),
                     t.danger,
                     12,
                     52,
                     15,
                     QFont::DemiBold };
        case touch_button_style::ghost:
            return { {}, {}, t.text, 12, 52, 15, QFont::Medium };
        case touch_button_style::tile:
            return { t.raised, t.line, t.text, 14, 64, 15, QFont::DemiBold };
        case touch_button_style::icon:
            return { {}, t.line, t.text, 12, 56, 15 };
        case touch_button_style::bare_icon:
            return { {}, {}, t.text, 0, 48, 15 };
        case touch_button_style::key:
            return { t.raised, {}, t.text, 12, 52, 22, QFont::Medium, true };
        case touch_button_style::key_alt:
            return { touch_alpha(t.accent, 0.14),
                     {},
                     t.accent,
                     12,
                     52,
                     22,
                     QFont::Medium,
                     true };
        case touch_button_style::nudge:
            return {
                t.raised, t.line, t.text, 12, 56, 17, QFont::Medium, true
            };
        case touch_button_style::nudge_value:
            return { touch_alpha(t.accent, 0.12),
                     t.accent,
                     t.accent,
                     12,
                     56,
                     30,
                     QFont::DemiBold,
                     true };
        case touch_button_style::alert:
            return { t.danger, {}, t.on_status, 10, 44, 14, QFont::DemiBold };
        }
        return {};
    }
} // namespace

touch_button::touch_button(
    const QString& text, const touch_button_style style, QWidget* parent
)
    : QAbstractButton(parent)
    , style_(style) {
    setText(text);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void touch_button::set_style(const touch_button_style style) {
    style_ = style;
    updateGeometry();
    update();
}

void touch_button::set_icon(const touch_icon icon) {
    icon_ = icon;
    updateGeometry();
    update();
}

void touch_button::set_trailing(const QString& text) {
    trailing_ = text;
    updateGeometry();
    update();
}

void touch_button::set_height(const int height) {
    height_ = height;
    updateGeometry();
    update();
}

void touch_button::set_text_size(const qreal pixels) {
    text_size_ = pixels;
    updateGeometry();
    update();
}

int touch_button::natural_height() const {
    if (height_ > 0)
        return height_;
    return button_look_of(touch_tokens_for(*this), style_).height;
}

QFont touch_button::label_font(const touch_tokens& tokens) const {
    const auto look = button_look_of(tokens, style_);
    return touch_font(
        tokens, text_size_ > 0 ? text_size_ : look.pixels, look.weight,
        look.mono ? touch_face::mono : touch_face::sans
    );
}

QSize touch_button::sizeHint() const {
    const auto tokens = touch_tokens_for(*this);
    const int height = natural_height();
    if (style_ == touch_button_style::icon
        || style_ == touch_button_style::bare_icon)
        return { text().isEmpty() ? height : height + 40, height };
    const QFontMetricsF metrics(label_font(tokens));
    qreal width = metrics.horizontalAdvance(text()) + 36;
    if (icon_ != touch_icon::none)
        width += 30;
    if (!trailing_.isEmpty())
        width += metrics.horizontalAdvance(trailing_) + 16;
    return { static_cast<int>(std::ceil(std::max<qreal>(width, height))),
             height };
}

QSize touch_button::minimumSizeHint() const {
    const int height = natural_height();
    return { std::min(sizeHint().width(), height), height };
}

void touch_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto tokens = touch_tokens_for(*this);
    const auto look = button_look_of(tokens, style_);
    if (!isEnabled())
        painter.setOpacity(0.35);
    const qreal edge_width
        = style_ == touch_button_style::nudge_value ? 2.0 : 1.0;
    const QRectF box = QRectF(rect()).adjusted(
        edge_width / 2, edge_width / 2, -edge_width / 2, -edge_width / 2
    );
    QColor fill = look.fill;
    if (isDown() && fill.isValid())
        fill = fill.darker(112);
    else if (isDown())
        fill = touch_alpha(look.ink, 0.08);
    painter.setPen(
        look.edge.isValid() ? QPen(look.edge, edge_width) : QPen(Qt::NoPen)
    );
    painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
    if (look.radius > 0)
        painter.drawRoundedRect(box, look.radius, look.radius);
    else if (fill.isValid())
        painter.drawRect(box);
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(tokens.accent, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(
            box.adjusted(1, 1, -1, -1), std::max<qreal>(look.radius - 1, 2),
            std::max<qreal>(look.radius - 1, 2)
        );
    }
    const qreal icon_room = icon_ != touch_icon::none ? 30 : 0;
    const QFont font = fit_touch_font(
        label_font(tokens), text(), width() - 24 - icon_room,
        text_size_ > 0 ? text_size_ : look.pixels
    );
    painter.setFont(font);
    painter.setPen(look.ink);
    const QFontMetricsF metrics(font);
    const qreal icon_side = style_ == touch_button_style::icon
            || style_ == touch_button_style::bare_icon
        ? 22.0
        : 20.0;
    if (style_ == touch_button_style::tile) {
        qreal x = 14;
        if (icon_ != touch_icon::none) {
            paint_touch_icon(
                painter, icon_,
                QRectF(x, (height() - icon_side) / 2.0, icon_side, icon_side),
                look.ink
            );
            x += icon_side + 10;
        }
        QRectF text_box(x, 0, width() - x - 14, height());
        if (!trailing_.isEmpty()) {
            painter.save();
            painter.setFont(
                touch_font(tokens, 13, QFont::Medium, touch_face::mono)
            );
            painter.setPen(tokens.muted);
            painter.drawText(
                text_box, Qt::AlignRight | Qt::AlignVCenter, trailing_
            );
            painter.restore();
        }
        painter.drawText(
            text_box, Qt::AlignLeft | Qt::AlignVCenter,
            metrics.elidedText(text(), Qt::ElideRight, text_box.width())
        );
        return;
    }
    if (text().isEmpty()) {
        paint_touch_icon(
            painter, icon_,
            QRectF(
                (width() - icon_side) / 2.0, (height() - icon_side) / 2.0,
                icon_side, icon_side
            ),
            look.ink
        );
        return;
    }
    const qreal text_width = metrics.horizontalAdvance(text());
    const qreal gap = icon_ != touch_icon::none ? 10 : 0;
    const qreal content
        = text_width + (icon_ != touch_icon::none ? icon_side - 2 + gap : 0);
    qreal x = std::max(0.0, (width() - content) / 2.0);
    if (icon_ != touch_icon::none) {
        const qreal side = icon_side - 2;
        paint_touch_icon(
            painter, icon_, QRectF(x, (height() - side) / 2.0, side, side),
            look.ink
        );
        x += side + gap;
    }
    const QRectF text_box(x, 0, width() - x, height());
    painter.drawText(
        text_box, Qt::AlignLeft | Qt::AlignVCenter,
        metrics.elidedText(text(), Qt::ElideRight, width() - x)
    );
}

touch_tool_button::touch_tool_button(
    const touch_icon icon, const QString& text, QWidget* parent
)
    : QAbstractButton(parent)
    , icon_(icon) {
    setText(text);
    setAccessibleName(text);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_tool_button::set_icon(const touch_icon icon) {
    icon_ = icon;
    update();
}

void touch_tool_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.35);
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);
    painter.setPen(Qt::NoPen);
    if (isChecked()) {
        painter.setBrush(touch_alpha(t.accent, 0.14));
        painter.drawRoundedRect(box, 12, 12);
    } else if (isDown()) {
        painter.setBrush(t.raised);
        painter.drawRoundedRect(box, 12, 12);
    }
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(box, 12, 12);
    }
    const QColor ink = isChecked() ? t.accent : t.muted;
    paint_touch_icon(
        painter, icon_, QRectF(width() / 2.0 - 11, 9, 22, 22), ink
    );
    const QFont font = fit_touch_font(
        touch_font(t, label_pixels, QFont::Medium), text(), width() - 4,
        label_pixels
    );
    painter.setFont(font);
    painter.setPen(isChecked() ? t.accent : t.text);
    const QFontMetricsF metrics(font);
    painter.drawText(
        QRectF(2, 35, width() - 4, metrics.height() + 2),
        Qt::AlignHCenter | Qt::AlignTop,
        metrics.elidedText(text(), Qt::ElideRight, width() - 4)
    );
}

QSize touch_tool_button::sizeHint() const {
    return { 64, minimumSizeHint().height() };
}

QSize touch_tool_button::minimumSizeHint() const {
    // Icon row, then one label line at the reader's text size.
    const QFontMetricsF metrics(
        touch_font(touch_tokens_for(*this), label_pixels, QFont::Medium)
    );
    return {
        48, std::max(60, 35 + static_cast<int>(std::ceil(metrics.height())) + 6)
    };
}
} // namespace shared_ui::qt
