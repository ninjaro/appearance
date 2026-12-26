#include "shared_ui/qt/flow_layout.hpp"

#include <QStyle>
#include <QWidget>

#include <algorithm>

namespace shared_ui::qt {
flow_layout::flow_layout(
    QWidget* parent, const int h_spacing, const int v_spacing
)
    : QLayout(parent)
    , h_spacing_(h_spacing)
    , v_spacing_(v_spacing) {
    setContentsMargins(0, 0, 0, 0);
}

flow_layout::~flow_layout() {
    while (QLayoutItem* item = takeAt(0))
        delete item;
}

void flow_layout::addItem(QLayoutItem* item) { items_.append(item); }

int flow_layout::count() const { return static_cast<int>(items_.size()); }

QLayoutItem* flow_layout::itemAt(const int index) const {
    return items_.value(index);
}

QLayoutItem* flow_layout::takeAt(const int index) {
    if (index < 0 || index >= items_.size())
        return nullptr;
    return items_.takeAt(index);
}

Qt::Orientations flow_layout::expandingDirections() const { return {}; }

int flow_layout::heightForWidth(const int width) const {
    return arrange(QRect(0, 0, width, 0), false);
}

QSize flow_layout::minimumSize() const {
    QSize size;
    for (const QLayoutItem* item : items_)
        size = size.expandedTo(item->minimumSize());
    const QMargins m = contentsMargins();
    return size + QSize(m.left() + m.right(), m.top() + m.bottom());
}

QSize flow_layout::sizeHint() const {
    int width = 0;
    int height = 0;
    for (const QLayoutItem* item : items_) {
        const QSize hint = item->sizeHint();
        width += hint.width() + (width ? h_spacing_ : 0);
        height = std::max(height, hint.height());
    }
    const QMargins m = contentsMargins();
    return { width + m.left() + m.right(), height + m.top() + m.bottom() };
}

void flow_layout::setGeometry(const QRect& rect) {
    QLayout::setGeometry(rect);
    (void)arrange(rect, true);
}

void flow_layout::clear() {
    while (QLayoutItem* item = takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

int flow_layout::arrange(const QRect& rect, const bool apply) const {
    const QRect area = rect.marginsRemoved(contentsMargins());
    const Qt::LayoutDirection direction
        = parentWidget() ? parentWidget()->layoutDirection() : Qt::LeftToRight;
    int x = area.x();
    int y = area.y();
    int row = 0;
    for (QLayoutItem* item : items_) {
        if (item->isEmpty())
            continue;
        const QSize hint = item->sizeHint().boundedTo(
            QSize(std::max(1, area.width()), QWIDGETSIZE_MAX)
        );
        if (x > area.x() && x + hint.width() > area.right() + 1) {
            x = area.x();
            y += row + v_spacing_;
            row = 0;
        }
        if (apply)
            item->setGeometry(
                QStyle::visualRect(direction, area, QRect(QPoint(x, y), hint))
            );
        x += hint.width() + h_spacing_;
        row = std::max(row, hint.height());
    }
    return y + row - rect.y() + contentsMargins().bottom();
}
} // namespace shared_ui::qt
