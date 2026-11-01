#include "shared_ui/qt/touch_kit.hpp"

#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QEvent>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace shared_ui::qt {
QColor touch_alpha(const QColor& color, const qreal alpha) {
    QColor value = color;
    value.setAlphaF(static_cast<float>(std::clamp(alpha, 0.0, 1.0)));
    return value;
}

touch_tokens touch_tokens_for(
    const material value, const QPalette& palette,
    const material_context& context
) {
    touch_tokens t;
    if (value == material::system) {
        const auto m = tokens_for(
            material::system, platform_profile::android, palette, context
        );
        t.ground = palette.color(QPalette::Window);
        t.table = context.felt_surface.isValid()
            ? context.felt_surface
            : palette.color(QPalette::Base);
        t.paper = palette.color(QPalette::Base);
        t.paper_ink = palette.color(QPalette::Text);
        t.paper_muted = mix_colors(t.paper_ink, t.paper, 0.35);
        t.paper_caption = t.paper_muted;
        t.text = palette.color(QPalette::WindowText);
        t.text_soft = t.text;
        t.muted = mix_colors(t.text, t.ground, 0.3);
        t.accent = palette.color(QPalette::Highlight);
        t.on_accent = palette.color(QPalette::HighlightedText);
        t.positive = m.positive;
        t.negative = m.negative;
        t.on_negative = t.paper_ink;
        t.highlight = t.accent;
        t.danger = QColor(0x8a, 0x23, 0x18);
        t.danger_fill = QColor(0xff, 0xe3, 0xdc);
        t.tile = palette.color(QPalette::Base);
        t.sans = m.font_family;
        t.mono = m.mono_family;
        return t;
    }
    register_material_fonts();
    const auto felt = tokens_for(
        material::felt, platform_profile::android, palette, context
    );
    t.ground = QColor(0x04, 0x24, 0x0f);
    const QColor base(0x0a, 0x50, 0x28);
    t.table = context.felt_surface.isValid()
        ? flatten(context.felt_surface, base)
        : base;
    t.paper = QColor(0xf3, 0xef, 0xe4);
    t.paper_ink = QColor(0x04, 0x24, 0x0f);
    t.paper_muted = QColor(0x3d, 0x4a, 0x40);
    t.paper_caption = QColor(0x5c, 0x4a, 0x12);
    t.text = QColor(0xf3, 0xef, 0xe4);
    t.text_soft = QColor(0xe6, 0xe2, 0xd4);
    t.muted = QColor(0xc9, 0xd2, 0xca);
    t.accent = QColor(0xd4, 0xaf, 0x37);
    t.on_accent = t.paper_ink;
    t.positive = QColor(0x7f, 0xe0, 0xbf);
    t.negative = QColor(0xff, 0x8f, 0x7a);
    t.on_negative = QColor(0x2a, 0x0b, 0x05);
    t.highlight = QColor(0xff, 0xd2, 0x7a);
    t.danger = QColor(0x8a, 0x23, 0x18);
    t.danger_fill = QColor(0xff, 0xe3, 0xdc);
    t.tile = QColor(0xff, 0xff, 0xff);
    t.sans = felt.font_family;
    t.mono = felt.mono_family;
    return t;
}

touch_tokens touch_tokens_for(const QWidget& widget) {
    const auto scope = presentation_for(widget);
    return touch_tokens_for(scope.value, widget.palette(), scope.context);
}

QFont touch_font(
    const touch_tokens& tokens, const qreal pixels, const int weight,
    const bool mono, const qreal tracking
) {
    QFont font(mono ? tokens.mono : tokens.sans);
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(pixels))));
    font.setWeight(static_cast<QFont::Weight>(weight));
    if (tracking != 0.0)
        font.setLetterSpacing(QFont::AbsoluteSpacing, pixels * tracking);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

namespace {
    // Stroke icons on the kit's 24-unit grid.
    void stroke(QPainter& painter, const QPainterPath& path, qreal width) {
        QPen pen = painter.pen();
        pen.setWidthF(width);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }

    QPainterPath polyline(std::initializer_list<QPointF> points) {
        QPainterPath path;
        bool first = true;
        for (const auto& point : points) {
            if (first)
                path.moveTo(point);
            else
                path.lineTo(point);
            first = false;
        }
        return path;
    }

    void rays(QPainterPath& path, qreal inner, qreal outer, int count) {
        for (int i = 0; i < count; ++i) {
            const qreal angle = i * 2.0 * std::acos(-1.0) / count;
            path.moveTo(
                12 + inner * std::cos(angle), 12 + inner * std::sin(angle)
            );
            path.lineTo(
                12 + outer * std::cos(angle), 12 + outer * std::sin(angle)
            );
        }
    }
} // namespace

void paint_touch_icon(
    QPainter& painter, const touch_icon icon, const QRectF& box,
    const QColor& color
) {
    if (icon == touch_icon::none || box.isEmpty())
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal side = std::min(box.width(), box.height());
    painter.translate(box.center() - QPointF(side / 2.0, side / 2.0));
    painter.scale(side / 24.0, side / 24.0);
    painter.setPen(QPen(color));
    QPainterPath path;
    switch (icon) {
    case touch_icon::none:
        break;
    case touch_icon::back:
        stroke(painter, polyline({ { 15, 6 }, { 9, 12 }, { 15, 18 } }), 2);
        break;
    case touch_icon::chevron:
        stroke(painter, polyline({ { 9, 6 }, { 15, 12 }, { 9, 18 } }), 2);
        break;
    case touch_icon::close:
        path.moveTo(6, 6);
        path.lineTo(18, 18);
        path.moveTo(18, 6);
        path.lineTo(6, 18);
        stroke(painter, path, 2);
        break;
    case touch_icon::plus:
        path.moveTo(12, 5);
        path.lineTo(12, 19);
        path.moveTo(5, 12);
        path.lineTo(19, 12);
        stroke(painter, path, 2.2);
        break;
    case touch_icon::minus:
        stroke(painter, polyline({ { 5, 12 }, { 19, 12 } }), 2.2);
        break;
    case touch_icon::pause:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(6, 5, 4, 14), 1, 1);
        painter.drawRoundedRect(QRectF(14, 5, 4, 14), 1, 1);
        break;
    case touch_icon::play:
        path.moveTo(7, 4.5);
        path.lineTo(7, 19.5);
        path.lineTo(19, 12);
        path.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.fillPath(path, color);
        break;
    case touch_icon::sun:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9.5, 8);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::appearance:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9, 4);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::chart:
        path.moveTo(4, 20);
        path.lineTo(4, 10);
        path.moveTo(10, 20);
        path.lineTo(10, 4);
        path.moveTo(16, 20);
        path.lineTo(16, 13);
        path.moveTo(22, 20);
        path.lineTo(2, 20);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::book:
        path.addRoundedRect(QRectF(4, 3, 12, 17), 2, 2);
        path.moveTo(8, 7);
        path.lineTo(12, 7);
        path.moveTo(8, 11);
        path.lineTo(12, 11);
        path.moveTo(19, 7);
        path.lineTo(19, 20);
        path.quadTo(19, 21, 18, 21);
        path.lineTo(8, 21);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::search:
        path.addEllipse(QPointF(11, 11), 6.5, 6.5);
        path.moveTo(16, 16);
        path.lineTo(20.5, 20.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::swap:
        path = polyline({ { 7, 4 }, { 3, 8 }, { 7, 12 } });
        path.moveTo(3, 8);
        path.lineTo(17, 8);
        path.moveTo(17, 20);
        path.lineTo(21, 16);
        path.lineTo(17, 12);
        path.moveTo(21, 16);
        path.lineTo(7, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::details:
        path.addRoundedRect(QRectF(5, 3, 14, 18), 2, 2);
        path.moveTo(9, 8);
        path.lineTo(15, 8);
        path.moveTo(9, 12);
        path.lineTo(15, 12);
        path.moveTo(9, 16);
        path.lineTo(12, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::corrections:
        path.moveTo(4, 6);
        path.lineTo(20, 6);
        path.moveTo(4, 12);
        path.lineTo(14, 12);
        path.moveTo(4, 18);
        path.lineTo(11, 18);
        path.addEllipse(QPointF(18, 17), 3, 3);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::lock:
        path.addRoundedRect(QRectF(5, 11, 14, 9), 2, 2);
        path.moveTo(8, 11);
        path.lineTo(8, 8);
        path.arcTo(QRectF(8, 4, 8, 8), 180, -180);
        path.lineTo(16, 11);
        stroke(painter, path, 2);
        break;
    case touch_icon::timer:
        path.addEllipse(QPointF(12, 13), 8, 8);
        path.moveTo(12, 9);
        path.lineTo(12, 13);
        path.lineTo(14.5, 15.5);
        path.moveTo(9.5, 2.5);
        path.lineTo(14.5, 2.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::keypad:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                painter.drawEllipse(
                    QPointF(6.0 + 6 * column, 6.0 + 6 * row), 1.7, 1.7
                );
        break;
    case touch_icon::info:
        path.addEllipse(QPointF(12, 12), 9, 9);
        path.moveTo(12, 11);
        path.lineTo(12, 17);
        path.moveTo(12, 7.5);
        path.lineTo(12, 8);
        stroke(painter, path, 2);
        break;
    case touch_icon::backspace:
        path = polyline(
            { { 9, 5 }, { 21, 5 }, { 21, 19 }, { 9, 19 }, { 2.5, 12 } }
        );
        path.closeSubpath();
        path.moveTo(12, 9);
        path.lineTo(17, 15);
        path.moveTo(17, 9);
        path.lineTo(12, 15);
        stroke(painter, path, 2);
        break;
    case touch_icon::check:
        stroke(painter, polyline({ { 5, 12.5 }, { 10, 17 }, { 19, 7 } }), 2.4);
        break;
    }
    painter.restore();
}

namespace {
    struct tag_look {
        QColor fill;
        QColor edge;
        QColor ink;
        qreal pixels;
        int weight;
        qreal tracking;
        qreal radius;
        QMarginsF padding;
    };

    tag_look look_of(const touch_tokens& t, touch_tag_style style) {
        const QMarginsF tag(7, 3, 7, 3);
        switch (style) {
        case touch_tag_style::ink:
            return { t.paper_ink, {}, t.paper, 10, 600, 0.12, 5, tag };
        case touch_tag_style::ink_outline:
            return { {},          touch_alpha(t.paper_ink, 0.4),
                     t.paper_ink, 10,
                     600,         0.12,
                     5,           tag };
        case touch_tag_style::paper:
            return { t.paper, {}, t.paper_ink, 10, 600, 0.12, 5, tag };
        case touch_tag_style::outline:
            return {
                {}, touch_alpha(t.text, 0.3), t.text_soft, 10, 600, 0.12, 5, tag
            };
        case touch_tag_style::accent:
            return { t.accent, {},   t.on_accent, 11,
                     500,      0.14, 6,           QMarginsF(8, 4, 8, 4) };
        case touch_tag_style::positive:
            return { t.positive, {},   t.paper_ink, 12,
                     700,        0.14, 6,           QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::negative:
            return { t.negative, {}, t.on_negative,        12, 700,
                     0.14,       6,  QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::chip_paper:
            return { touch_alpha(t.paper_ink, 0.08),
                     touch_alpha(t.paper_ink, 0.18),
                     t.paper_ink,
                     12,
                     400,
                     0,
                     999,
                     QMarginsF(10, 4, 10, 4) };
        case touch_tag_style::chip:
            return { {},  touch_alpha(t.text, 0.25), t.text_soft, 11, 500, 0,
                     999, QMarginsF(9, 4, 9, 4) };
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
        tokens, look.pixels * scale, look.weight, true, look.tracking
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
        tokens, look.pixels * scale, look.weight, true, look.tracking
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
        return touch_font(t, 24, QFont::Bold);
    case touch_type::heading:
        return touch_font(t, 22, QFont::Bold);
    case touch_type::title:
        return touch_font(t, 19, QFont::DemiBold);
    case touch_type::lead:
        return touch_font(t, 20, QFont::DemiBold);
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
        return touch_font(t, 11, QFont::Medium, true, 0.14);
    case touch_type::caption_small:
        return touch_font(t, 10, QFont::Medium, true, 0.16);
    case touch_type::mono:
        return touch_font(t, 12, QFont::Normal, true);
    case touch_type::mono_body:
        return touch_font(t, 13, QFont::Normal, true);
    case touch_type::value:
        return touch_font(t, 16, QFont::Medium, true);
    case touch_type::figure:
        return touch_font(t, 44, QFont::DemiBold, true);
    }
    return touch_font(t, 15);
}

QColor touch_ink_color(const touch_tokens& t, const touch_ink ink) {
    switch (ink) {
    case touch_ink::text:
        return t.text;
    case touch_ink::soft:
        return t.text_soft;
    case touch_ink::muted:
        return t.muted;
    case touch_ink::accent:
        return t.accent;
    case touch_ink::positive:
        return t.positive;
    case touch_ink::negative:
        return t.negative;
    case touch_ink::paper_ink:
        return t.paper_ink;
    case touch_ink::paper_muted:
        return t.paper_muted;
    case touch_ink::paper_caption:
        return t.paper_caption;
    case touch_ink::danger:
        return t.danger;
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

bool touch_keyboard_focus(const QWidget& widget) {
    return widget.hasFocus()
        && widget.window()->testAttribute(Qt::WA_KeyboardFocusChange);
}

bool touch_label::event(QEvent* event) {
    const bool handled = QLabel::event(event);
    // Show as well: a label may be polished before its row joins the scope
    // that decides its material.
    if (!restyling_
        && (event->type() == QEvent::ParentChange
            || event->type() == QEvent::Polish || event->type() == QEvent::Show
            || event->type() == QEvent::PaletteChange))
        restyle();
    return handled;
}

void touch_label::restyle() {
    restyling_ = true;
    const auto tokens = touch_tokens_for(*this);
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
            return { t.accent, {}, t.on_accent, 12, 52, 16, QFont::Bold };
        case touch_button_style::dark:
            return { t.paper_ink, {}, t.paper, 12, 52, 16, QFont::Bold };
        case touch_button_style::paper:
            return { t.paper, {}, t.paper_ink, 14, 56, 17, QFont::Bold };
        case touch_button_style::outline:
            return { {}, touch_alpha(t.text, 0.25), t.text, 12, 52, 15 };
        case touch_button_style::outline_accent:
            return { {}, touch_alpha(t.accent, 0.5), t.accent, 10, 40, 14 };
        case touch_button_style::outline_ink:
            return {
                {}, touch_alpha(t.paper_ink, 0.3), t.paper_ink, 12, 52, 15
            };
        case touch_button_style::danger:
            return { {}, QColor(160, 40, 20, 115), t.danger, 12, 52,
                     15, QFont::DemiBold };
        case touch_button_style::link:
            return { {}, {}, t.paper_ink, 0, 52, 15, QFont::DemiBold };
        case touch_button_style::tile:
            return { t.tile,
                     touch_alpha(t.paper_ink, 0.2),
                     t.paper_ink,
                     14,
                     64,
                     15,
                     QFont::DemiBold };
        case touch_button_style::icon:
            return { {}, touch_alpha(t.text, 0.3), t.text, 12, 56, 15 };
        case touch_button_style::bare_icon:
            return { {}, {}, t.text, 0, 48, 15 };
        case touch_button_style::key:
            return { touch_alpha(t.text, 0.09),
                     {},
                     t.text,
                     10,
                     50,
                     21,
                     QFont::Medium,
                     true };
        case touch_button_style::key_alt:
            return { touch_alpha(t.accent, 0.18),
                     {},
                     t.accent,
                     10,
                     50,
                     21,
                     QFont::Medium,
                     true };
        case touch_button_style::nudge:
            return { touch_alpha(t.text, 0.06),
                     touch_alpha(t.text, 0.22),
                     t.text,
                     12,
                     56,
                     17,
                     QFont::Medium,
                     true };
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
            return { t.danger, {}, t.paper, 10, 44, 14, QFont::DemiBold };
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

void touch_button::set_on_paper(const bool paper) {
    paper_ = paper;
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
        look.mono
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
    auto look = button_look_of(tokens, style_);
    if (paper_ && style_ == touch_button_style::bare_icon)
        look.ink = tokens.paper_ink;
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
    const QFont font = label_font(tokens);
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
            painter.setFont(touch_font(tokens, 13, QFont::Medium, true));
            painter.setPen(tokens.paper_muted);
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
    painter.drawText(text_box, Qt::AlignLeft | Qt::AlignVCenter, text());
    if (style_ == touch_button_style::link) {
        const qreal y = height() / 2.0 + metrics.ascent() / 2.0 + 4;
        painter.setPen(QPen(look.ink, 1.2));
        painter.drawLine(QPointF(x, y), QPointF(x + text_width, y));
    }
}

touch_choice::touch_choice(
    const QStringList& options, const touch_choice_style style, QWidget* parent
)
    : QWidget(parent)
    , options_(options)
    , style_(style) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    stretch_ = style == touch_choice_style::steps;
}

void touch_choice::set_options(const QStringList& options) {
    options_ = options;
    current_ = std::clamp(current_, 0, std::max(0, int(options.size()) - 1));
    updateGeometry();
    update();
}

void touch_choice::set_current(const int index) {
    if (index < 0 || index >= options_.size() || index == current_)
        return;
    current_ = index;
    update();
}

void touch_choice::set_stretch(const bool stretch) {
    stretch_ = stretch;
    updateGeometry();
    update();
}

int touch_choice::segment_height() const {
    switch (style_) {
    case touch_choice_style::steps:
        return 30;
    case touch_choice_style::filters:
        return 36;
    case touch_choice_style::dark:
    case touch_choice_style::paper:
        return 42;
    }
    return 42;
}

QFont touch_choice::option_font(const touch_tokens& tokens, bool on) const {
    switch (style_) {
    case touch_choice_style::steps:
        return touch_font(
            tokens, 12, on ? QFont::DemiBold : QFont::Normal, true
        );
    case touch_choice_style::filters:
        return touch_font(tokens, 13, QFont::Medium);
    case touch_choice_style::dark:
    case touch_choice_style::paper:
        return touch_font(tokens, 14, on ? QFont::DemiBold : QFont::Medium);
    }
    return touch_font(tokens, 14);
}

qreal touch_choice::natural_width(const int index) const {
    const auto tokens = touch_tokens_for(*this);
    const QFontMetricsF metrics(option_font(tokens, true));
    const qreal text = metrics.horizontalAdvance(options_.at(index));
    switch (style_) {
    case touch_choice_style::filters:
        return text + 28;
    case touch_choice_style::paper:
        return std::max(80.0, text + 24);
    default:
        return std::max(72.0, text + 24);
    }
}

QList<QRectF> touch_choice::segments() const {
    QList<QRectF> result;
    const int count = int(options_.size());
    if (count == 0)
        return result;
    const bool tray = style_ == touch_choice_style::dark
        || style_ == touch_choice_style::paper;
    const qreal pad = tray ? 3 : 0;
    const qreal gap = tray ? 3 : 8;
    const qreal h = segment_height();
    if (stretch_) {
        const qreal w = (width() - 2 * pad - gap * (count - 1)) / count;
        for (int i = 0; i < count; ++i)
            result.append(QRectF(pad + i * (w + gap), pad, w, h));
        return result;
    }
    qreal x = pad;
    for (int i = 0; i < count; ++i) {
        const qreal w = natural_width(i);
        result.append(QRectF(x, pad, w, h));
        x += w + gap;
    }
    // Right-align trays inside wider rows, as the kit's rows do.
    const qreal used = x - gap + pad;
    if (tray && used < width())
        for (auto& segment : result)
            segment.translate(width() - used, 0);
    return result;
}

QSize touch_choice::sizeHint() const {
    const bool tray = style_ == touch_choice_style::dark
        || style_ == touch_choice_style::paper;
    const qreal pad = tray ? 3 : 0;
    const qreal gap = tray ? 3 : 8;
    qreal width = 2 * pad;
    for (int i = 0; i < options_.size(); ++i)
        width += natural_width(i) + (i ? gap : 0);
    return { static_cast<int>(std::ceil(width)),
             segment_height() + static_cast<int>(2 * pad) };
}

void touch_choice::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    const auto boxes = segments();
    if (boxes.isEmpty())
        return;
    if (style_ == touch_choice_style::dark
        || style_ == touch_choice_style::paper) {
        QRectF tray = boxes.front().united(boxes.back()).adjusted(-3, -3, 3, 3);
        painter.setPen(Qt::NoPen);
        painter.setBrush(
            style_ == touch_choice_style::dark ? QColor(0, 0, 0, 77)
                                               : touch_alpha(t.paper_ink, 0.08)
        );
        painter.drawRoundedRect(tray, 10, 10);
    }
    for (int i = 0; i < boxes.size(); ++i) {
        const bool on = i == current_;
        const QRectF box = boxes.at(i);
        QColor fill;
        QColor edge;
        QColor ink;
        qreal radius = 8;
        switch (style_) {
        case touch_choice_style::dark:
            fill = on ? t.paper : QColor();
            ink = on ? t.paper_ink : t.muted;
            break;
        case touch_choice_style::paper:
            fill = on ? t.paper_ink : QColor();
            ink = on ? t.paper : t.paper_muted;
            break;
        case touch_choice_style::steps:
            fill = on ? t.accent : touch_alpha(t.text, 0.08);
            ink = on ? t.on_accent : t.muted;
            break;
        case touch_choice_style::filters:
            fill = on ? t.paper : QColor();
            edge = on ? t.paper : touch_alpha(t.text, 0.25);
            ink = on ? t.paper_ink : t.text;
            radius = box.height() / 2.0;
            break;
        }
        painter.setPen(edge.isValid() ? QPen(edge, 1.0) : QPen(Qt::NoPen));
        painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
        if (fill.isValid() || edge.isValid())
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
            );
        painter.setPen(ink);
        painter.setFont(option_font(t, on));
        painter.drawText(box, Qt::AlignCenter, options_.at(i));
        if (on && touch_keyboard_focus(*this)) {
            painter.setPen(QPen(t.accent, 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), radius, radius);
        }
    }
}

void touch_choice::mouseReleaseEvent(QMouseEvent* event) {
    if (!isEnabled())
        return;
    const auto boxes = segments();
    for (int i = 0; i < boxes.size(); ++i)
        if (boxes.at(i).contains(event->position()) && i != current_) {
            current_ = i;
            update();
            emit current_changed(i);
            return;
        }
}

void touch_choice::keyPressEvent(QKeyEvent* event) {
    int next = current_;
    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up)
        next = std::max(0, current_ - 1);
    else if (event->key() == Qt::Key_Right || event->key() == Qt::Key_Down)
        next = std::min(int(options_.size()) - 1, current_ + 1);
    else {
        QWidget::keyPressEvent(event);
        return;
    }
    if (next != current_) {
        current_ = next;
        update();
        emit current_changed(next);
    }
}

void touch_choice::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        update();
}

touch_switch::touch_switch(QWidget* parent)
    : QAbstractButton(parent) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void touch_switch::set_on_paper(const bool paper) {
    paper_ = paper;
    update();
}

void touch_switch::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const bool on = isChecked();
    if (!isEnabled() && !on)
        painter.setOpacity(0.45);
    const QRectF track((width() - 52) / 2.0, (height() - 32) / 2.0, 52, 32);
    QColor fill;
    QColor knob;
    if (paper_) {
        fill = on ? t.paper_ink : touch_alpha(t.paper_ink, 0.18);
        knob = on ? t.accent : QColor(Qt::white);
    } else {
        fill = on ? t.accent : touch_alpha(t.text, 0.2);
        knob = on ? t.ground : t.muted;
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(track, 16, 16);
    painter.setBrush(knob);
    const qreal x = on ? track.right() - 28 : track.left() + 4;
    painter.drawEllipse(QRectF(x, track.top() + 4, 24, 24));
    if (touch_keyboard_focus(*this)) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(paper_ ? t.paper_ink : t.text, 1.5));
        painter.drawRoundedRect(track.adjusted(-2, -2, 2, 2), 18, 18);
    }
}

touch_stepper::touch_stepper(QWidget* parent)
    : QWidget(parent)
    , less_(new touch_button({}, touch_button_style::icon, this))
    , more_(new touch_button({}, touch_button_style::icon, this)) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    for (auto* button : { less_, more_ }) {
        button->set_height(44);
        button->setFixedSize(44, 44);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
    }
    less_->set_icon(touch_icon::minus);
    more_->set_icon(touch_icon::plus);
    less_->setObjectName(QStringLiteral("touch_stepper_less"));
    more_->setObjectName(QStringLiteral("touch_stepper_more"));
    set_accessible_names(tr("Less"), tr("More"));
    connect(less_, &QAbstractButton::clicked, this, [this] { step_by(-1); });
    connect(more_, &QAbstractButton::clicked, this, [this] { step_by(1); });
    refresh();
}

void touch_stepper::set_range(const double minimum, const double maximum) {
    minimum_ = std::min(minimum, maximum);
    maximum_ = std::max(minimum, maximum);
    value_ = std::clamp(value_, minimum_, maximum_);
    refresh();
}

void touch_stepper::set_step(const double step) { step_ = step > 0 ? step : 1; }

void touch_stepper::set_value(const double value) {
    value_ = std::clamp(value, minimum_, maximum_);
    refresh();
}

void touch_stepper::set_formatter(std::function<QString(double)> format) {
    format_ = std::move(format);
    refresh();
}

void touch_stepper::set_on_paper(const bool paper) {
    paper_ = paper;
    for (auto* button : { less_, more_ })
        button->set_style(
            paper ? touch_button_style::outline_ink : touch_button_style::icon
        );
    update();
}

void touch_stepper::set_value_width(const int width) {
    value_width_ = width;
    refresh();
}

void touch_stepper::set_accessible_names(
    const QString& less, const QString& more
) {
    less_->setAccessibleName(less);
    more_->setAccessibleName(more);
}

QString touch_stepper::text() const {
    return format_ ? format_(value_) : QLocale().toString(value_, 'f', 0);
}

QSize touch_stepper::sizeHint() const {
    return { 44 * 2 + 8 + value_width_, 44 };
}

void touch_stepper::refresh() {
    less_->move(0, 0);
    more_->move(44 + 4 + value_width_ + 4, 0);
    less_->setEnabled(isEnabled() && value_ > minimum_);
    more_->setEnabled(isEnabled() && value_ < maximum_);
    setAccessibleDescription(text());
    updateGeometry();
    update();
}

void touch_stepper::step_by(const int steps) {
    const double next = std::clamp(value_ + steps * step_, minimum_, maximum_);
    if (next == value_)
        return;
    value_ = next;
    refresh();
    QAccessibleValueChangeEvent event(this, value_);
    QAccessible::updateAccessibility(&event);
    emit value_changed(value_);
}

void touch_stepper::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    painter.setFont(touch_font(t, 18, QFont::Medium, true));
    painter.setPen(paper_ ? t.paper_ink : t.text);
    const QRectF box(48, 0, value_width_, height());
    painter.drawText(box, Qt::AlignCenter, text());
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2));
        painter.drawLine(
            QPointF(box.left() + 8, height() - 4),
            QPointF(box.right() - 8, height() - 4)
        );
    }
}

void touch_stepper::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Right:
    case Qt::Key_Plus:
        step_by(1);
        break;
    case Qt::Key_Down:
    case Qt::Key_Left:
    case Qt::Key_Minus:
        step_by(-1);
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void touch_stepper::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        refresh();
}

touch_panel::touch_panel(const touch_surface surface, QWidget* parent)
    : QFrame(parent)
    , surface_(surface) {
    setFrameShape(QFrame::NoFrame);
}

void touch_panel::set_surface(const touch_surface surface) {
    surface_ = surface;
    update();
}

void touch_panel::paintEvent(QPaintEvent*) {
    if (surface_ == touch_surface::transparent)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const QRectF box = QRectF(rect());
    const auto rounded = [&](const QColor& fill, const QColor& edge,
                             qreal radius, qreal edge_width = 1.0) {
        painter.setPen(
            edge.isValid() ? QPen(edge, edge_width) : QPen(Qt::NoPen)
        );
        painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
        const qreal inset = edge.isValid() ? edge_width / 2.0 : 0.0;
        painter.drawRoundedRect(
            box.adjusted(inset, inset, -inset, -inset), radius, radius
        );
    };
    const auto top_rounded = [&](const QColor& fill, qreal radius) {
        QPainterPath path;
        path.moveTo(0, box.bottom() + 1);
        path.lineTo(0, radius);
        path.quadTo(0, 0, radius, 0);
        path.lineTo(box.right() - radius, 0);
        path.quadTo(box.right(), 0, box.right(), radius);
        path.lineTo(box.right(), box.bottom() + 1);
        path.closeSubpath();
        painter.fillPath(path, fill);
        return path;
    };
    switch (surface_) {
    case touch_surface::transparent:
        return;
    case touch_surface::ground:
        painter.fillRect(box, t.ground);
        return;
    case touch_surface::table:
        painter.fillRect(box, t.table);
        return;
    case touch_surface::bar:
        painter.fillRect(box, t.ground);
        painter.setPen(QPen(touch_alpha(t.accent, 0.25), 1.0));
        if (property("touch_edge").toString() == QStringLiteral("top"))
            painter.drawLine(QPointF(0, 0.5), QPointF(box.right(), 0.5));
        else
            painter.drawLine(
                QPointF(0, box.bottom() - 0.5),
                QPointF(box.right(), box.bottom() - 0.5)
            );
        return;
    case touch_surface::footer: {
        for (int i = 0; i < 6; ++i) {
            painter.fillRect(
                QRectF(0, -12 + i * 2, box.width(), 2),
                QColor(0, 0, 0, 6 + i * 4)
            );
        }
        const QColor fill = property("touch_fill").value<QColor>();
        painter.fillRect(box, fill.isValid() ? fill : t.ground);
        painter.setPen(QPen(touch_alpha(t.text, 0.1), 1.0));
        painter.drawLine(QPointF(0, 0.5), QPointF(box.right(), 0.5));
        return;
    }
    case touch_surface::section:
        rounded(touch_alpha(t.text, 0.05), touch_alpha(t.text, 0.08), 14);
        return;
    case touch_surface::paper:
        rounded(t.paper, {}, 16);
        return;
    case touch_surface::paper_selected:
        rounded(t.paper, t.accent, 16, 2.0);
        return;
    case touch_surface::sheet_paper:
        top_rounded(t.paper, 22);
        return;
    case touch_surface::sheet_dark: {
        top_rounded(t.ground, 22);
        QPainterPath edge;
        edge.moveTo(0.5, 22);
        edge.quadTo(0.5, 0.5, 22, 0.5);
        edge.lineTo(box.right() - 22, 0.5);
        edge.quadTo(box.right() - 0.5, 0.5, box.right() - 0.5, 22);
        painter.setPen(QPen(touch_alpha(t.accent, 0.4), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(edge);
        return;
    }
    case touch_surface::side_dark:
        painter.fillRect(box, t.ground);
        painter.setPen(QPen(touch_alpha(t.accent, 0.4), 1.0));
        painter.drawLine(QPointF(0.5, 0), QPointF(0.5, box.bottom()));
        return;
    case touch_surface::banner:
        rounded(t.paper, {}, 14);
        return;
    case touch_surface::banner_alert:
        rounded(t.danger_fill, {}, 14);
        return;
    case touch_surface::tile:
        rounded({}, touch_alpha(t.text, 0.15), 12);
        return;
    case touch_surface::note_accent:
        rounded(touch_alpha(t.accent, 0.2), {}, 10);
        return;
    case touch_surface::locked:
        rounded(touch_alpha(t.paper_ink, 0.07), {}, 10);
        return;
    }
}

touch_divider::touch_divider(const bool paper, QWidget* parent)
    : QWidget(parent)
    , paper_(paper) {
    setFixedHeight(1);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_divider::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto t = touch_tokens_for(*this);
    painter.fillRect(
        rect(),
        paper_ ? touch_alpha(t.paper_ink, 0.12) : touch_alpha(t.text, 0.08)
    );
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
