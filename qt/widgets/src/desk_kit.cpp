#include "shared_ui/qt/desk_kit.hpp"
#include <shared_ui/qt/localization.hpp>

#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QEnterEvent>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace shared_ui::qt {
namespace {
    desk_tokens make_desk_tokens(const touch_tokens& base) {
        desk_tokens t;
        static_cast<touch_tokens&>(t) = base;
        t.hairline = mix_colors(t.surface, t.line, 0.5);
        t.recess = mix_colors(t.ground, t.surface, 0.4);
        t.hover = mix_colors(t.surface, t.raised, 0.4);
        t.segment_on = mix_colors(t.raised, t.line, 0.65);
        t.accent_hover = mix_colors(t.accent, QColor(255, 255, 255), 0.18);
        t.accent_disabled = mix_colors(t.ground, t.accent, 0.22);
        t.on_accent_disabled = mix_colors(t.ground, t.accent, 0.5);
        t.faint = mix_colors(t.raised, t.label, 0.3);
        t.positive_soft = mix_colors(t.surface, t.positive, 0.12);
        t.positive_text = mix_colors(t.positive, QColor(255, 255, 255), 0.35);
        return t;
    }

    QRectF inner(const QWidget& widget) { return QRectF(widget.rect()); }
} // namespace

desk_tokens desk_tokens_for(
    const material value, const QPalette& palette,
    const material_context& context
) {
    return make_desk_tokens(touch_tokens_for(value, palette, context));
}

desk_tokens desk_tokens_for(const QWidget& widget) {
    return make_desk_tokens(touch_tokens_for(widget));
}

QFont desk_font(
    const desk_tokens& tokens, const qreal pixels, const int weight,
    const touch_face face, const qreal tracking
) {
    QFont font(
        face == touch_face::mono          ? tokens.mono
            : face == touch_face::display ? tokens.display
                                          : tokens.sans
    );
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(pixels))));
    font.setWeight(static_cast<QFont::Weight>(weight));
    if (tracking != 0.0)
        font.setLetterSpacing(QFont::AbsoluteSpacing, pixels * tracking);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

touch_label* desk_text(
    const QString& text, const qreal pixels, const int weight,
    const touch_face face, const touch_ink ink, QWidget* parent,
    const qreal tracking
) {
    auto* label = new touch_label(text, touch_type::body, ink, parent);
    const auto tokens = parent ? desk_tokens_for(*parent)
                               : desk_tokens_for(material::felt, {});
    label->set_custom_font(desk_font(tokens, pixels, weight, face, tracking));
    return label;
}

touch_label*
desk_eyebrow(const QString& text, QWidget* parent, const qreal pixels) {
    return desk_text(
        text.toUpper(), pixels, QFont::Medium, touch_face::mono,
        touch_ink::label, parent, 0.14
    );
}

void paint_desk_focus(
    QPainter& painter, const desk_tokens& tokens, const QRectF& box,
    const qreal radius
) {
    painter.save();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(touch_alpha(tokens.accent, 0.22), 3.0));
    painter.drawRoundedRect(
        box.adjusted(-1.5, -1.5, 1.5, 1.5), radius + 1.5, radius + 1.5
    );
    painter.setPen(QPen(tokens.accent, 2.0));
    painter.drawRoundedRect(
        box.adjusted(1, 1, -1, -1), std::max(1.0, radius - 1),
        std::max(1.0, radius - 1)
    );
    painter.restore();
}

// desk_button ---------------------------------------------------------------

desk_button::desk_button(
    const QString& text, const desk_button_style style,
    const desk_button_size size, QWidget* parent
)
    : QAbstractButton(parent)
    , style_(style)
    , size_(size) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void desk_button::set_style(const desk_button_style style) {
    style_ = style;
    updateGeometry();
    update();
}

void desk_button::set_size(const desk_button_size size) {
    size_ = size;
    updateGeometry();
    update();
}

void desk_button::set_icon(const touch_icon icon) {
    icon_ = icon;
    updateGeometry();
    update();
}

void desk_button::set_icon_only(const bool icon_only) {
    icon_only_ = icon_only;
    if (icon_only)
        setAccessibleName(text());
    updateGeometry();
    update();
}

void desk_button::set_backdrop(const QColor& fill) {
    backdrop_ = fill;
    update();
}

int desk_button::height_px() const {
    switch (size_) {
    case desk_button_size::large:
        return 48;
    case desk_button_size::medium:
        return 44;
    case desk_button_size::small:
        return 40;
    case desk_button_size::compact:
        return 36;
    case desk_button_size::mini:
        return 34;
    }
    return 44;
}

int desk_button::padding_px() const {
    if (style_ == desk_button_style::link || style_ == desk_button_style::plain)
        return 0;
    const bool primary = style_ == desk_button_style::primary;
    switch (size_) {
    case desk_button_size::large:
        return primary ? 24 : 20;
    case desk_button_size::medium:
        return primary ? 22 : 18;
    case desk_button_size::small:
        return primary ? 18 : 16;
    case desk_button_size::compact:
        return 14;
    case desk_button_size::mini:
        return 14;
    }
    return 20;
}

int desk_button::radius_px() const {
    switch (size_) {
    case desk_button_size::large:
    case desk_button_size::medium:
        return 12;
    case desk_button_size::small:
        return 11;
    case desk_button_size::compact:
        return 10;
    case desk_button_size::mini:
        return 9;
    }
    return 12;
}

QFont desk_button::label_font(const desk_tokens& tokens) const {
    const bool primary = style_ == desk_button_style::primary;
    qreal pixels = 15;
    if (size_ == desk_button_size::small)
        pixels = 14;
    else if (
        size_ == desk_button_size::compact || size_ == desk_button_size::mini
    )
        pixels = 13;
    if (style_ == desk_button_style::link || style_ == desk_button_style::plain)
        pixels = 14;
    return desk_font(
        tokens, pixels, primary ? QFont::DemiBold : QFont::Medium,
        touch_face::sans
    );
}

QSize desk_button::sizeHint() const {
    const auto tokens = desk_tokens_for(*this);
    const bool text_only = style_ == desk_button_style::link
        || style_ == desk_button_style::plain;
    const int h = text_only ? 24 : height_px();
    if (icon_only_)
        return { h, h };
    const QFontMetricsF metrics(label_font(tokens));
    qreal w = metrics.horizontalAdvance(text()) + 2.0 * padding_px();
    if (icon_ != touch_icon::none)
        w += (size_ == desk_button_size::large ? 18 : 16)
            + (style_ == desk_button_style::primary ? 10 : 8);
    return { static_cast<int>(std::ceil(w)), h };
}

QSize desk_button::minimumSizeHint() const { return sizeHint(); }

void desk_button::enterEvent(QEnterEvent* event) {
    hovered_ = true;
    update();
    QAbstractButton::enterEvent(event);
}

void desk_button::leaveEvent(QEvent* event) {
    hovered_ = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void desk_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF box = inner(*this);
    const qreal radius = radius_px();
    const bool on = isEnabled();
    QColor fill = Qt::transparent;
    QColor edge = Qt::transparent;
    QColor ink = t.text;
    switch (style_) {
    case desk_button_style::primary:
        fill = !on                 ? t.accent_disabled
            : hovered_ || isDown() ? t.accent_hover
                                   : t.accent;
        ink = on ? t.on_accent : t.on_accent_disabled;
        break;
    case desk_button_style::outline:
        fill = hovered_ && on ? t.raised : backdrop_;
        edge = t.line;
        ink = on ? t.text : t.faint;
        break;
    case desk_button_style::quiet:
        fill = hovered_ && on ? t.raised : backdrop_;
        ink = on ? (icon_only_ && !hovered_ ? t.muted : t.text) : t.faint;
        break;
    case desk_button_style::link:
        ink = on ? t.accent : t.faint;
        break;
    case desk_button_style::plain:
        ink = !on ? t.faint : hovered_ ? t.text : t.muted;
        break;
    }
    if (fill.alpha() > 0 || edge.alpha() > 0) {
        painter.setPen(edge.alpha() > 0 ? QPen(edge, 1.0) : Qt::NoPen);
        painter.setBrush(fill);
        painter.drawRoundedRect(
            box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
        );
    }
    if (hasFocus() && touch_keyboard_focus(*this))
        paint_desk_focus(painter, t, box, radius);
    const qreal glyph = size_ == desk_button_size::large ? 18 : 16;
    if (icon_only_) {
        paint_touch_icon(
            painter, icon_,
            QRectF(box.center().x() - 10, box.center().y() - 10, 20, 20), ink
        );
        return;
    }
    const QFont font = label_font(t);
    const QFontMetricsF metrics(font);
    const qreal text_w = metrics.horizontalAdvance(text());
    const qreal gap = style_ == desk_button_style::primary ? 10 : 8;
    const qreal content
        = text_w + (icon_ != touch_icon::none ? glyph + gap : 0);
    qreal x = box.center().x() - content / 2.0;
    if (icon_ != touch_icon::none) {
        paint_touch_icon(
            painter, icon_,
            QRectF(x, box.center().y() - glyph / 2.0, glyph, glyph), ink
        );
        x += glyph + gap;
    }
    QFont drawn = font;
    drawn.setUnderline(style_ == desk_button_style::link);
    painter.setFont(drawn);
    painter.setPen(ink);
    painter.drawText(
        QRectF(x, box.top(), text_w + 1, box.height()),
        Qt::AlignVCenter | Qt::AlignLeft, text()
    );
}

// desk_segmented ------------------------------------------------------------

desk_segmented::desk_segmented(const QStringList& options, QWidget* parent)
    : QWidget(parent)
    , options_(options) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleDescription(options.join(QStringLiteral(", ")));
}

void desk_segmented::set_options(const QStringList& options) {
    options_ = options;
    current_ = std::clamp(current_, 0, std::max(0, int(options.size()) - 1));
    updateGeometry();
    update();
}

void desk_segmented::set_option_inks(const QList<touch_ink>& inks) {
    inks_ = inks;
    update();
}

void desk_segmented::set_current(const int index) {
    if (index < 0 || index >= options_.size() || index == current_)
        return;
    current_ = index;
    update();
}

QList<QRectF> desk_segmented::segments() const {
    const auto t = desk_tokens_for(*this);
    const QFontMetricsF metrics(desk_font(t, 14, QFont::Medium));
    QList<QRectF> result;
    qreal x = 4;
    for (const auto& option : options_) {
        const qreal w = metrics.horizontalAdvance(option) + 32;
        result.append(QRectF(x, 4, w, 34));
        x += w;
    }
    return result;
}

QSize desk_segmented::sizeHint() const {
    const auto parts = segments();
    const qreal w = parts.isEmpty() ? 8 : parts.constLast().right() + 4;
    return { static_cast<int>(std::ceil(w)), 42 };
}

void desk_segmented::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(t.hairline, 1.0));
    painter.setBrush(t.ground);
    painter.drawRoundedRect(track, 11, 11);
    if (hasFocus() && touch_keyboard_focus(*this))
        paint_desk_focus(painter, t, QRectF(rect()), 11);
    const auto parts = segments();
    for (int i = 0; i < parts.size(); ++i) {
        const bool chosen = i == current_;
        if (chosen) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(t.segment_on);
            painter.drawRoundedRect(parts.at(i), 8, 8);
        }
        QColor ink = chosen ? t.text : t.muted;
        if (i < inks_.size())
            ink = touch_ink_color(t, inks_.at(i));
        if (!isEnabled())
            ink = touch_alpha(ink, 0.45);
        painter.setPen(ink);
        painter.setFont(desk_font(t, 14, QFont::Medium));
        painter.drawText(parts.at(i), Qt::AlignCenter, options_.at(i));
    }
}

void desk_segmented::mouseReleaseEvent(QMouseEvent* event) {
    if (!isEnabled())
        return;
    const auto parts = segments();
    for (int i = 0; i < parts.size(); ++i)
        if (parts.at(i).contains(event->position()) && i != current_) {
            current_ = i;
            update();
            emit current_changed(i);
            return;
        }
}

void desk_segmented::keyPressEvent(QKeyEvent* event) {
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

// desk_switch ---------------------------------------------------------------

desk_switch::desk_switch(QWidget* parent)
    : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void desk_switch::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF track(0, 0, 44, 26);
    if (!isEnabled())
        painter.setOpacity(0.5);
    painter.setPen(Qt::NoPen);
    painter.setBrush(isChecked() ? t.accent : t.line);
    painter.drawRoundedRect(track, 13, 13);
    painter.setBrush(isChecked() ? t.on_accent : t.label);
    painter.drawEllipse(QRectF(isChecked() ? 21 : 3, 3, 20, 20));
    painter.setOpacity(1.0);
    if (hasFocus() && touch_keyboard_focus(*this))
        paint_desk_focus(painter, t, track, 13);
}

// desk_stepper --------------------------------------------------------------

class desk_stepper::step_button final : public QAbstractButton {
public:
    step_button(const QString& glyph, QWidget* parent)
        : QAbstractButton(parent) {
        setText(glyph);
        setFixedSize(34, 34);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setAutoRepeat(true);
    }

protected:
    void enterEvent(QEnterEvent* event) override {
        hovered = true;
        update();
        QAbstractButton::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override {
        hovered = false;
        update();
        QAbstractButton::leaveEvent(event);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const auto t = desk_tokens_for(*this);
        if (hovered && isEnabled()) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(t.raised);
            painter.drawRoundedRect(QRectF(rect()), 8, 8);
        }
        painter.setPen(isEnabled() ? t.text : t.faint);
        painter.setFont(desk_font(t, 18, QFont::Medium, touch_face::mono));
        painter.drawText(QRectF(rect()), Qt::AlignCenter, text());
    }

private:
    bool hovered = false;
};

desk_stepper::desk_stepper(QWidget* parent)
    : QWidget(parent)
    , less_(new step_button(QString(QChar(0x2212)), this))
    , more_(new step_button(QStringLiteral("+"), this)) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(less_, &QAbstractButton::clicked, this, [this] { step_by(-1); });
    connect(more_, &QAbstractButton::clicked, this, [this] { step_by(1); });
    refresh();
}

void desk_stepper::set_range(const double minimum, const double maximum) {
    minimum_ = minimum;
    maximum_ = std::max(minimum, maximum);
    value_ = std::clamp(value_, minimum_, maximum_);
    refresh();
}

void desk_stepper::set_step(const double step) { step_ = step; }

void desk_stepper::set_value(const double value) {
    value_ = std::clamp(value, minimum_, maximum_);
    refresh();
}

void desk_stepper::set_formatter(std::function<QString(double)> format) {
    format_ = std::move(format);
    refresh();
}

void desk_stepper::set_value_width(const int width) {
    value_width_ = width;
    updateGeometry();
    refresh();
}

void desk_stepper::set_accessible_names(
    const QString& less, const QString& more
) {
    less_->setAccessibleName(less);
    more_->setAccessibleName(more);
}

QSize desk_stepper::sizeHint() const {
    return { 4 + 34 + 4 + value_width_ + 4 + 34 + 4, 42 };
}

void desk_stepper::step_by(const int steps) {
    const double next = std::clamp(value_ + step_ * steps, minimum_, maximum_);
    if (next == value_)
        return;
    value_ = next;
    refresh();
    emit value_changed(value_);
}

void desk_stepper::refresh() {
    less_->move(4, 4);
    more_->move(4 + 34 + 4 + value_width_ + 4, 4);
    less_->setEnabled(isEnabled() && value_ > minimum_);
    more_->setEnabled(isEnabled() && value_ < maximum_);
    setAccessibleName(
        format_ ? format_(value_)
                : shared_ui::qt::localization::locale().toString(value_, 'f', 0)
    );
    update();
}

void desk_stepper::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        refresh();
}

void desk_stepper::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Down
        || event->key() == Qt::Key_Minus)
        step_by(-1);
    else if (
        event->key() == Qt::Key_Right || event->key() == Qt::Key_Up
        || event->key() == Qt::Key_Plus
    )
        step_by(1);
    else
        QWidget::keyPressEvent(event);
}

void desk_stepper::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(t.hairline, 1.0));
    painter.setBrush(t.ground);
    painter.drawRoundedRect(track, 11, 11);
    if (hasFocus() && touch_keyboard_focus(*this))
        paint_desk_focus(painter, t, QRectF(rect()), 11);
    painter.setPen(isEnabled() ? t.text : t.faint);
    painter.setFont(desk_font(t, 15, QFont::DemiBold, touch_face::mono));
    painter.drawText(
        QRectF(4 + 34 + 4, 0, value_width_, height()), Qt::AlignCenter,
        format_ ? format_(value_)
                : shared_ui::qt::localization::locale().toString(value_, 'f', 0)
    );
}

// desk_panel ----------------------------------------------------------------

desk_panel::desk_panel(QWidget* parent)
    : QFrame(parent) { }

void desk_panel::set_fill(const QColor& fill) {
    fill_ = fill;
    update();
}

void desk_panel::set_edge(const QColor& edge) {
    edge_ = edge;
    update();
}

void desk_panel::set_radius(const int radius) {
    radius_ = radius;
    update();
}

void desk_panel::set_recessed(const bool recessed) {
    recessed_ = recessed;
    update();
}

void desk_panel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QColor fill = fill_.isValid() ? fill_
        : recessed_                     ? t.recess
                                        : t.surface;
    const QColor edge = edge_.isValid() ? edge_ : t.hairline;
    painter.setPen(edge.alpha() > 0 ? QPen(edge, 1.0) : Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(
        QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius_, radius_
    );
}

// desk_row ------------------------------------------------------------------

desk_row::desk_row(
    const QString& title, const QString& hint, QWidget* control, QWidget* parent
)
    : QWidget(parent)
    , title_(desk_text(
          title, 15, QFont::Medium, touch_face::sans, touch_ink::text, this
      ))
    , hint_(desk_text(
          hint, 13, QFont::Normal, touch_face::sans, touch_ink::label, this
      ))
    , row_(new QHBoxLayout(this)) {
    row_->setContentsMargins(20, 16, 20, 16);
    row_->setSpacing(16);
    auto* text = new QVBoxLayout;
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(4);
    title_->setWordWrap(true);
    hint_->setWordWrap(true);
    title_->setMinimumWidth(1);
    hint_->setMinimumWidth(1);
    hint_->setVisible(!hint.isEmpty());
    text->addWidget(title_);
    text->addWidget(hint_);
    row_->addLayout(text, 1);
    if (control) {
        control->setParent(this);
        row_->addWidget(control, 0, Qt::AlignVCenter);
        if (control->accessibleName().isEmpty())
            control->setAccessibleName(title);
    }
}

void desk_row::set_hint(const QString& hint, const touch_ink ink) {
    hint_->setText(hint);
    hint_->set_type(touch_type::body, ink);
    hint_->setVisible(!hint.isEmpty());
}

void desk_row::set_separator(const bool separator) {
    separator_ = separator;
    update();
}

void desk_row::set_dimmed(const bool dimmed) {
    title_->set_dimmed(dimmed);
    hint_->set_dimmed(dimmed);
}

void desk_row::set_padding(const int vertical, const int horizontal) {
    row_->setContentsMargins(horizontal, vertical, horizontal, vertical);
}

void desk_row::paintEvent(QPaintEvent*) {
    if (!separator_)
        return;
    QPainter painter(this);
    painter.fillRect(QRectF(0, 0, width(), 1), desk_tokens_for(*this).hairline);
}

// desk_list -----------------------------------------------------------------

desk_list::desk_list(QWidget* parent)
    : desk_panel(parent)
    , rows_(new QVBoxLayout(this)) {
    rows_->setContentsMargins(0, 0, 0, 0);
    rows_->setSpacing(0);
}

desk_row* desk_list::add_row(
    const QString& title, const QString& hint, QWidget* control
) {
    auto* row = new desk_row(title, hint, control, this);
    add_widget(row);
    return row;
}

void desk_list::add_widget(QWidget* widget) {
    widget->setParent(this);
    const bool first = rows_->count() == 0;
    if (auto* row = qobject_cast<desk_row*>(widget))
        row->set_separator(!first);
    else if (auto* button = qobject_cast<desk_row_button*>(widget))
        button->set_separator(!first);
    rows_->addWidget(widget);
}

// desk_row_button -----------------------------------------------------------

desk_row_button::desk_row_button(QWidget* parent)
    : QAbstractButton(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
}

void desk_row_button::set_separator(const bool separator) {
    separator_ = separator;
    update();
}

void desk_row_button::set_radius(const int radius) {
    radius_ = radius;
    update();
}

void desk_row_button::set_card(const bool card) {
    card_ = card;
    update();
}

void desk_row_button::adopt_children() {
    for (auto* child : findChildren<QWidget*>()) {
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
        // Children of a button would otherwise draw text in ButtonText.
        child->setForegroundRole(QPalette::WindowText);
    }
}

void desk_row_button::enterEvent(QEnterEvent* event) {
    hovered_ = true;
    update();
    QAbstractButton::enterEvent(event);
}

void desk_row_button::leaveEvent(QEvent* event) {
    hovered_ = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void desk_row_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    if (card_) {
        painter.setPen(QPen(t.hairline, 1.0));
        painter.setBrush(hovered_ && isEnabled() ? t.hover : t.surface);
        painter.drawRoundedRect(box, radius_, radius_);
    } else {
        if (hovered_ && isEnabled())
            painter.fillRect(rect(), t.hover);
        if (separator_)
            painter.fillRect(QRectF(0, 0, width(), 1), t.hairline);
    }
    if (hasFocus() && touch_keyboard_focus(*this))
        paint_desk_focus(painter, t, box, card_ ? radius_ : 4);
}

// desk_radio_row ------------------------------------------------------------

desk_radio_row::desk_radio_row(
    const QString& title, const QString& hint, const QString& code,
    QWidget* parent
)
    : desk_row_button(parent) {
    setCheckable(true);
    setAutoExclusive(true);
    setAccessibleName(title);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(20 + 20 + 14, 14, 20, 14);
    row->setSpacing(14);
    auto* text = new QVBoxLayout;
    text->setSpacing(4);
    auto* name = desk_text(
        title, 15, QFont::Medium, touch_face::sans, touch_ink::text, this
    );
    text->addWidget(name);
    if (!hint.isEmpty()) {
        auto* note = desk_text(
            hint, 13, QFont::Normal, touch_face::sans, touch_ink::label, this
        );
        note->setWordWrap(true);
        note->setMinimumWidth(1);
        text->addWidget(note);
    }
    row->addLayout(text, 1);
    if (!code.isEmpty())
        row->addWidget(desk_text(
            code, 12, QFont::Medium, touch_face::mono, touch_ink::label, this
        ));
    adopt_children();
}

void desk_radio_row::paintEvent(QPaintEvent* event) {
    desk_row_button::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF ring(20, height() / 2.0 - 10, 20, 20);
    painter.setBrush(Qt::NoBrush);
    if (isChecked()) {
        painter.setPen(QPen(t.accent, 6.0));
        painter.drawEllipse(ring.adjusted(3, 3, -3, -3));
    } else {
        painter.setPen(QPen(t.faint, 2.0));
        painter.drawEllipse(ring.adjusted(1, 1, -1, -1));
    }
}

// desk_tag ------------------------------------------------------------------

desk_tag::desk_tag(
    const QString& text, const desk_tag_style style, QWidget* parent
)
    : QWidget(parent)
    , text_(text)
    , style_(style) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleName(text);
}

void desk_tag::set_text(const QString& text) {
    text_ = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

void desk_tag::set_style(const desk_tag_style style) {
    style_ = style;
    updateGeometry();
    update();
}

void desk_tag::set_height(const int height) {
    height_ = height;
    updateGeometry();
    update();
}

QFont desk_tag::tag_font(const desk_tokens& tokens) const {
    switch (style_) {
    case desk_tag_style::chip:
    case desk_tag_style::chip_outline:
        return desk_font(tokens, 13, QFont::Medium, touch_face::mono);
    case desk_tag_style::outline:
        return desk_font(tokens, 11, QFont::Medium, touch_face::mono, 0.08);
    case desk_tag_style::count:
        return desk_font(tokens, 12, QFont::Medium, touch_face::mono);
    case desk_tag_style::accent:
        return desk_font(tokens, 12, QFont::DemiBold, touch_face::mono);
    case desk_tag_style::positive:
    case desk_tag_style::neutral:
        return desk_font(tokens, 11, QFont::DemiBold, touch_face::mono, 0.08);
    }
    return desk_font(tokens, 12, QFont::Medium, touch_face::mono);
}

QSize desk_tag::sizeHint() const {
    const auto t = desk_tokens_for(*this);
    const QFontMetricsF metrics(tag_font(t));
    const bool chip = style_ == desk_tag_style::chip
        || style_ == desk_tag_style::chip_outline;
    const int h = height_ > 0 ? height_ : chip ? 28 : 24;
    const qreal pad = chip ? 12 : 9;
    return {
        static_cast<int>(std::ceil(metrics.horizontalAdvance(text_) + 2 * pad)),
        h
    };
}

void desk_tag::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = desk_tokens_for(*this);
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QColor fill = Qt::transparent;
    QColor edge = Qt::transparent;
    QColor ink = t.muted;
    qreal radius = 7;
    switch (style_) {
    case desk_tag_style::chip:
        fill = t.raised;
        radius = box.height() / 2;
        break;
    case desk_tag_style::chip_outline:
        edge = t.line;
        radius = box.height() / 2;
        break;
    case desk_tag_style::outline:
        edge = mix_colors(t.line, t.positive, 0.12);
        break;
    case desk_tag_style::accent:
        fill = t.accent;
        ink = t.on_accent;
        break;
    case desk_tag_style::positive:
        fill = t.positive_soft;
        ink = t.positive_text;
        break;
    case desk_tag_style::neutral:
        fill = mix_colors(t.raised, t.line, 0.4);
        ink = t.muted;
        break;
    case desk_tag_style::count:
        fill = mix_colors(t.surface, t.positive, 0.16);
        ink = t.positive_text;
        break;
    }
    painter.setPen(edge.alpha() > 0 ? QPen(edge, 1.0) : Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(box, radius, radius);
    painter.setPen(ink);
    painter.setFont(tag_font(t));
    painter.drawText(QRectF(rect()), Qt::AlignCenter, text_);
}
} // namespace shared_ui::qt
