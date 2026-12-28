#include "shared_ui/qt/touch_inputs.hpp"

#include "shared_ui/qt/localization.hpp"
#include "shared_ui/qt/touch_buttons.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QAccessible>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <utility>

namespace shared_ui::qt {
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
    case touch_choice_style::segmented:
        return 42;
    }
    return 42;
}

QFont touch_choice::option_font(const touch_tokens& tokens, bool on) const {
    switch (style_) {
    case touch_choice_style::steps:
        return touch_font(
            tokens, 12, on ? QFont::DemiBold : QFont::Normal, touch_face::mono
        );
    case touch_choice_style::filters:
        return touch_font(tokens, 13, QFont::Medium);
    case touch_choice_style::segmented:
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
    default:
        return std::max(72.0, text + 24);
    }
}

QList<QRectF> touch_choice::segments() const {
    QList<QRectF> result;
    const int count = int(options_.size());
    if (count == 0)
        return result;
    const bool tray = style_ == touch_choice_style::segmented;
    const qreal pad = tray ? 3 : 0;
    const qreal gap = tray ? 3 : 8;
    const qreal h = segment_height();
    if (stretch_) {
        const qreal room = width() - 2 * pad - gap * (count - 1);
        const qreal w = room / count;
        // A short option such as "Auto" can give space to "Hochformat".
        // Hit testing and painting both use these same boundaries.
        if (tray) {
            const QFontMetricsF metrics(
                option_font(touch_tokens_for(*this), true)
            );
            qreal total = 0;
            bool fits = true;
            for (const auto& text : options_) {
                const auto needed
                    = std::max(48.0, metrics.horizontalAdvance(text) + 6);
                fits = fits && needed <= w;
                total += needed;
                result.append(QRectF(0, pad, needed, h));
            }
            if (!fits && total <= room) {
                qreal x = pad;
                for (auto& box : result) {
                    box.moveLeft(x);
                    box.setWidth(box.width() + (room - total) / count);
                    x = box.right() + gap;
                }
                return result;
            }
            result.clear();
        }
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

QSize touch_choice::minimumSizeHint() const {
    if (!stretch_ || style_ != touch_choice_style::segmented
        || options_.isEmpty())
        return sizeHint();
    const int count = static_cast<int>(options_.size());
    return { 6 + 48 * count + 3 * (count - 1), segment_height() + 6 };
}

QSize touch_choice::sizeHint() const {
    const bool tray = style_ == touch_choice_style::segmented;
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
    if (style_ == touch_choice_style::segmented) {
        QRectF tray = boxes.front().united(boxes.back()).adjusted(-3, -3, 3, 3);
        painter.setPen(QPen(t.line, 1.0));
        painter.setBrush(t.ground);
        painter.drawRoundedRect(tray.adjusted(0.5, 0.5, -0.5, -0.5), 11, 11);
    }
    for (int i = 0; i < boxes.size(); ++i) {
        const bool on = i == current_;
        const QRectF box = boxes.at(i);
        QColor fill;
        QColor edge;
        QColor ink;
        qreal radius = 8;
        switch (style_) {
        case touch_choice_style::segmented:
            fill = on ? t.raised : QColor();
            ink = on ? t.text : t.muted;
            break;
        case touch_choice_style::steps:
            fill = on ? t.accent : touch_alpha(t.text, 0.08);
            ink = on ? t.on_accent : t.muted;
            break;
        case touch_choice_style::filters:
            fill = on ? touch_alpha(t.accent, 0.14) : QColor();
            edge = on ? t.accent : t.line;
            ink = on ? t.accent : t.text;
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
        const auto text = stretch_ && style_ == touch_choice_style::segmented
            ? QFontMetricsF(painter.font())
                  .elidedText(options_.at(i), Qt::ElideRight, box.width() - 4)
            : options_.at(i);
        painter.drawText(box, Qt::AlignCenter, text);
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

void touch_switch::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const bool on = isChecked();
    if (!isEnabled() && !on)
        painter.setOpacity(0.45);
    const QRectF track((width() - 52) / 2.0, (height() - 32) / 2.0, 52, 32);
    const QColor fill = on ? t.accent : t.raised;
    const QColor knob = on ? t.on_accent : t.muted;
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(track, 16, 16);
    painter.setBrush(knob);
    const qreal x = on ? track.right() - 28 : track.left() + 4;
    painter.drawEllipse(QRectF(x, track.top() + 4, 24, 24));
    if (touch_keyboard_focus(*this)) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(t.text, 1.5));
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
    return format_
        ? format_(value_)
        : shared_ui::qt::localization::locale().toString(value_, 'f', 0);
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
    painter.setFont(touch_font(t, 18, QFont::Medium, touch_face::mono));
    painter.setPen(t.text);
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
} // namespace shared_ui::qt
