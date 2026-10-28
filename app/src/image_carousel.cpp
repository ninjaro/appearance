#include "shared_ui/qt/image_carousel.hpp"
#include <QPointer>

#include <QAccessible>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QResizeEvent>
#include <QShowEvent>
#include <QStyle>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <utility>

namespace shared_ui::qt {

image_carousel::image_carousel(QWidget* parent)
    : QWidget(parent)
    , previous_button(new QToolButton(this))
    , next_button(new QToolButton(this))
    , items_container(new QWidget(this))
    , items_layout(new QHBoxLayout(items_container)) {
    auto layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    previous_button->setArrowType(
        isRightToLeft() ? Qt::RightArrow : Qt::LeftArrow
    );
    previous_button->setAutoRaise(true);
    previous_button->setFocusPolicy(Qt::StrongFocus);
    previous_button->installEventFilter(this);
    previous_button->setEnabled(false);
    previous_button->setObjectName(QStringLiteral("carousel_previous_button"));
    previous_button->setAccessibleName(tr("Previous images"));
    previous_button->setAccessibleDescription(tr("Show the previous images"));
    previous_button->setToolTip(tr("Previous images"));
    layout->addWidget(previous_button);

    items_layout->setContentsMargins(0, 0, 0, 0);
    items_layout->setSpacing(item_spacing_value);
    items_container->setAccessibleName(tr("Image previews"));
    layout->addWidget(items_container, 1);

    next_button->setArrowType(isRightToLeft() ? Qt::LeftArrow : Qt::RightArrow);
    next_button->setAutoRaise(true);
    next_button->setFocusPolicy(Qt::StrongFocus);
    next_button->installEventFilter(this);
    next_button->setEnabled(false);
    next_button->setObjectName(QStringLiteral("carousel_next_button"));
    next_button->setAccessibleName(tr("Next images"));
    next_button->setAccessibleDescription(tr("Show the next images"));
    next_button->setToolTip(tr("Next images"));
    layout->addWidget(next_button);

    QObject::connect(
        previous_button, &QToolButton::clicked, this,
        &image_carousel::show_previous
    );
    QObject::connect(
        next_button, &QToolButton::clicked, this, &image_carousel::show_next
    );

    rebuild_labels();
    refresh_view();
}

void image_carousel::set_images(const QVector<QPixmap>& images) {
    supplied_images_ = images;
    cached_images.clear();
    image_provider = {};
    total_items_value = static_cast<int>(supplied_images_.size());
    first_index = 0;
    refresh_view();
}

void image_carousel::set_image_provider(
    int count, std::function<QPixmap(int, const QSize&)> provider
) {
    total_items_value = std::max(0, count);
    image_provider = std::move(provider);
    cached_images.clear();
    supplied_images_.clear();
    first_index = 0;
    refresh_view();
}

void image_carousel::set_item_accessible_name_provider(
    std::function<QString(int)> provider
) {
    item_accessible_name_provider = std::move(provider);
    refresh_view();
}

void image_carousel::set_visible_count(int count) {
    if (count < 1) {
        count = 1;
    }
    set_visible_range(count, count);
}

void image_carousel::set_visible_range(int min_count, int max_count) {
    min_count = std::max(1, min_count);
    max_count = std::max(1, max_count);
    if (max_count < min_count) {
        std::swap(min_count, max_count);
    }
    min_visible_count_value = min_count;
    max_visible_count_value = max_count;
    update_item_layout();
}

void image_carousel::set_item_size(const QSize& size) {
    if (base_item_size == size) {
        return;
    }
    base_item_size = size;
    if (base_item_size.isValid() && base_item_size.width() > 0) {
        item_aspect_ratio = static_cast<double>(base_item_size.height())
            / static_cast<double>(base_item_size.width());
    }
    if (update_item_dimensions()) {
        clear_cached_images();
        refresh_view();
    }
}

void image_carousel::set_minimum_item_width(int width) {
    if (width < 1) {
        width = 1;
    }
    if (min_item_width_value == width) {
        return;
    }
    min_item_width_value = width;
    update_item_layout();
}

void image_carousel::set_item_spacing(int spacing) {
    if (spacing < 0) {
        spacing = 0;
    }
    if (item_spacing_value == spacing) {
        return;
    }
    item_spacing_value = spacing;
    items_layout->setSpacing(item_spacing_value);
    update_item_layout();
}

void image_carousel::set_prefetch_adjacent(bool enabled) {
    if (prefetch_adjacent == enabled) {
        return;
    }
    prefetch_adjacent = enabled;
    ++revision_;
    prune_cache();
    emit demand_changed();
}

QVector<int> image_carousel::requested_item_indices() const {
    if (!image_provider)
        return {};
    auto indices = visible_item_indices();
    if (indices.isEmpty())
        return indices;
    if (prefetch_adjacent) {
        const auto append = [&indices, this](qsizetype index) {
            const int wrapped = static_cast<int>(
                (index + total_items_value) % total_items_value
            );
            if (!indices.contains(wrapped))
                indices.append(wrapped);
        };
        const qsizetype first = first_index;
        append(first - 1);
        append(first + item_labels.size());
    }
    return indices;
}

QVector<int> image_carousel::visible_item_indices() const {
    QVector<int> indices;
    if (total_items_value <= 0)
        return indices;
    const auto append = [&indices, this](qsizetype index) {
        const int wrapped
            = static_cast<int>((index + total_items_value) % total_items_value);
        if (!indices.contains(wrapped))
            indices.append(wrapped);
    };
    const qsizetype first = first_index;
    const int label_count = static_cast<int>(item_labels.size());
    for (int offset = 0; offset < label_count; ++offset)
        append(first + offset);
    return indices;
}

void image_carousel::refresh_images() {
    clear_cached_images();
    refresh_view();
}

void image_carousel::show_previous() {
    if (total_items_value == 0) {
        return;
    }
    const int total_items = total_items_value;
    if (total_items <= 0) {
        return;
    }
    first_index = (first_index - 1 + total_items) % total_items;
    refresh_view();
}

void image_carousel::show_next() {
    if (total_items_value == 0) {
        return;
    }
    const int total_items = total_items_value;
    if (total_items <= 0) {
        return;
    }
    first_index = (first_index + 1) % total_items;
    refresh_view();
}

void image_carousel::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update_item_layout();
}

void image_carousel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    emit demand_changed();
}

void image_carousel::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    emit demand_changed();
}

void image_carousel::rebuild_labels() {
    qDeleteAll(item_labels);
    item_labels.clear();

    for (int i = 0; i < visible_count_value; ++i) {
        auto label = new QLabel(items_container);
        label->setAlignment(Qt::AlignCenter);
        label->setScaledContents(true);
        label->setAccessibleName(tr("Image %1").arg(i + 1));
        if (item_size.isValid()) {
            label->setFixedSize(item_size);
        }
        items_layout->addWidget(label);
        item_labels.push_back(label);
    }
}

void image_carousel::update_item_layout() {
    const bool count_changed = update_visible_count();
    const bool dimensions_changed = update_item_dimensions();
    if (count_changed || dimensions_changed) {
        // Publish demand only after both parts of the geometry are current.
        clear_cached_images();
        refresh_view();
    }
}

bool image_carousel::update_visible_count() {
    const int available_width = items_container->width();
    if (available_width <= 0) {
        return false;
    }
    const int spacing = item_spacing_value;
    const int slot_size = min_item_width_value + spacing;
    int fit_count = slot_size > 0 ? (available_width + spacing) / slot_size
                                  : max_visible_count_value;
    int next_count = std::clamp(
        fit_count, min_visible_count_value, max_visible_count_value
    );
    if (next_count < 1) {
        next_count = 1;
    }
    if (visible_count_value == next_count) {
        return false;
    }
    visible_count_value = next_count;
    rebuild_labels();
    return true;
}

bool image_carousel::update_item_dimensions() {
    if (!base_item_size.isValid()) {
        return false;
    }
    const int available_width = items_container->width();
    if (available_width <= 0 || visible_count_value <= 0) {
        return false;
    }
    const int spacing = item_spacing_value;
    const int total_spacing = spacing * std::max(0, visible_count_value - 1);
    int item_width = (available_width - total_spacing) / visible_count_value;
    if (item_width < min_item_width_value) {
        item_width = min_item_width_value;
    }
    const int item_height = std::max(
        1, static_cast<int>(std::lround(item_width * item_aspect_ratio))
    );
    const QSize next_size(item_width, item_height);
    if (item_size == next_size) {
        return false;
    }
    item_size = next_size;
    for (QLabel* label : item_labels) {
        if (label == nullptr) {
            continue;
        }
        if (item_size.isValid()) {
            label->setFixedSize(item_size);
        } else {
            label->setMinimumSize(QSize(1, 1));
        }
    }
    return true;
}

void image_carousel::clear_cached_images() {
    if (image_provider) {
        cached_images.clear();
    }
}

QSize image_carousel::requested_item_size() const { return item_size; }

void image_carousel::prune_cache() {
    const auto keep = requested_item_indices();
    for (auto it = cached_images.begin(); it != cached_images.end();) {
        if (!keep.contains(it.key()))
            it = cached_images.erase(it);
        else
            ++it;
    }
}

void image_carousel::refresh_view() {
    const QPointer<image_carousel> lifetime(this);
    const auto revision = ++revision_;
    emit demand_changed();
    if (!lifetime || revision_ != revision)
        return;
    prune_cache();
    const int total = total_items_value;
    if (total <= 0) {
        for (auto* label : item_labels) {
            label->clear();
            label->hide();
        }
        previous_button->setEnabled(false);
        next_button->setEnabled(false);
        items_container->setAccessibleDescription(tr("No images"));
        return;
    }
    // Copy callables: a callback may replace itself or destroy the widget.
    const auto provider = image_provider;
    const auto names = item_accessible_name_provider;
    const auto size = item_size;
    const auto requested = requested_item_indices();
    const int label_count = static_cast<int>(item_labels.size());
    for (int i = 0; i < label_count; ++i) {
        const int index = (first_index + i) % total;
        const auto name = names ? names(index).trimmed() : QString();
        if (!lifetime || revision_ != revision)
            return;
        auto pixmap = provider ? cached_images.value(index)
                               : supplied_images_.value(index);
        if (pixmap.isNull() && provider) {
            pixmap = provider(index, size);
            if (!lifetime || revision_ != revision)
                return;
            if (!pixmap.isNull())
                cached_images.insert(index, pixmap);
        }
        auto* label = item_labels[i];
        label->setAccessibleName(
            name.isEmpty() ? tr("Image %1").arg(index + 1) : name
        );
        label->setAccessibleDescription(
            tr("Image %1 of %2").arg(index + 1).arg(total)
        );
        label->setPixmap(pixmap);
        label->show();
    }
    for (const int index : requested) {
        // A null result remains retryable, but don't call a pending visible
        // item twice in one refresh merely because it also borders the window.
        if (visible_item_indices().contains(index)
            || cached_images.contains(index))
            continue;
        const auto pixmap = provider(index, size);
        if (!lifetime || revision_ != revision)
            return;
        if (!pixmap.isNull())
            cached_images.insert(index, pixmap);
    }
    previous_button->setEnabled(total > 1);
    next_button->setEnabled(total > 1);
    items_container->setAccessibleDescription(
        tr("Showing %1 images starting with item %2 of %3")
            .arg(label_count)
            .arg(first_index + 1)
            .arg(total)
    );
    QAccessibleEvent accessibility_event(
        items_container, QAccessible::DescriptionChanged
    );
    QAccessible::updateAccessibility(&accessibility_event);
}

bool image_carousel::event(QEvent* event) {
    const QPointer<image_carousel> lifetime(this);
    const auto result = QWidget::event(event);
    if (!lifetime)
        return result;
    if (event->type() == QEvent::DevicePixelRatioChange) {
        clear_cached_images();
        refresh_view();
    } else if (event->type() == QEvent::LayoutRequest) {
        // Navigation geometry can change with a font/material without an
        // outer resize. QWidget has now activated the current child layout.
        update_item_layout();
    } else if (event->type() == QEvent::LayoutDirectionChange) {
        previous_button->setArrowType(
            isRightToLeft() ? Qt::RightArrow : Qt::LeftArrow
        );
        next_button->setArrowType(
            isRightToLeft() ? Qt::LeftArrow : Qt::RightArrow
        );
    }
    return result;
}

bool image_carousel::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress) {
        const auto* key = dynamic_cast<QKeyEvent*>(event);
        if (key->modifiers() == Qt::NoModifier
            && (key->key() == Qt::Key_Left || key->key() == Qt::Key_Right)) {
            const bool forward
                = (key->key() == Qt::Key_Right) != isRightToLeft();
            if (forward)
                show_next();
            else
                show_previous();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
} // namespace shared_ui::qt
