#include "shared_ui/qt/editor_panel.hpp"
#include "shared_ui/qt/adaptive_surface.hpp"
#include <QStyle>

#include "shared_ui/qt/material.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QAbstractButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

namespace shared_ui::qt {
editor_panel::editor_panel(QWidget* parent)
    : QFrame(parent)
    , home_(parent)
    , column_(new QVBoxLayout(this))
    , header_(new QFrame(this))
    , heading_(new QLabel(header_))
    , close_(new QToolButton(header_))
    , buttons_(new QDialogButtonBox(
          QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this
      ))
    , native_margins_(column_->contentsMargins())
    , native_spacing_(column_->spacing()) {
    set_presentation_role(*this, QStringLiteral("panel"));
    heading_->setTextFormat(Qt::PlainText);
    auto* row = new QHBoxLayout(header_);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(heading_, 1);
    row->addWidget(close_);
    close_->setAccessibleName(tr("Cancel"));
    close_->setToolTip(tr("Discard these changes"));
    close_->setIcon(
        close_->style()->standardIcon(QStyle::SP_TitleBarCloseButton)
    );
    close_->setIconSize(QSize(15, 15));
    close_->setAutoRaise(true);
    set_presentation_role(*close_, QStringLiteral("close"));
    column_->addWidget(header_);
    column_->addWidget(buttons_);
    connect(
        buttons_, &QDialogButtonBox::accepted, this,
        &editor_panel::accept_requested
    );
    connect(
        buttons_, &QDialogButtonBox::rejected, this,
        &editor_panel::cancel_requested
    );
    connect(
        close_, &QToolButton::clicked, this, &editor_panel::cancel_requested
    );
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escape->setContext(Qt::WidgetWithChildrenShortcut);
    connect(
        escape, &QShortcut::activated, this, &editor_panel::cancel_requested
    );
    set_header_style(editor_header::plain);
}

void editor_panel::set_heading(const QString& text, const QString& help) {
    heading_->setText(text);
    heading_->setToolTip(help);
    updateGeometry();
}

void editor_panel::set_header_style(const editor_header style) {
    const bool closable = style == editor_header::closable;
    close_->setVisible(closable);
    heading_->setWordWrap(!closable);
    set_presentation_role(
        *heading_, closable ? QStringLiteral("caption") : QString()
    );
    set_presentation_role(
        *header_, closable ? QStringLiteral("section-header") : QString()
    );
    header_->layout()->setContentsMargins(0, 0, 0, closable ? 8 : 0);
    column_->setContentsMargins(closable ? QMargins() : native_margins_);
    column_->setSpacing(closable ? 10 : native_spacing_);
    updateGeometry();
}

void editor_panel::set_content(QWidget* content) {
    if (content_ == content)
        return;
    if (content_) {
        if (scroll_) {
            (void)scroll_->takeWidget();
            content_->setParent(
                this
            ); // retain ownership until deferred deletion
        } else
            column_->removeWidget(content_);
        content_->hide();
        content_->deleteLater();
    }
    content_ = content;
    if (content) {
        if (scroll_)
            scroll_->setWidget(content);
        else
            column_->insertWidget(1, content);
        // Fields are created by the host after our footer. Keep their own
        // focus chain intact, then append the footer in its native Qt order.
        QList<QWidget*> footer;
        for (auto* at = buttons_->nextInFocusChain(); at != buttons_;
             at = at->nextInFocusChain())
            if (buttons_->isAncestorOf(at) && at->focusPolicy() != Qt::NoFocus)
                footer.append(at);
        QWidget* tail = nullptr;
        auto* at = content;
        do {
            if ((at == content || content->isAncestorOf(at))
                && at->focusPolicy() != Qt::NoFocus)
                tail = at;
            at = at->nextInFocusChain();
        } while (at != content);
        for (auto* button : footer) {
            if (tail)
                QWidget::setTabOrder(tail, button);
            tail = button;
        }
    }
}

void editor_panel::set_scrollable(bool enabled) {
    if (enabled == (scroll_ != nullptr))
        return;
    const QPointer<QWidget> focus = focusWidget();
    if (enabled) {
        if (content_)
            column_->removeWidget(content_);
        scroll_ = new QScrollArea(this);
        scroll_->setFrameShape(QFrame::NoFrame);
        scroll_->setWidgetResizable(true);
        column_->insertWidget(1, scroll_, 1);
        if (content_)
            scroll_->setWidget(content_);
    } else {
        auto* old = scroll_;
        scroll_ = nullptr;
        if (content_) {
            (void)old->takeWidget();
            column_->insertWidget(1, content_);
            content_->show();
        }
        delete old;
    }
    if (focus)
        focus->setFocus(Qt::OtherFocusReason);
}

editor_panel::~editor_panel() { delete hosting_.data(); }

QDialog* editor_panel::detached_window() const {
    return hosting_ ? hosting_->window() : nullptr;
}

void editor_panel::place_in(
    const QRect& available, const Qt::Alignment alignment
) {
    if (!hosting_) {
        hosting_ = new adaptive_surface(
            home_ ? *home_ : *this, *this, surface_overflow::window
        );
        connect(
            hosting_, &adaptive_surface::opened, this, &editor_panel::detached
        );
        connect(
            hosting_, &adaptive_surface::closed, this,
            &editor_panel::cancel_requested
        );
    }
    hosting_->set_window_title(windowTitle());
    hosting_->set_preferred_focus(focusWidget());
    hosting_->place_in(available, true, true, alignment);
}

void editor_panel::dismiss() {
    if (hosting_)
        hosting_->dismiss();
    hide();
}
} // namespace shared_ui::qt

namespace shared_ui::qt {
void editor_panel::restyle() {
    auto controls = buttons_->buttons();
    for (auto* box : findChildren<QDialogButtonBox*>())
        if (box != buttons_)
            controls.append(box->buttons());
    controls.append(close_);
    for (auto* control : controls) {
        const bool touch
            = presentation_for(*control).profile == platform_profile::android;
        constexpr auto key = "appearance_editor_native_min_height";
        auto native = control->property(key);
        if (touch) {
            if (!native.isValid()) {
                native = control->minimumHeight();
                control->setProperty(key, native);
            }
            control->setMinimumHeight(std::max(48, native.toInt()));
        } else if (native.isValid()) {
            control->setMinimumHeight(native.toInt());
            control->setProperty(key, QVariant());
        }
    }
}

bool editor_panel::event(QEvent* event) {
    const QPointer<editor_panel> guard(this);
    const bool accepted = QFrame::event(event);
    if (guard
        && (event->type() == QEvent::Show || event->type() == QEvent::Polish
            || event->type() == QEvent::LayoutRequest))
        restyle();
    return accepted;
}
} // namespace shared_ui::qt
