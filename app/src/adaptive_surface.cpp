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
    // Read active children directly: QWidgetItem's cached minimum can still
    // describe a hidden stacked page after the host changes its visibility.
    QSize measured(QWidget& widget) {
        auto* box = qobject_cast<QBoxLayout*>(widget.layout());
        if (!box)
            return widget.sizeHint()
                .expandedTo(widget.minimumSizeHint())
                .expandedTo(widget.minimumSize());
        const bool horizontal = box->direction() == QBoxLayout::LeftToRight
            || box->direction() == QBoxLayout::RightToLeft;
        QSize total(0, 0);
        int count = 0;
        for (int i = 0; i < box->count(); ++i) {
            auto* child = box->itemAt(i)->widget();
            if (!child || child->isHidden())
                continue;
            QSize size = child->minimumSizeHint();
            if (child->hasHeightForWidth()) {
                size = size.expandedTo(child->sizeHint());
                size.setHeight(
                    std::max(size.height(), child->heightForWidth(size.width()))
                );
                child->setMinimumSize(size);
            }
            size = size.expandedTo(child->minimumSize());
            const int gap = count++ ? std::max(0, box->spacing()) : 0;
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
        return (total
                + QSize(
                    margins.left() + margins.right(),
                    margins.top() + margins.bottom()
                ))
            .expandedTo(widget.minimumSize());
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
    if (refreshing_ || !home_ || !content_)
        return;
    refreshing_ = true;
    const QPointer<adaptive_surface> guard(this);
    content_->ensurePolished();
    const QSize needed = measured(*content_);
    const bool compact = needed.width() > available_.width()
        || needed.height() > available_.height();
    if (trigger_) {
        trigger_->setMinimumSize(
            presentation_for(*home_).profile == platform_profile::android
                ? QSize(48, 48)
                : QSize(0, 0)
        );
        const auto size = trigger_->sizeHint().boundedTo(available_.size());
        trigger_->resize(size);
        trigger_->move(
            available_.x()
                + std::max(0, (available_.width() - size.width()) / 2),
            available_.y()
                + std::max(0, available_.height() - size.height() - 2)
        );
        trigger_->setVisible(visible_ && (compact || window_));
        trigger_->setEnabled(allowed_);
        trigger_->raise();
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
    if (queued_ || refreshing_)
        return;
    queued_ = true;
    QTimer::singleShot(0, this, [this] {
        queued_ = false;
        refresh();
    });
}

bool adaptive_surface::eventFilter(QObject*, QEvent* event) {
    if (event->type() == QEvent::LayoutRequest
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::PaletteChange
        || event->type() == QEvent::LayoutDirectionChange)
        schedule();
    return false;
}
} // namespace shared_ui::qt
