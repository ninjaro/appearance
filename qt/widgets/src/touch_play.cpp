#include "shared_ui/qt/touch_play.hpp"

#include <QApplication>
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
    setFixedHeight(60);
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
    setFixedHeight(compact ? 44 : 60);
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

QSize touch_hud::sizeHint() const { return { 390, compact_ ? 44 : 60 }; }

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

void touch_hud::paint_portrait(QPainter& painter) {
    const auto t = touch_tokens_for(*this);
    painter.setPen(QPen(touch_alpha(t.text, 0.08), 1.0));
    const qreal edge = top_edge_ ? 0.5 : height() - 0.5;
    painter.drawLine(QPointF(0, edge), QPointF(width(), edge));
    const qreal mid = height() / 2.0;
    const qreal gap = 16;
    qreal x = 16;
    qreal right = width() - 16.0;
    const bool elapsed = clock_.mode == touch_clock_mode::plain
        || clock_.mode == touch_clock_mode::stopped;
    if (!clock_.value.isEmpty() && !elapsed) {
        const bool held = clock_.mode == touch_clock_mode::held;
        const QFont figure = touch_font(
            t, held ? 18 : 20, held ? QFont::Normal : QFont::DemiBold,
            touch_face::mono
        );
        const qreal icon = held ? 14 : 16;
        const qreal w = QFontMetricsF(figure).horizontalAdvance(clock_.value)
            + icon + 8 + 28;
        const QRectF box(right - w, mid - 20, w, 40);
        if (held) {
            painter.setPen(QPen(touch_alpha(t.text, 0.4), 1.0, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
        } else {
            painter.setPen(QPen(touch_alpha(t.accent, 0.45), 1.0));
            painter.setBrush(touch_alpha(t.accent, 0.06));
        }
        painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        const QColor ink = held ? t.muted : t.accent;
        paint_touch_icon(
            painter, held ? touch_icon::pause : touch_icon::timer,
            QRectF(box.left() + 14, mid - icon / 2.0, icon, icon), ink
        );
        painter.setFont(figure);
        painter.setPen(ink);
        painter.drawText(
            QRectF(box.left() + 14 + icon + 8, box.top(), w, box.height()),
            Qt::AlignLeft | Qt::AlignVCenter, clock_.value
        );
        right = box.left() - gap;
    }
    if (!clock_.value.isEmpty() && elapsed) {
        const QFont font = touch_font(t, 13, QFont::Medium, touch_face::mono);
        const qreal w = 12 + 7 + 8
            + QFontMetricsF(font).horizontalAdvance(clock_.value) + 12;
        const QRectF pill(x, mid - 16, w, 32);
        painter.setPen(Qt::NoPen);
        painter.setBrush(t.surface);
        painter.drawRoundedRect(pill, 16, 16);
        painter.setBrush(
            clock_.mode == touch_clock_mode::plain ? t.positive : t.accent
        );
        painter.drawEllipse(QRectF(x + 12, mid - 3.5, 7, 7));
        painter.setFont(font);
        painter.setPen(t.text);
        painter.drawText(
            QRectF(x + 12 + 7 + 8, pill.top(), w, pill.height()),
            Qt::AlignLeft | Qt::AlignVCenter, clock_.value
        );
        x += w + gap;
    }
    const QFont caption = touch_font(t, 12, QFont::Medium, touch_face::mono);
    const QFont value = touch_font(t, 12, QFont::DemiBold, touch_face::mono);
    const QFont mark = touch_font(t, 15, QFont::Normal);
    const QFontMetricsF caption_metrics(caption);
    const QFontMetricsF value_metrics(value);
    const QFontMetricsF mark_metrics(mark);
    for (const auto& field : fields_) {
        if (field.marks_on + field.marks_off > 0) {
            const QString on = filled_.repeated(field.marks_on);
            const QString off = hollow_.repeated(field.marks_off);
            const qreal w = mark_metrics.horizontalAdvance(on + off);
            if (x + w > right)
                break;
            const qreal baseline = mid + mark_metrics.capHeight() / 2.0;
            painter.setFont(mark);
            painter.setPen(t.negative);
            painter.drawText(QPointF(x, baseline), on);
            painter.setPen(t.label);
            painter.drawText(
                QPointF(x + mark_metrics.horizontalAdvance(on), baseline), off
            );
            x += w + gap;
            continue;
        }
        const qreal caption_w
            = caption_metrics.horizontalAdvance(field.caption);
        const qreal w
            = caption_w + 6 + value_metrics.horizontalAdvance(field.value);
        if (x + w > right)
            break; // Never overlap the clock; the host keeps fields short.
        const qreal baseline = mid + caption_metrics.capHeight() / 2.0;
        painter.setFont(caption);
        painter.setPen(t.label);
        painter.drawText(QPointF(x, baseline), field.caption);
        painter.setFont(value);
        painter.setPen(t.text);
        painter.drawText(QPointF(x + caption_w + 6, baseline), field.value);
        x += w + gap;
    }
}

void touch_hud::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    painter.fillRect(rect(), t.ground);
    if (!compact_) {
        paint_portrait(painter);
        return;
    }
    painter.setPen(QPen(touch_alpha(t.accent, 0.25), 1.0));
    const qreal edge = top_edge_ ? 0.5 : height() - 0.5;
    painter.drawLine(QPointF(0, edge), QPointF(width(), edge));

    const QFont caption
        = touch_font(t, 9, QFont::Medium, touch_face::mono, 0.16);
    const QFont value
        = touch_font(t, compact_ ? 14 : 16, QFont::Medium, touch_face::mono);
    const QFontMetricsF caption_metrics(caption);
    const QFontMetricsF value_metrics(value);
    const qreal gap = compact_ ? 20 : 16;
    // Clock first: it is pinned to the end and the readouts must not run
    // under it.
    qreal right = width() - 16.0;
    if (!clock_.value.isEmpty()) {
        if (clock_.mode == touch_clock_mode::plain
            || clock_.mode == touch_clock_mode::stopped) {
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
                held ? QFont::Normal : QFont::DemiBold, touch_face::mono
            );
            const QFontMetricsF figure_metrics(figure);
            const qreal icon = held ? 14 : 16;
            const bool show_icon = !compact_ || held;
            const qreal w = figure_metrics.horizontalAdvance(clock_.value)
                + (show_icon ? icon + 8 : 0) + 24;
            const qreal h = compact_ ? 32 : 40;
            const QRectF box(right - w, (height() - h) / 2.0, w, h);
            if (held) {
                painter.setPen(
                    QPen(touch_alpha(t.text, 0.4), 1.0, Qt::DashLine)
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
            const QColor ink = held ? t.muted : t.accent;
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
        const QFont title_font
            = touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
        const qreal w = QFontMetricsF(title_font).horizontalAdvance(title_);
        painter.setFont(title_font);
        painter.setPen(t.muted);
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
    // Let a long answer grow its own chip, without enlarging every neighbour
    // or cutting the sign off the currently selected value.
    const auto t = touch_tokens_for(*this);
    const QFontMetricsF metrics(
        touch_font(t, compact_ ? 16 : 20, QFont::DemiBold, touch_face::mono)
    );
    qreal left = -offset_;
    for (const auto& target : targets_) {
        const qreal content
            = metrics.horizontalAdvance(target.value) + (compact_ ? 12 : 104);
        const qreal w
            = std::max({ minimum, fitted, std::min(content, qreal(width())) });
        result.append(QRectF(left, 0, w, height()));
        left += w + gap;
    }
    return result;
}

void touch_target_strip::reveal_current() {
    pressed_ = -1;
    dragging_ = false;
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

void touch_target_strip::scroll_to(qreal offset) {
    const auto boxes = chips();
    if (boxes.isEmpty())
        return;
    const qreal total = boxes.back().right() + offset_;
    offset_ = std::clamp(offset, 0.0, std::max(0.0, total - width()));
    update();
}

void touch_target_strip::wheelEvent(QWheelEvent* event) {
    scroll_to(
        offset_ - event->angleDelta().y() / 2.0 - event->angleDelta().x() / 2.0
    );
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
        const qreal radius = compact_ ? 10 : 14;
        if (current) {
            painter.setPen(QPen(t.accent, 2));
            painter.setBrush(touch_alpha(t.accent, compact_ ? 0.12 : 0.06));
            painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), radius, radius);
        } else if (compact_) {
            painter.setPen(QPen(touch_alpha(t.text, 0.18), 1));
            painter.setBrush(touch_alpha(t.text, 0.05));
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
            );
        } else {
            painter.setPen(QPen(t.line, 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
            );
        }
        if (compact_) {
            const QString head = done ? target.title + QStringLiteral(" ✓")
                                      : target.title + QStringLiteral(" · ")
                    + target.detail.section(QStringLiteral(" · "), 0, 0);
            const QFont small
                = touch_font(t, 10, QFont::Normal, touch_face::mono);
            const QFont figure = fit_touch_font(
                touch_font(
                    t, current ? 20 : 15,
                    current ? QFont::DemiBold : QFont::Normal, touch_face::mono
                ),
                target.value, box.width() - 8, 12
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
        // The title names the deck; only an answered question gets a mark.
        qreal left = box.left() + 12;
        if (done) {
            const QRectF badge(left, box.center().y() - 10, 20, 20);
            painter.setPen(Qt::NoPen);
            painter.setBrush(t.positive);
            painter.drawEllipse(badge);
            paint_touch_icon(
                painter, touch_icon::check, badge.adjusted(4, 4, -4, -4),
                t.on_status
            );
            left = badge.right() + 8;
        }
        const QFont value_font = fit_touch_font(
            touch_font(t, 20, QFont::DemiBold, touch_face::mono), target.value,
            box.right() - left - 72, 12
        );
        const QFontMetricsF value_metrics(value_font);
        const qreal value_width = value_metrics.horizontalAdvance(target.value);
        const QRectF value_box(
            box.right() - 12 - value_width, box.top(), value_width, box.height()
        );
        painter.setFont(value_font);
        painter.setPen(current ? t.text : t.muted);
        painter.drawText(
            value_box, Qt::AlignVCenter | Qt::AlignRight, target.value
        );
        const qreal available = std::max(0.0, value_box.left() - 8 - left);
        const QFont title_font = touch_font(t, 14, QFont::DemiBold);
        const QFont detail_font
            = touch_font(t, 11, QFont::Medium, touch_face::mono);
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

void touch_target_strip::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton)
        return;
    press_ = event->position();
    press_offset_ = offset_;
    pressed_ = -1;
    dragging_ = false;
    const auto boxes = chips();
    for (int i = 0; i < boxes.size(); ++i)
        if (boxes.at(i).contains(press_)) {
            pressed_ = i;
            break;
        }
}

void touch_target_strip::mouseMoveEvent(QMouseEvent* event) {
    if (!(event->buttons() & Qt::LeftButton))
        return;
    const auto delta = event->position() - press_;
    if (!dragging_
        && delta.manhattanLength() < QApplication::startDragDistance())
        return;
    dragging_ = true;
    scroll_to(press_offset_ - delta.x());
}

void touch_target_strip::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton)
        return;
    const int target = pressed_;
    pressed_ = -1;
    const bool dragged = dragging_;
    dragging_ = false;
    if (!dragged && target >= 0
        && (event->position() - press_).manhattanLength()
            < QApplication::startDragDistance()
        && chips().at(target).contains(event->position())
        && targets_.at(target).state != touch_target_state::done)
        emit activated(target);
}

touch_entry::touch_entry(QWidget* parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(72);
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
    // Bottom-aligned: the caption and note sit level with the underlined
    // value, which is white with a gold rule (muted while locked).
    auto figure = touch_font(t, 52, QFont::DemiBold, touch_face::mono);
    const bool stacked
        = QFontMetricsF(figure).horizontalAdvance(value_) + 152 > width();
    if (stacked) {
        figure.setPixelSize(32);
        figure = fit_touch_font(figure, value_, width() - 12, 12);
    }
    const QFontMetricsF figure_metrics(figure);
    const qreal value_width
        = std::max(96.0, figure_metrics.horizontalAdvance(value_) + 4);
    const qreal rule = height() - 2.0;
    const qreal baseline = rule - 4.0 - figure_metrics.descent();
    const QRectF value_box(width() - 4 - value_width, 0, value_width, rule);
    painter.setFont(figure);
    painter.setPen(locked_ ? t.muted : t.text);
    painter.drawText(
        QRectF(
            value_box.left(), 0, value_width,
            baseline + figure_metrics.descent()
        ),
        Qt::AlignRight | Qt::AlignBottom, value_
    );
    painter.fillRect(
        QRectF(value_box.left(), rule, value_width, 2),
        locked_ ? t.muted : t.accent
    );
    const qreal available = stacked ? width() - 8 : value_box.left() - 16;
    const QFont caption
        = touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
    const QFont note = touch_font(t, 13);
    const QFontMetricsF caption_metrics(caption);
    const QFontMetricsF note_metrics(note);
    const qreal note_top = rule - 2.0 - note_metrics.height();
    const qreal caption_top
        = stacked ? 4 : note_top - 6.0 - caption_metrics.height();
    painter.setFont(caption);
    painter.setPen(locked_ ? t.muted : t.accent);
    painter.drawText(
        QRectF(4, caption_top, available, caption_metrics.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        caption_metrics.elidedText(caption_, Qt::ElideRight, available)
    );
    if (stacked)
        return;
    painter.setFont(note);
    painter.setPen(t.label);
    painter.drawText(
        QRectF(4, note_top, available, note_metrics.height()),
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
