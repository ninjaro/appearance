#include "shared_ui/qt/editor_panel.hpp"

#include "shared_ui/qt/material.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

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
        QIcon(material_resource_path(QStringLiteral("brand/kit_close.svg")))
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
        column_->removeWidget(content_);
        content_->hide();
        content_->deleteLater();
    }
    content_ = content;
    if (content) {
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

QDialog* editor_panel::detached_window() const { return window_; }

void editor_panel::place_in(
    const QRect& available, const Qt::Alignment alignment
) {
    if (window_)
        return;
    ensurePolished();
    const QSize needed = sizeHint().expandedTo(minimumSizeHint());
    if (needed.width() > available.width()
        || needed.height() > available.height()) {
        QPointer<QWidget> focused = focusWidget();
        auto* window = new QDialog(home_);
        window_ = window;
        window->setWindowTitle(windowTitle());
        auto* layout = new QVBoxLayout(window);
        layout->addWidget(this);
        connect(
            window, &QDialog::rejected, this, &editor_panel::cancel_requested
        );
        // Also reclaim an unparented window if its panel is deleted directly.
        // deleteLater is safe when destruction comes from that same window.
        connect(this, &QObject::destroyed, window, &QObject::deleteLater);
        const QPointer<editor_panel> lifetime(this);
        emit detached(window);
        if (!lifetime || !window_)
            return;
        show();
        if (!lifetime || !window_)
            return;
        window->show();
        if (focused)
            focused->setFocus(Qt::OtherFocusReason);
        return;
    }
    setGeometry(
        QStyle::alignedRect(layoutDirection(), alignment, needed, available)
    );
    show();
    raise();
}

void editor_panel::dismiss() {
    const QPointer<QDialog> window = window_;
    window_ = nullptr;
    if (window)
        disconnect(window, nullptr, this, nullptr);
    hide();
    if (window) {
        window->close();
        if (window)
            window->deleteLater();
    }
}
} // namespace shared_ui::qt
