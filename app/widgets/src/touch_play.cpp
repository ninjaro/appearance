#include "shared_ui/qt/touch_play.hpp"

#include <QFontMetricsF>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace shared_ui::qt {
touch_hud::touch_hud(QWidget* parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(56);
    setAccessibleName(tr("Session status"));
}

void touch_hud::set_fields(const QList<touch_hud_field>& fields) {
    if (fields == fields_)
        return;
    fields_ = fields;
    refresh_accessibility();
    update();
}

void touch_hud::set_clock(const touch_hud_clock& clock) {
    if (clock == clock_)
        return;
    clock_ = clock;
    refresh_accessibility();
    update();
}

void touch_hud::set_title(const QString& title) {
    title_ = title;
    update();
}

void touch_hud::set_compact(const bool compact) {
    compact_ = compact;
    setFixedHeight(compact ? 44 : 56);
    update();
}

void touch_hud::set_marks(const QString& filled, const QString& hollow) {
    filled_ = filled;
    hollow_ = hollow;
    update();
}

void touch_hud::set_top_edge(const bool top) {
    top_edge_ = top;
    update();
}

QSize touch_hud::sizeHint() const { return { 390, compact_ ? 44 : 56 }; }

void touch_hud::refresh_accessibility() {
    QStringList parts;
    for (const auto& field : fields_)
        parts.append(
            field.accessible.isEmpty()
                ? field.caption + QStringLiteral(" ") + field.value
                : field.accessible
        );
    if (!clock_.value.isEmpty())
        parts.append(
            clock_.accessible.isEmpty()
                ? clock_.caption + QStringLiteral(" ") + clock_.value
                : clock_.accessible
        );
    setAccessibleDescription(parts.join(QStringLiteral(", ")));
}

void touch_hud::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    painter.fillRect(rect(), t.ground);
    painter.setPen(QPen(touch_alpha(t.accent, 0.25), 1.0));
    const qreal edge = top_edge_ ? 0.5 : height() - 0.5;
    painter.drawLine(QPointF(0, edge), QPointF(width(), edge));

    const QFont caption = touch_font(t, 9, QFont::Medium, true, 0.16);
    const QFont value = touch_font(t, compact_ ? 14 : 16, QFont::Medium, true);
    const QFontMetricsF caption_metrics(caption);
    const QFontMetricsF value_metrics(value);
    const qreal gap = compact_ ? 20 : 16;
    // Clock first: it is pinned to the end and the readouts must not run
    // under it.
    qreal right = width() - 16.0;
    if (!clock_.value.isEmpty()) {
        if (clock_.mode == touch_clock_mode::plain) {
            const qreal w = std::max(
                value_metrics.horizontalAdvance(clock_.value),
                caption_metrics.horizontalAdvance(clock_.caption)
            );
            const qreal block
                = caption_metrics.height() + 2 + value_metrics.height();
            const qreal top = (height() - block) / 2.0;
            painter.setFont(caption);
            painter.setPen(t.muted);
            painter.drawText(
                QRectF(right - w, top, w, caption_metrics.height()),
                Qt::AlignRight | Qt::AlignVCenter, clock_.caption
            );
            painter.setFont(value);
            painter.setPen(t.text);
            painter.drawText(
                QRectF(
                    right - w, top + caption_metrics.height() + 2, w,
                    value_metrics.height()
                ),
                Qt::AlignRight | Qt::AlignVCenter, clock_.value
            );
            right -= w + gap;
        } else {
            const bool held = clock_.mode == touch_clock_mode::held;
            const QFont figure = touch_font(
                t, compact_ ? 17 : (held ? 18 : 20),
                held ? QFont::Normal : QFont::DemiBold, true
            );
            const QFontMetricsF figure_metrics(figure);
            const qreal icon = held ? 14 : 16;
            const bool show_icon = !compact_ || held;
            const qreal w = figure_metrics.horizontalAdvance(clock_.value)
                + (show_icon ? icon + 8 : 0) + 24;
            const qreal h = compact_ ? 32 : 40;
            const QRectF box(right - w, (height() - h) / 2.0, w, h);
            if (held) {
                painter.setPen(QPen(touch_alpha(t.text, 0.4), 1.0, Qt::DashLine)
                );
                painter.setBrush(Qt::NoBrush);
            } else {
                painter.setPen(QPen(touch_alpha(t.accent, 0.55), 1.0));
                painter.setBrush(touch_alpha(t.accent, 0.16));
            }
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), compact_ ? 8 : 10,
                compact_ ? 8 : 10
            );
            qreal x = box.left() + 12;
            const QColor ink = held ? t.text_soft : t.accent;
            if (show_icon) {
                paint_touch_icon(
                    painter, held ? touch_icon::pause : touch_icon::timer,
                    QRectF(x, box.center().y() - icon / 2.0, icon, icon), ink
                );
                x += icon + 8;
            }
            painter.setFont(figure);
            painter.setPen(ink);
            painter.drawText(
                QRectF(x, box.top(), box.right() - x, box.height()),
                Qt::AlignLeft | Qt::AlignVCenter, clock_.value
            );
            right = box.left() - gap;
        }
    }
    if (compact_ && !title_.isEmpty()) {
        const QFont title_font = touch_font(t, 11, QFont::Medium, true, 0.14);
        const qreal w = QFontMetricsF(title_font).horizontalAdvance(title_);
        painter.setFont(title_font);
        painter.setPen(t.text_soft);
        painter.drawText(
            QRectF(right - w, 0, w, height()), Qt::AlignVCenter, title_
        );
        right -= w + gap;
    }
    qreal x = 16;
    for (const auto& field : fields_) {
        QString marks_on = filled_.repeated(field.marks_on);
        QString marks_off = hollow_.repeated(field.marks_off);
        const bool marks = field.marks_on + field.marks_off > 0;
        const qreal marks_width = marks
            ? value_metrics.horizontalAdvance(marks_on + marks_off) + 8
            : 0;
        const qreal value_width
            = marks_width + value_metrics.horizontalAdvance(field.value);
        if (compact_) {
            const qreal caption_width
                = caption_metrics.horizontalAdvance(field.caption);
            if (x + caption_width + 6 + value_width > right)
                break;
            painter.setFont(caption);
            painter.setPen(t.muted);
            const qreal baseline
                = height() / 2.0 + value_metrics.ascent() / 2.0 - 1;
            painter.drawText(QPointF(x, baseline), field.caption);
            x += caption_width + 6;
            painter.setFont(value);
            painter.setPen(t.negative);
            painter.drawText(QPointF(x, baseline), marks_on);
            x += value_metrics.horizontalAdvance(marks_on);
            painter.setPen(t.muted);
            painter.drawText(QPointF(x, baseline), marks_off);
            x += value_metrics.horizontalAdvance(marks_off) + (marks ? 8 : 0);
            painter.setPen(t.text);
            painter.drawText(QPointF(x, baseline), field.value);
            x += value_metrics.horizontalAdvance(field.value) + gap;
            continue;
        }
        const qreal w = std::max(
            caption_metrics.horizontalAdvance(field.caption), value_width
        );
        if (x + w > right)
            break; // Never overlap the clock; the host keeps fields short.
        const qreal block
            = caption_metrics.height() + 2 + value_metrics.height();
        const qreal top = (height() - block) / 2.0;
        painter.setFont(caption);
        painter.setPen(t.muted);
        painter.drawText(
            QRectF(x, top, w + 8, caption_metrics.height()),
            Qt::AlignLeft | Qt::AlignVCenter, field.caption
        );
        const qreal y = top + caption_metrics.height() + 2;
        const qreal baseline = y + value_metrics.ascent();
        qreal cx = x;
        painter.setFont(value);
        if (marks) {
            painter.setPen(t.negative);
            painter.drawText(QPointF(cx, baseline), marks_on);
            cx += value_metrics.horizontalAdvance(marks_on);
            painter.setPen(t.muted);
            painter.drawText(QPointF(cx, baseline), marks_off);
            cx += value_metrics.horizontalAdvance(marks_off) + 8;
        }
        painter.setPen(t.text);
        painter.drawText(QPointF(cx, baseline), field.value);
        x += w + gap;
    }
}

touch_keypad::touch_keypad(QWidget* parent)
    : QWidget(parent)
    , grid_(new QGridLayout(this)) {
    grid_->setContentsMargins(0, 0, 0, 0);
    grid_->setSpacing(8);
    const QString digits = QStringLiteral("123456789");
    for (int i = 0; i < 9; ++i) {
        auto* key
            = new touch_button(digits.mid(i, 1), touch_button_style::key, this);
        key->setObjectName(QStringLiteral("touch_key_%1").arg(i + 1));
        key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        key->setFocusPolicy(Qt::NoFocus);
        grid_->addWidget(key, i / 3, i % 3);
        keys_.append(key);
        connect(key, &QAbstractButton::clicked, this, [this, i] {
            emit digit_pressed(i + 1);
        });
    }
    auto* sign = new touch_button(
        QStringLiteral("±"), touch_button_style::key_alt, this
    );
    sign->setObjectName(QStringLiteral("touch_key_sign"));
    sign->setAccessibleName(tr("Change sign"));
    auto* erase = new touch_button({}, touch_button_style::key_alt, this);
    erase->setObjectName(QStringLiteral("touch_key_delete"));
    erase->set_icon(touch_icon::backspace);
    erase->setAccessibleName(tr("Delete digit"));
    auto* zero
        = new touch_button(QStringLiteral("0"), touch_button_style::key, this);
    zero->setObjectName(QStringLiteral("touch_key_0"));
    for (auto* key : { sign, erase, zero }) {
        key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        key->setFocusPolicy(Qt::NoFocus);
        keys_.append(key);
    }
    grid_->addWidget(sign, 0, 3);
    grid_->addWidget(erase, 1, 3);
    grid_->addWidget(zero, 2, 3);
    erase->setAutoRepeat(true);
    connect(sign, &QAbstractButton::clicked, this, &touch_keypad::sign_pressed);
    connect(
        erase, &QAbstractButton::clicked, this, &touch_keypad::delete_pressed
    );
    connect(zero, &QAbstractButton::clicked, this, [this] {
        emit digit_pressed(0);
    });
}

void touch_keypad::set_key_height(const int height) {
    for (auto* key : keys_)
        key->set_height(height);
}

void touch_keypad::set_spacing(const int spacing) {
    grid_->setSpacing(spacing);
}

touch_target_strip::touch_target_strip(QWidget* parent)
    : QWidget(parent) {
    setFocusPolicy(Qt::NoFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(60);
}

void touch_target_strip::set_targets(const QList<touch_target>& targets) {
    if (targets == targets_)
        return;
    targets_ = targets;
    QStringList names;
    for (const auto& target : targets)
        names.append(
            target.accessible.isEmpty() ? target.title : target.accessible
        );
    setAccessibleName(names.join(QStringLiteral(", ")));
    reveal_current();
    update();
}

void touch_target_strip::set_compact(const bool compact) {
    compact_ = compact;
    setFixedHeight(compact ? 48 : 60);
    update();
}

QSize touch_target_strip::sizeHint() const {
    return { 358, compact_ ? 48 : 60 };
}

QList<QRectF> touch_target_strip::chips() const {
    QList<QRectF> result;
    const int count = int(targets_.size());
    if (count == 0)
        return result;
    const qreal gap = compact_ ? 6 : 8;
    const qreal minimum = compact_ ? 84 : 150;
    const qreal fitted = (width() - gap * (count - 1)) / count;
    const qreal w = std::max(minimum, fitted);
    for (int i = 0; i < count; ++i)
        result.append(QRectF(i * (w + gap) - offset_, 0, w, height()));
    return result;
}

void touch_target_strip::reveal_current() {
    offset_ = 0;
    const auto boxes = chips();
    for (int i = 0; i < targets_.size(); ++i) {
        if (targets_.at(i).state != touch_target_state::current)
            continue;
        const QRectF box = boxes.at(i);
        if (box.right() > width())
            offset_ = box.right() - width();
        break;
    }
}

void touch_target_strip::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    reveal_current();
}

void touch_target_strip::wheelEvent(QWheelEvent* event) {
    const auto boxes = chips();
    if (boxes.isEmpty())
        return;
    const qreal total = boxes.back().right() + offset_;
    offset_ = std::clamp(
        offset_ - event->angleDelta().y() / 2.0 - event->angleDelta().x() / 2.0,
        0.0, std::max(0.0, total - width())
    );
    update();
}

void touch_target_strip::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const auto boxes = chips();
    for (int i = 0; i < boxes.size(); ++i) {
        const auto& target = targets_.at(i);
        const QRectF box = boxes.at(i);
        const bool current = target.state == touch_target_state::current;
        const bool done = target.state == touch_target_state::done;
        const qreal radius = compact_ ? 10 : 12;
        if (current) {
            painter.setPen(QPen(t.accent, 2));
            painter.setBrush(touch_alpha(t.accent, 0.12));
            painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), radius, radius);
        } else {
            painter.setPen(QPen(touch_alpha(t.text, 0.18), 1));
            painter.setBrush(touch_alpha(t.text, 0.05));
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
            );
        }
        if (compact_) {
            const QString head = done ? target.index + QStringLiteral(" ✓")
                                      : target.index + QStringLiteral(" · ")
                    + target.detail.section(QStringLiteral(" · "), 0, 0);
            const QFont small = touch_font(t, 10, QFont::Normal, true);
            const QFont figure = touch_font(
                t, current ? 20 : 15, current ? QFont::DemiBold : QFont::Normal,
                true
            );
            const QFontMetricsF small_metrics(small);
            const QFontMetricsF figure_metrics(figure);
            const qreal block
                = small_metrics.height() + 1 + figure_metrics.height();
            const qreal top = box.center().y() - block / 2.0;
            painter.setFont(small);
            painter.setPen(done ? t.positive : (current ? t.accent : t.muted));
            painter.drawText(
                QRectF(box.left(), top, box.width(), small_metrics.height()),
                Qt::AlignCenter,
                small_metrics.elidedText(head, Qt::ElideRight, box.width() - 8)
            );
            painter.setFont(figure);
            painter.setPen(current ? t.accent : t.text);
            painter.drawText(
                QRectF(
                    box.left(), top + small_metrics.height() + 1, box.width(),
                    figure_metrics.height()
                ),
                Qt::AlignCenter, target.value
            );
            continue;
        }
        const QRectF badge(box.left() + 12, box.center().y() - 12, 24, 24);
        painter.setPen(Qt::NoPen);
        painter.setBrush(
            current ? t.accent : (done ? t.positive : touch_alpha(t.text, 0.15))
        );
        painter.drawEllipse(badge);
        painter.setFont(touch_font(t, 12, QFont::DemiBold, true));
        painter.setPen(current || done ? t.on_accent : t.text);
        painter.drawText(
            badge, Qt::AlignCenter, done ? QStringLiteral("✓") : target.index
        );
        const QFont value_font = touch_font(t, 18, QFont::Normal, true);
        const QFontMetricsF value_metrics(value_font);
        const qreal value_width = value_metrics.horizontalAdvance(target.value);
        const QRectF value_box(
            box.right() - 12 - value_width, box.top(), value_width, box.height()
        );
        painter.setFont(value_font);
        painter.setPen(t.text);
        painter.drawText(
            value_box, Qt::AlignVCenter | Qt::AlignRight, target.value
        );
        const qreal left = badge.right() + 10;
        const qreal available = std::max(0.0, value_box.left() - 8 - left);
        const QFont title_font = touch_font(t, 14, QFont::DemiBold);
        const QFont detail_font = touch_font(t, 11, QFont::Normal, true);
        const QFontMetricsF title_metrics(title_font);
        const QFontMetricsF detail_metrics(detail_font);
        // The detail wraps once when it is too wide, as the kit's chips do.
        const QString detail = target.detail;
        QStringList detail_lines { detail };
        if (detail_metrics.horizontalAdvance(detail) > available
            && detail.contains(QStringLiteral(" · "))) {
            const int split = int(detail.indexOf(QStringLiteral(" · ")));
            detail_lines = { detail.left(split + 2), detail.mid(split + 3) };
        }
        const qreal block = title_metrics.height()
            + detail_metrics.height() * qreal(detail_lines.size());
        qreal y = box.center().y() - block / 2.0;
        painter.setFont(title_font);
        painter.setPen(t.text);
        painter.drawText(
            QRectF(left, y, available, title_metrics.height()),
            Qt::AlignLeft | Qt::AlignVCenter,
            title_metrics.elidedText(target.title, Qt::ElideRight, available)
        );
        y += title_metrics.height();
        painter.setFont(detail_font);
        painter.setPen(t.muted);
        for (const auto& line : detail_lines) {
            painter.drawText(
                QRectF(left, y, available, detail_metrics.height()),
                Qt::AlignLeft | Qt::AlignVCenter,
                detail_metrics.elidedText(line, Qt::ElideRight, available)
            );
            y += detail_metrics.height();
        }
    }
}

void touch_target_strip::mouseReleaseEvent(QMouseEvent* event) {
    const auto boxes = chips();
    for (int i = 0; i < boxes.size(); ++i)
        if (boxes.at(i).contains(event->position())) {
            emit activated(i);
            return;
        }
}

touch_entry::touch_entry(QWidget* parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(64);
}

void touch_entry::set_entry(
    const QString& caption, const QString& note, const QString& value
) {
    caption_ = caption;
    note_ = note;
    value_ = value;
    setAccessibleName(caption);
    setAccessibleDescription(value);
    update();
}

void touch_entry::set_locked(const bool locked) {
    locked_ = locked;
    update();
}

void touch_entry::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const QFont figure = touch_font(t, 46, QFont::Medium, true);
    const QFontMetricsF figure_metrics(figure);
    const qreal value_width = figure_metrics.horizontalAdvance(value_) + 8;
    const QRectF value_box(width() - 4 - value_width, 0, value_width, height());
    const QColor ink = locked_ ? t.muted : t.accent;
    painter.setFont(figure);
    painter.setPen(ink);
    const qreal baseline = height() / 2.0 + figure_metrics.capHeight() / 2.0;
    painter.drawText(QPointF(value_box.left() + 4, baseline), value_);
    painter.fillRect(
        QRectF(value_box.left(), baseline + 8, value_width, 2), ink
    );
    const qreal available = value_box.left() - 16;
    const QFont caption = touch_font(t, 10, QFont::Medium, true, 0.16);
    const QFont note = touch_font(t, 12);
    const QFontMetricsF caption_metrics(caption);
    const QFontMetricsF note_metrics(note);
    const qreal block = caption_metrics.height() + 4 + note_metrics.height();
    const qreal top = (height() - block) / 2.0;
    painter.setFont(caption);
    painter.setPen(t.muted);
    painter.drawText(
        QRectF(4, top, available, caption_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        caption_metrics.elidedText(caption_, Qt::ElideRight, available)
    );
    painter.setFont(note);
    painter.drawText(
        QRectF(
            4, top + caption_metrics.height() + 4, available,
            note_metrics.height()
        ),
        Qt::AlignLeft | Qt::AlignVCenter,
        note_metrics.elidedText(note_, Qt::ElideRight, available)
    );
}

touch_nudge_row::touch_nudge_row(QWidget* parent)
    : QWidget(parent)
    , row_(new QHBoxLayout(this))
    , value_(new touch_button({}, touch_button_style::nudge_value, this)) {
    row_->setContentsMargins(0, 0, 0, 0);
    row_->setSpacing(6);
    value_->setObjectName(QStringLiteral("touch_nudge_value"));
    value_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    value_->set_text_size(30);
    value_->setProperty("touch_value", true);
    set_steps({ -2, -1, 1, 2 });
    connect(
        value_, &QAbstractButton::clicked, this, &touch_nudge_row::value_clicked
    );
}

void touch_nudge_row::set_value(const QString& value) {
    value_->setText(value);
    value_->setAccessibleName(tr("Answer %1").arg(value));
}

void touch_nudge_row::set_steps(const QList<int>& steps) {
    qDeleteAll(steps_);
    steps_.clear();
    while (row_->count() > 0)
        row_->takeAt(0);
    bool placed = false;
    for (const int step : steps) {
        if (step > 0 && !placed) {
            row_->addWidget(value_, 1);
            placed = true;
        }
        auto* button = new touch_button(
            touch_signed(step, true), touch_button_style::nudge, this
        );
        button->setObjectName(QStringLiteral("touch_nudge_%1")
                                  .arg(
                                      step < 0
                                          ? QStringLiteral("minus%1").arg(-step)
                                          : QStringLiteral("plus%1").arg(step)
                                  ));
        button->setFixedWidth(52);
        button->setProperty("touch_step", step);
        connect(button, &QAbstractButton::clicked, this, [this, step] {
            emit nudged(step);
        });
        steps_.append(button);
        row_->addWidget(button);
    }
    if (!placed)
        row_->addWidget(value_, 1);
}

void touch_nudge_row::set_step_enabled(const int delta, const bool enabled) {
    for (auto* step : steps_)
        if (step->property("touch_step").toInt() == delta)
            step->setEnabled(enabled);
}
} // namespace shared_ui::qt
