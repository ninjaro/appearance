#include "shared_ui/qt/adaptive_surface.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QApplication>
#include <QBoxLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QToolButton>

#include <algorithm>
#include <utility>

namespace shared_ui::qt {
namespace {
    QRect containing_bounds(QWidget& widget) {
        QRect bounds = widget.contentsRect();
        for (auto* at = widget.parentWidget(); at; at = at->parentWidget())
            bounds = bounds.intersected(QRect(
                widget.mapFrom(at, at->contentsRect().topLeft()),
                at->contentsRect().size()
            ));
        return bounds;
    }

    // Read the current tree without changing constraints. In particular, an
    // HFW label's measured extent must never become a persistent minimum.
    QSize measured(QWidget& widget);

    QSize measured_layout(QLayout& layout) {
        auto* box = qobject_cast<QBoxLayout*>(&layout);
        if (!box)
            return layout.minimumSize().expandedTo(layout.sizeHint());
        const bool horizontal = box->direction() == QBoxLayout::LeftToRight
            || box->direction() == QBoxLayout::RightToLeft;
        QSize total(0, 0);
        int count = 0;
        for (int i = 0; i < box->count(); ++i) {
            auto* item = box->itemAt(i);
            auto* child = item->widget();
            if (child && child->isHidden())
                continue;
            QSize size;
            if (child)
                size = measured(*child);
            else if (auto* nested = item->layout())
                size = measured_layout(*nested);
            else
                size = item->minimumSize();
            const int gap
                = item->isEmpty() || !count ? 0 : std::max(0, box->spacing());
            if (!item->isEmpty())
                ++count;
            total = horizontal ? QSize(
                                     total.width() + gap + size.width(),
                                     std::max(total.height(), size.height())
                                 )
                               : QSize(
                                     std::max(total.width(), size.width()),
                                     total.height() + gap + size.height()
                                 );
        }
        const auto margins = box->contentsMargins();
        return total
            + QSize(
                   margins.left() + margins.right(),
                   margins.top() + margins.bottom()
            );
    }

    QSize measured(QWidget& widget) {
        QSize size = widget.layout() ? measured_layout(*widget.layout())
                                     : widget.minimumSizeHint();
        if (widget.layout()) {
            const auto margins = widget.contentsMargins();
            size += QSize(
                margins.left() + margins.right(),
                margins.top() + margins.bottom()
            );
        }
        size = size.expandedTo(widget.minimumSize());
        if (widget.hasHeightForWidth()) {
            size.setWidth(std::max(size.width(), widget.sizeHint().width()));
            size.setHeight(
                std::max(size.height(), widget.heightForWidth(size.width()))
            );
        }
        return size;
    }

}

adaptive_surface::adaptive_surface(
    QWidget& home, QWidget& content, surface_overflow overflow
)
    : QObject(&home)
    , home_(&home)
    , content_(&content)
    , overflow_(overflow) {
    content.installEventFilter(this);
    if (&home != &content)
        home.installEventFilter(this);
    if (overflow == surface_overflow::compact_trigger) {
        trigger_ = new QToolButton(&home);
        trigger_->setFocusPolicy(Qt::StrongFocus);
        trigger_->hide();
        connect(trigger_, &QToolButton::clicked, this, &adaptive_surface::open);
    }
    connect(&home, &QObject::destroyed, this, [this] {
        if (window_)
            window_->deleteLater(); // also retire an unparented editor window
        home_.clear();
        content_.clear();
        window_.clear();
    });
    connect(&content, &QObject::destroyed, this, [this] {
        content_.clear();
        if (window_)
            window_->deleteLater();
        if (trigger_)
            trigger_->hide();
    });
}

adaptive_surface::~adaptive_surface() {
    visible_ = false;
    disconnect(this, nullptr, nullptr, nullptr);
    if (content_)
        content_->removeEventFilter(this);
    if (home_)
        home_->removeEventFilter(this);
    if (window_ && home_) {
        if (overflow_ == surface_overflow::window) {
            disconnect(window_, nullptr, this, nullptr);
            window_->deleteLater();
        } else
            restore(window_);
    }
    delete trigger_.data();
}

QToolButton* adaptive_surface::trigger() const { return trigger_; }

QDialog* adaptive_surface::window() const { return window_; }

void adaptive_surface::set_description(
    const QString& text, const QString& description
) {
    if (trigger_) {
        trigger_->setText(text);
        trigger_->setAccessibleName(description);
        trigger_->setToolTip(description);
    }
}

void adaptive_surface::set_window_title(const QString& title) {
    title_ = title;
    if (window_)
        window_->setWindowTitle(title);
}

void adaptive_surface::set_preferred_focus(QWidget* widget) {
    preferred_ = widget;
}

void adaptive_surface::set_open_permission(std::function<bool()> permission) {
    permission_ = std::move(permission);
}

void adaptive_surface::place_in(
    const QRect& available, bool visible, bool may_open, Qt::Alignment alignment
) {
    available_ = available;
    visible_ = visible;
    allowed_ = may_open;
    alignment_ = alignment;
    refresh();
}

void adaptive_surface::refresh() {
    if (refreshing_) {
        schedule();
        return;
    }
    if (!home_ || !content_)
        return;
    refreshing_ = true;
    const QPointer<adaptive_surface> guard(this);
    content_->ensurePolished();
    if (content_->layout())
        content_->layout()->activate();
    const QSize needed = measured(*content_);
    const bool compact = needed.width() > available_.width()
        || needed.height() > available_.height();
    if (trigger_) {
        trigger_->setMinimumSize(
            presentation_for(*home_).profile == platform_profile::android
                ? QSize(48, 48)
                : QSize(0, 0)
        );
        // Size first, then position using the actual touch extent. A native
        // size hint can be smaller than its explicit 48-pixel minimum.
        const auto size
            = trigger_->sizeHint().expandedTo(trigger_->minimumSize());
        QWidget* parent = home_;
        while (parent->parentWidget()
               && (containing_bounds(*parent).width() < size.width()
                   || containing_bounds(*parent).height() < size.height()))
            parent = parent->parentWidget();
        const bool focused = trigger_->hasFocus();
        if (trigger_->parentWidget() != parent) {
            trigger_->setParent(parent);
            trigger_->setMinimumSize(0, 0);
        }
        if (parent != home_
            || trigger_->property("appearance_scope_object").isValid()) {
            apply_presentation(*trigger_, presentation_for(*home_));
            trigger_->setMinimumSize(
                presentation_for(*home_).profile == platform_profile::android
                    ? QSize(48, 48)
                    : QSize(0, 0)
            );
        }
        trigger_->resize(size);
        const auto area = QRect(
            home_->mapTo(parent, available_.topLeft()), available_.size()
        );
        const auto bounds = containing_bounds(*parent);
        const QPoint desired(
            area.center().x() - size.width() / 2,
            area.bottom() - size.height() - 1
        );
        trigger_->move(
            std::clamp(
                desired.x(), bounds.left(),
                std::max(bounds.left(), bounds.right() - size.width() + 1)
            ),
            std::clamp(
                desired.y(), bounds.top(),
                std::max(bounds.top(), bounds.bottom() - size.height() + 1)
            )
        );
        trigger_->setVisible(
            visible_ && (compact || window_)
            && (parent == home_ || home_->isVisible())
        );
        trigger_->setEnabled(allowed_);
        trigger_->raise();
        if (focused && trigger_->isVisible())
            trigger_->setFocus(Qt::OtherFocusReason);
    }
    if (window_) {
        if (!visible_ || !allowed_)
            window_->close();
        else {
            const bool local = content_->property("appearance_scope_object")
                                   .value<QPointer<QObject>>();
            apply_presentation(
                *window_, presentation_for(local ? *content_ : *home_)
            );
        }
    } else {
        const bool inline_visible = visible_ && !compact;
        content_->setGeometry(
            alignment_ ? QStyle::alignedRect(
                             content_->layoutDirection(), alignment_, needed,
                             available_
                         )
                       : available_
        );
        const bool had_focus
            = content_->isAncestorOf(QApplication::focusWidget());
        content_->setVisible(inline_visible);
        if (inline_visible)
            content_->raise();
        else if (had_focus && trigger_ && trigger_->isVisible())
            trigger_->setFocus(Qt::OtherFocusReason);
        if (visible_ && compact && overflow_ == surface_overflow::window)
            open();
    }
    if (guard)
        refreshing_ = false;
}

void adaptive_surface::open() {
    if (!visible_ || !allowed_ || !content_ || !home_)
        return;
    const QPointer<adaptive_surface> guard(this);
    const auto permission = permission_; // callback may retire its home
    if (permission && !permission())
        return;
    if (!guard || !content_ || !home_)
        return;
    if (window_) {
        window_->raise();
        window_->activateWindow();
        return;
    }
    previous_focus_ = QApplication::focusWidget();
    const auto presentation = presentation_for(*content_);
    auto* window = new QDialog(home_ == content_ ? nullptr : home_.data());
    window_ = window;
    window_active_ = false;
    window->installEventFilter(this);
    window->setWindowTitle(title_);
    apply_presentation(*window, presentation);
    auto* column = new QVBoxLayout(window);
    column->addWidget(content_);
    QPushButton* close = nullptr;
    if (overflow_ == surface_overflow::compact_trigger) {
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, window);
        column->addWidget(buttons);
        close = buttons->button(QDialogButtonBox::Close);
        if (presentation.profile == platform_profile::android)
            close->setMinimumHeight(48);
        connect(buttons, &QDialogButtonBox::rejected, window, &QDialog::reject);
    }
    connect(window, &QDialog::finished, this, [this, window] {
        restore(window);
    });
    emit opened(window);
    if (!guard || !window_ || !content_)
        return;
    content_->show();
    if (presentation.profile == platform_profile::android)
        window->showMaximized();
    else
        window->show();
    if (!guard || !window_ || !content_)
        return;
    auto* focus = preferred_ ? preferred_.data() : previous_focus_.data();
    if (focus && (focus == content_ || content_->isAncestorOf(focus))
        && focus->isEnabled() && focus->isVisible())
        focus->setFocus(Qt::OtherFocusReason);
    else if (close)
        close->setFocus(Qt::OtherFocusReason);
}

void adaptive_surface::restore(QDialog* window) {
    if (window_ != window)
        return;
    if (overflow_ == surface_overflow::window) {
        // An editor's host decides whether to accept or discard its draft.
        // Keep window ownership until dismiss/destruction, as editor_panel
        // has always done; a Close is only a cancellation request.
        emit closed();
        return;
    }
    // Reparenting/hiding the active dialog can leave the native window system
    // with no active application window. Restore only activation we owned;
    // closing a background surface must not activate the application.
    const bool return_activation = window_active_
        && QApplication::applicationState() == Qt::ApplicationActive
        && (!QApplication::activeWindow()
            || QApplication::activeWindow() == window
            || (home_ && QApplication::activeWindow() == home_->window()));
    window_active_ = false;
    window_ = nullptr;
    disconnect(window, nullptr, this, nullptr);
    if (content_ && home_) {
        window->layout()->removeWidget(content_);
        content_->setParent(home_ == content_ ? nullptr : home_.data());
        content_->setGeometry(available_);
    }
    window->hide();
    window->deleteLater();
    const QPointer<adaptive_surface> guard(this);
    refresh();
    if (!guard)
        return;
    if (return_activation && home_)
        home_->window()->activateWindow();
    if (trigger_ && trigger_->isVisible() && trigger_->isEnabled())
        trigger_->setFocus(Qt::OtherFocusReason);
    else if (
        previous_focus_ && previous_focus_->isVisible()
        && previous_focus_->isEnabled()
    )
        previous_focus_->setFocus(Qt::OtherFocusReason);
    else if (preferred_ && preferred_->isVisible() && preferred_->isEnabled())
        preferred_->setFocus(Qt::OtherFocusReason);
    emit closed();
}

void adaptive_surface::dismiss() {
    visible_ = false;
    if (window_) {
        if (overflow_ == surface_overflow::window) {
            auto* window = window_.data();
            window_ = nullptr;
            disconnect(window, nullptr, this, nullptr);
            window->close();
            window->deleteLater();
        } else
            restore(window_);
    }
    if (content_)
        content_->hide();
    if (trigger_)
        trigger_->hide();
}

void adaptive_surface::schedule() {
    if (queued_)
        return;
    queued_ = true;
    QTimer::singleShot(0, this, [this] {
        queued_ = false;
        refresh();
    });
}

bool adaptive_surface::eventFilter(QObject* watched, QEvent* event) {
    if (watched == window_) {
        if (event->type() == QEvent::WindowActivate)
            window_active_ = true;
        else if (
            event->type() == QEvent::WindowDeactivate
            && ((QApplication::activeWindow()
                 && QApplication::activeWindow() != window_)
                || QApplication::applicationState() != Qt::ApplicationActive)
        )
            window_active_ = false;
    }
    if (watched == home_
        && (event->type() == QEvent::Move || event->type() == QEvent::Resize
            || event->type() == QEvent::Show || event->type() == QEvent::Hide
            || event->type() == QEvent::ParentChange))
        schedule();
    if (event->type() == QEvent::LayoutRequest
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::PaletteChange
        || event->type() == QEvent::LayoutDirectionChange)
        schedule();
    return false;
}
} // namespace shared_ui::qt
