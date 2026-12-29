#include "shared_ui/qt/learning_spotlight.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTouchEvent>
#include <utility>

namespace shared_ui::qt {

learning_spotlight::learning_spotlight(QWidget& surface)
    : QWidget(&surface) {
    setObjectName(QStringLiteral("learning_spotlight"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_AcceptTouchEvents);
    setAttribute(Qt::WA_NoMousePropagation);
    setGeometry(surface.rect());
    surface.installEventFilter(this);
    hide();
}

void learning_spotlight::point_to(QList<target> targets) {
    pressed_ = -1;
    targets_ = std::move(targets);
    choose(0);
    setGeometry(parentWidget()->rect());
    show();
    raise();
    setFocus(Qt::OtherFocusReason);
}

void learning_spotlight::clear() {
    hide();
    pressed_ = -1;
    targets_.clear();
    parentWidget()->setFocus(Qt::OtherFocusReason);
}

QRectF learning_spotlight::bounds(qsizetype index) const {
    if (index < 0 || index >= targets_.size() || !targets_[index].bounds)
        return {};
    const auto box = targets_[index].bounds();
    return box.isValid() && QRectF(rect()).contains(box) ? box : QRectF {};
}

qsizetype learning_spotlight::hit(QPointF point) const {
    for (qsizetype i = 0; i < targets_.size(); ++i)
        if (bounds(i).contains(point))
            return i;
    return -1;
}

void learning_spotlight::choose(qsizetype index) {
    current_ = index;
    setAccessibleName(
        targets_.isEmpty() ? tr("Target unavailable") : targets_[index].name
    );
    update();
}

void learning_spotlight::release(QPointF point) {
    const auto pressed = std::exchange(pressed_, -1);
    if (pressed >= 0 && hit(point) == pressed)
        emit activated(pressed);
}

void learning_spotlight::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto tokens = touch_tokens_for(*this);
    QPainterPath shade;
    shade.addRect(rect());
    bool available = false;
    for (qsizetype i = 0; i < targets_.size(); ++i) {
        const auto box = bounds(i);
        if (!box.isEmpty()) {
            available = true;
            shade.addRect(box);
        }
    }
    painter.fillPath(shade, QColor(0, 0, 0, 155));
    if (!available) {
        painter.setPen(Qt::white);
        painter.setFont(touch_type_font(tokens, touch_type::strong));
        painter.drawText(
            rect().adjusted(6, 6, -6, -6), Qt::AlignCenter | Qt::TextWordWrap,
            tr("Target unavailable. Restart or exit.")
        );
        return;
    }
    for (qsizetype i = 0; i < targets_.size(); ++i) {
        const auto box = bounds(i);
        if (box.isEmpty())
            continue;
        const auto outline = box.adjusted(2, 2, -2, -2);
        painter.setPen(QPen(Qt::black, 4));
        painter.drawRect(outline);
        painter.setPen(QPen(tokens.accent, 2));
        painter.drawRect(outline);
        if (hasFocus() && current_ == i && targets_.size() > 1) {
            painter.setPen(QPen(Qt::white, 2, Qt::DashLine));
            painter.drawRect(outline.adjusted(3, 3, -3, -3));
        }
    }
}

// QQuickWidget can retain key focus or an existing pointer grab across a
// step change. Reject direct input to that surface while the gate is active.
bool learning_spotlight::eventFilter(QObject* object, QEvent* e) {
    if (object != parentWidget())
        return false;
    if (e->type() == QEvent::Resize) {
        pressed_ = -1;
        setGeometry(parentWidget()->rect());
    }
    if (isHidden())
        return false;
    switch (e->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::Shortcut:
        e->accept();
        return true;
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
    case QEvent::ShortcutOverride: {
        const auto key = dynamic_cast<QKeyEvent*>(e)->key();
        if (key == Qt::Key_Back || key == Qt::Key_Escape || key == Qt::Key_Tab
            || key == Qt::Key_Backtab)
            return false;
        e->accept();
        return true;
    }
    default:
        return false;
    }
}

bool learning_spotlight::event(QEvent* e) {
    switch (e->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
        auto* mouse = dynamic_cast<QMouseEvent*>(e);
        pressed_
            = isVisible() && isEnabled() && mouse->button() == Qt::LeftButton
            ? hit(mouse->position())
            : -1;
        return true;
    }
    case QEvent::MouseMove: {
        if (pressed_ >= 0
            && hit(dynamic_cast<QMouseEvent*>(e)->position()) != pressed_)
            pressed_ = -1;
        return true;
    }
    case QEvent::MouseButtonRelease: {
        auto* mouse = dynamic_cast<QMouseEvent*>(e);
        if (mouse->button() == Qt::LeftButton)
            release(mouse->position());
        return true;
    }
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd: {
        auto* touch = dynamic_cast<QTouchEvent*>(e);
        e->accept();
        if (!isVisible() || !isEnabled() || touch->points().size() != 1) {
            pressed_ = -1;
            return true;
        }
        if (e->type() == QEvent::TouchBegin)
            pressed_ = hit(touch->points().front().position());
        else if (e->type() == QEvent::TouchEnd)
            release(touch->points().front().position());
        else if (hit(touch->points().front().position()) != pressed_)
            pressed_ = -1;
        return true;
    }
    case QEvent::EnabledChange:
    case QEvent::FocusIn:
    case QEvent::FocusOut:
    case QEvent::Hide:
    case QEvent::WindowDeactivate:
    case QEvent::TouchCancel:
    case QEvent::UngrabMouse:
        pressed_ = -1;
        update();
        break;
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress: {
        auto* key = dynamic_cast<QKeyEvent*>(e);
        const int code = key->key();
        if (code == Qt::Key_Back || code == Qt::Key_Escape
            || code == Qt::Key_Tab || code == Qt::Key_Backtab)
            break;
        key->accept();
        if (e->type() == QEvent::ShortcutOverride || key->isAutoRepeat()
            || key->modifiers() != Qt::NoModifier || targets_.isEmpty()
            || !isVisible() || !isEnabled())
            return true;
        if (code == Qt::Key_Space || code == Qt::Key_Return
            || code == Qt::Key_Enter) {
            if (!bounds(current_).isEmpty())
                emit activated(current_);
        } else if (code == Qt::Key_Right || code == Qt::Key_Down)
            choose((current_ + 1) % targets_.size());
        else if (code == Qt::Key_Left || code == Qt::Key_Up)
            choose((current_ + targets_.size() - 1) % targets_.size());
        return true;
    }
    default:
        break;
    }
    return QWidget::event(e);
}
} // namespace shared_ui::qt
