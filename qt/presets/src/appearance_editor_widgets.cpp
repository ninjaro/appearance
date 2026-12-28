#include "appearance_editor_internal.hpp"
#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include <QBoxLayout>
#include <QFontMetrics>
#include <QLabel>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionButton>
#include <algorithm>

namespace shared_ui::qt {
namespace editor_detail {

    grounds grounds_of(
        const material shown, const material_tokens& t, const QPalette& p
    ) {
        switch (shown) {
        case material::felt: {
            QColor rule = t.accent;
            rule.setAlphaF(0.22f);
            return { t.panel, mix_colors(t.panel, Qt::black, 0.35), t.surface,
                     rule };
        }
        default:
        case material::slate:
        case material::graphite:
            return { t.surface, t.panel, t.panel,
                     mix_colors(t.panel, t.line, 0.5) };
        case material::system:
            break;
        }
        return { p.color(QPalette::Window), p.color(QPalette::Window),
                 p.color(QPalette::Base), p.color(QPalette::Mid) };
    }

    void ink(QWidget* widget, const QColor& color) {
        QPalette palette = widget->palette();
        palette.setColor(QPalette::WindowText, color);
        palette.setColor(QPalette::Text, color);
        widget->setPalette(palette);
    }

    QFont
    sized(QFont font, const int pixels, const int weight, const bool native) {
        // 13 is the existing body role. Native roles scale with the host font,
        // rather than freezing the system's size preference at 13 pixels.
        if (native && font.pointSizeF() > 0)
            font.setPointSizeF(font.pointSizeF() * pixels / 13.0);
        else if (native && font.pixelSize() > 0)
            font.setPixelSize(qRound(font.pixelSize() * pixels / 13.0));
        else
            font.setPixelSize(pixels);
        if (weight > 0)
            font.setWeight(static_cast<QFont::Weight>(weight));
        return font;
    }

    int leading_flags(const Qt::LayoutDirection direction, const int extra) {
        return static_cast<int>(
                   QStyle::visualAlignment(direction, Qt::AlignLeft).toInt()
               )
            | extra;
    }

    option_card::option_card(const shape form, QWidget* parent)
        : QRadioButton(parent)
        , shape_(form) {
        // Preset cards keep their full text; list cards fill the column.
        setSizePolicy(
            form == shape::plain_card ? QSizePolicy::Minimum
                                      : QSizePolicy::Expanding,
            QSizePolicy::Fixed
        );
    }

    void option_card::set_content(
        const QString& title, const QString& note, const QString& badge,
        const bool badge_strong, const QString& trailing,
        const bool trailing_live
    ) {
        setText(title);
        note_ = note;
        badge_ = badge;
        badge_strong_ = badge_strong;
        trailing_ = trailing;
        trailing_live_ = trailing_live;
        QStringList spoken { title };
        for (const QString& part : { note, badge, trailing })
            if (!part.isEmpty())
                spoken.append(part);
        setAccessibleName(spoken.join(QStringLiteral(", ")));
        setMinimumWidth(
            shape_ == shape::plain_card && !touch_ ? sizeHint().width() : 0
        );
        updateGeometry();
        update();
    }

    void option_card::set_look(
        const material_tokens& tokens, const material shown, const bool touch,
        const QColor& ground
    ) {
        tokens_ = tokens;
        shown_ = shown;
        touch_ = touch;
        ground_ = ground;
        setMinimumWidth(
            shape_ == shape::plain_card && !touch_ ? sizeHint().width() : 0
        );
        updateGeometry();
        update();
    }

    [[nodiscard]] QSize option_card::sizeHint() const {
        const QMargins p = padding();
        const QFontMetrics title(title_font());
        const QFontMetrics note(note_font());
        int w = std::max(
            title.horizontalAdvance(text())
                + (badge_.isEmpty() ? 0 : note.horizontalAdvance(badge_) + 24),
            note.horizontalAdvance(note_)
                + (trailing_.isEmpty() ? 0
                                       : note.horizontalAdvance(trailing_) + 16)
        );
        // Integer advances round fractional text widths down; the slack keeps
        // eliding from cutting text sized exactly to the hint.
        w += p.left() + p.right() + dot_space() + 4;
        int h = p.top() + p.bottom() + title.height();
        if (!note_.isEmpty() || !trailing_.isEmpty())
            h += 2 + note.height();
        const int least
            = shape_ == shape::row ? (touch_ ? 64 : 0) : (touch_ ? 56 : 44);
        return { std::min(w, 420), std::max(h, least) };
    }

    [[nodiscard]] QSize option_card::minimumSizeHint() const {
        return shape_ == shape::plain_card && !touch_
            ? sizeHint()
            : QSize(120, sizeHint().height());
    }

    [[nodiscard]] bool option_card::hitButton(const QPoint& pos) const {
        return rect().contains(pos);
    }

    void option_card::paintEvent(QPaintEvent*) {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setLayoutDirection(layoutDirection());
        const bool native = shown_ == material::system;
        const bool on = isChecked();
        const bool enabled = isEnabled();
        const auto dim = [&](const QColor& c) {
            return enabled ? c : mix_colors(c, ground_, 0.5);
        };
        QColor text
            = native ? palette().color(QPalette::WindowText) : tokens_.text;
        QColor muted = native
            ? mix_colors(text, palette().color(QPalette::Window), 0.35)
            : tokens_.muted;
        const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal r = shown_ == material::felt ? (touch_ ? 12 : 6) : 3;

        if (native && shape_ == shape::row && on) {
            p.setPen(Qt::NoPen);
            p.setBrush(palette().color(QPalette::Highlight));
            p.drawRoundedRect(box, 3, 3);
            text = muted = palette().color(QPalette::HighlightedText);
        } else if (!native) {
            QColor edge = on ? tokens_.accent : flatten(tokens_.line, ground_);
            if (!on && shape_ == shape::row)
                edge = Qt::transparent;
            if (!on && shape_ != shape::row) {
                edge = tokens_.text;
                edge.setAlphaF(0.25f);
            }
            p.setPen(QPen(dim(edge), on && touch_ ? 2 : 1));
            p.setBrush(
                on ? mix_colors(ground_, tokens_.accent, 0.1)
                   : QColor(Qt::transparent)
            );
            p.drawRoundedRect(box, r, r);
        }

        const QMargins pad = padding();
        int x = pad.left();
        if (shape_ == shape::card) {
            const int d = touch_ ? 18 : 12;
            const QRect dot(x, pad.top() + 3, d, d);
            const QRect visual
                = QStyle::visualRect(layoutDirection(), rect(), dot);
            if (native) {
                QStyleOptionButton option;
                option.initFrom(this);
                option.rect = visual.adjusted(-2, -2, 2, 2);
                option.state |= on ? QStyle::State_On : QStyle::State_Off;
                style()->drawPrimitive(
                    QStyle::PE_IndicatorRadioButton, &option, &p, this
                );
            } else {
                p.setBrush(Qt::NoBrush);
                if (on) {
                    p.setPen(QPen(dim(tokens_.accent), d / 3.0));
                    p.drawEllipse(QRectF(visual).adjusted(
                        d / 6.0, d / 6.0, -d / 6.0, -d / 6.0
                    ));
                } else {
                    p.setPen(QPen(dim(muted), 1.5));
                    p.drawEllipse(QRectF(visual).adjusted(1, 1, -1, -1));
                }
            }
            x += d + 10;
        }
        const int right = width() - pad.right();
        const QFontMetrics tm(title_font());
        const QFontMetrics nm(note_font());
        int badge_w = 0;
        if (!badge_.isEmpty()) {
            QFont bf = badge_font();
            const QFontMetrics bm(bf);
            badge_w = bm.horizontalAdvance(badge_) + 12;
            const QRect logical(
                right - badge_w, pad.top() + 1, badge_w, bm.height() + 2
            );
            const QRect b
                = QStyle::visualRect(layoutDirection(), rect(), logical);
            const QColor strong = native ? palette().color(QPalette::Highlight)
                                         : tokens_.accent;
            p.setPen(badge_strong_ ? Qt::NoPen : QPen(dim(muted), 1));
            p.setBrush(badge_strong_ ? dim(strong) : QColor(Qt::transparent));
            p.drawRoundedRect(QRectF(b).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
            p.setFont(bf);
            p.setPen(
                badge_strong_
                    ? (native ? palette().color(QPalette::HighlightedText)
                              : tokens_.on_primary)
                    : dim(muted)
            );
            p.drawText(b, Qt::AlignCenter, badge_);
            badge_w += 8;
        }
        p.setFont(title_font());
        p.setPen(dim(text));
        const QRect title_box(x, pad.top(), right - x - badge_w, tm.height());
        p.drawText(
            QStyle::visualRect(layoutDirection(), rect(), title_box),
            leading_flags(
                layoutDirection(), Qt::AlignVCenter | Qt::TextSingleLine
            ),
            tm.elidedText(
                QRadioButton::text(), Qt::ElideRight, title_box.width()
            )
        );
        const int y = pad.top() + tm.height() + 2;
        int trailing_w = 0;
        p.setFont(note_font());
        if (!trailing_.isEmpty()) {
            trailing_w = nm.horizontalAdvance(trailing_);
            QFont f = note_font();
            f.setItalic(!trailing_live_);
            p.setFont(f);
            const QColor live = native ? text : tokens_.positive;
            p.setPen(dim(trailing_live_ && !(native && on) ? live : muted));
            const QRect logical(right - trailing_w, y, trailing_w, nm.height());
            p.drawText(
                QStyle::visualRect(layoutDirection(), rect(), logical),
                Qt::AlignVCenter | Qt::TextSingleLine, trailing_
            );
            p.setFont(note_font());
            trailing_w += 12;
        }
        if (!note_.isEmpty()) {
            p.setPen(dim(
                shape_ == shape::row && !native ? mix_colors(muted, text, 0.4)
                                                : muted
            ));
            const QRect note_box(x, y, right - x - trailing_w, nm.height());
            p.drawText(
                QStyle::visualRect(layoutDirection(), rect(), note_box),
                leading_flags(
                    layoutDirection(), Qt::AlignVCenter | Qt::TextSingleLine
                ),
                nm.elidedText(note_, Qt::ElideRight, note_box.width())
            );
        }
        if (hasFocus()) {
            if (native) {
                QStyleOptionFocusRect option;
                option.initFrom(this);
                style()->drawPrimitive(
                    QStyle::PE_FrameFocusRect, &option, &p, this
                );
            } else {
                p.setPen(QPen(tokens_.focus, 2));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), r, r);
            }
        }
    }

    [[nodiscard]] QMargins option_card::padding() const {
        if (shape_ == shape::row)
            return touch_ ? QMargins(14, 12, 14, 12) : QMargins(11, 9, 11, 9);
        return touch_ ? QMargins(14, 12, 14, 12) : QMargins(12, 9, 12, 9);
    }

    [[nodiscard]] int option_card::dot_space() const {
        return shape_ == shape::card ? (touch_ ? 28 : 22) : 0;
    }

    [[nodiscard]] QFont option_card::base_font() const {
        return shown_ == material::system ? font() : QFont(tokens_.font_family);
    }

    [[nodiscard]] QFont option_card::title_font() const {
        return sized(
            base_font(), touch_ ? 16 : 13, QFont::DemiBold,
            shown_ == material::system
        );
    }

    [[nodiscard]] QFont option_card::note_font() const {
        return sized(
            base_font(), touch_ ? 13 : 12, -1, shown_ == material::system
        );
    }

    [[nodiscard]] QFont option_card::badge_font() const {
        QFont f = shown_ == material::system
            ? sized(font(), 10, QFont::DemiBold, true)
            : sized(QFont(tokens_.mono_family), 10);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        return f;
    }

    command_button::command_button(
        const QString& text, const button_kind kind, QWidget* parent
    )
        : QPushButton(text, parent)
        , kind_(kind) {
        setAutoDefault(false);
    }

    void command_button::set_look(
        const material_tokens& tokens, const material shown, const bool touch,
        const QColor& ground
    ) {
        tokens_ = tokens;
        shown_ = shown;
        touch_ = touch;
        ground_ = ground;
        setDefault(kind_ == button_kind::primary && shown == material::system);
        setMinimumHeight(touch ? 48 : 0);
        updateGeometry();
        update();
    }

    [[nodiscard]] QSize command_button::sizeHint() const {
        if (shown_ == material::system)
            return QPushButton::sizeHint();
        const QFontMetrics fm(kit_font());
        return { fm.horizontalAdvance(text()) + (touch_ ? 40 : 32),
                 std::max(fm.height() + 16, touch_ ? 48 : 34) };
    }

    void command_button::paintEvent(QPaintEvent* event) {
        if (shown_ == material::system)
            return QPushButton::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool enabled = isEnabled();
        const auto dim = [&](const QColor& c) {
            return enabled ? c : mix_colors(c, ground_, 0.55);
        };
        const qreal r
            = touch_ ? height() / 2.0 : (shown_ == material::felt ? 4 : 3);
        const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QColor fill = Qt::transparent;
        QColor edge;
        QColor ink_color;
        switch (kind_) {
        case button_kind::primary:
            fill = tokens_.primary;
            edge = tokens_.primary;
            ink_color = tokens_.on_primary;
            break;
        case button_kind::secondary:
            edge = tokens_.text;
            edge.setAlphaF(0.4f);
            edge = flatten(edge, ground_);
            ink_color = tokens_.text;
            if (shown_ == material::slate)
                fill = tokens_.control;
            break;
        case button_kind::accent:
            edge = tokens_.accent == tokens_.text ? tokens_.focus
                                                  : tokens_.accent;
            ink_color = edge;
            break;
        }
        if (isDown())
            fill = fill.alpha() ? fill.darker(115)
                                : mix_colors(ground_, tokens_.text, 0.12);
        else if (underMouse() && enabled)
            fill = fill.alpha() ? fill.lighter(108)
                                : mix_colors(ground_, tokens_.text, 0.06);
        p.setPen(QPen(dim(edge), 1));
        p.setBrush(fill.alpha() ? dim(fill) : fill);
        p.drawRoundedRect(box, r, r);
        p.setFont(kit_font());
        p.setPen(dim(ink_color));
        p.drawText(rect(), Qt::AlignCenter | Qt::TextShowMnemonic, text());
        if (hasFocus()) {
            p.setPen(QPen(tokens_.focus, 2));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), r, r);
        }
    }

    [[nodiscard]] QFont command_button::kit_font() const {
        return sized(
            QFont(tokens_.font_family), touch_ ? 16 : 13,
            kind_ == button_kind::primary ? QFont::DemiBold : QFont::Normal
        );
    }

} // namespace editor_detail

using namespace editor_detail;

editor_notice::editor_notice(
    const status_kind kind, const QString& heading, const QString& text,
    const QList<command>& commands, QWidget* parent
)
    : QWidget(parent)
    , kind_(kind) {
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(36, 10, 12, 10);
    row->setSpacing(10);
    auto* column = new QVBoxLayout;
    column->setSpacing(2);
    if (!heading.isEmpty()) {
        heading_ = new QLabel(heading, this);
        column->addWidget(heading_);
    }
    text_ = new QLabel(text, this);
    text_->setWordWrap(true);
    column->addWidget(text_);
    row->addLayout(column, 1);
    for (const command& c : commands) {
        auto* button = new command_button(
            c.label, c.primary ? button_kind::primary : button_kind::secondary,
            this
        );
        QObject::connect(button, &QPushButton::clicked, this, c.run);
        buttons_.append(button);
        row->addWidget(button, 0, Qt::AlignVCenter);
    }
    setAccessibleName(heading.isEmpty() ? text : heading + u". " + text);
}

[[nodiscard]] QString editor_notice::text() const { return accessibleName(); }

void editor_notice::set_look(
    const material_tokens& tokens, const material shown, const bool touch
) {
    tokens_ = tokens;
    shown_ = shown;
    colors_ = status_colors_for(kind_, tokens);
    const QFont base
        = shown == material::system ? font() : QFont(tokens.font_family);
    if (heading_) {
        heading_->setFont(
            sized(base, 13, QFont::DemiBold, shown == material::system)
        );
        ink(heading_, colors_.ink);
    }
    text_->setFont(sized(base, 13, -1, shown == material::system));
    ink(text_,
        shown == material::system ? palette().color(QPalette::WindowText)
                                  : tokens.text);
    if (kind_ != status_kind::neutral && kind_ != status_kind::progress)
        ink(text_, colors_.ink);
    for (command_button* button : buttons_)
        button->set_look(tokens, shown, touch, colors_.fill);
    update();
}

void editor_notice::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(
        QPen(colors_.edge, 1, colors_.dashed ? Qt::DashLine : Qt::SolidLine)
    );
    p.setBrush(colors_.fill);
    const qreal r = shown_ == material::felt ? 6 : 3;
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
    const glyph shape = kind_ == status_kind::negative ? glyph::info
        : kind_ == status_kind::warning                ? glyph::warning
        : kind_ == status_kind::positive               ? glyph::check
                                                       : glyph::info;
    const QRect icon(12, 12, 16, 16);
    paint_glyph(
        p, shape, QStyle::visualRect(layoutDirection(), rect(), icon),
        colors_.ink
    );
}

} // namespace shared_ui::qt
