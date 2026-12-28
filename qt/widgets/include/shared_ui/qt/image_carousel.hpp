#ifndef SHARED_UI_QT_IMAGE_CAROUSEL_HPP
#define SHARED_UI_QT_IMAGE_CAROUSEL_HPP

#include <QHash>
#include <QPixmap>
#include <QWidget>

#include <functional>

class QHBoxLayout;
class QLabel;
class QToolButton;

namespace shared_ui::qt {
/// Circular image presentation. The host owns source identity, asynchronous
/// requests and full-resolution images. This widget retains only display
/// pixmaps for the visible window and, optionally, its two neighbours.
/// All APIs and callbacks run on the GUI thread. Inherits the enclosing
/// presentation scope; apply_presentation can give it an independent scope.
class image_carousel final : public QWidget {
    Q_OBJECT
public:
    explicit image_carousel(QWidget* parent = nullptr);

    /// Supplied originals are retained because there is no provider to reload.
    void set_images(const QVector<QPixmap>& images);
    // Replacement resets navigation and invalidates every display pixmap.
    // Size is logical pixels; use devicePixelRatioF() for physical demand and
    // return a DPR-tagged pixmap. Null means not ready; call refresh_images
    // when asynchronous results arrive. Never deliver an obsolete source.
    void set_image_provider(
        int count, std::function<QPixmap(int, const QSize&)> provider
    );
    void
    set_item_accessible_name_provider(std::function<QString(int)> provider);
    void set_visible_count(int count);
    void set_visible_range(int min_count, int max_count);
    /// Supplies the aspect ratio; width adapts to the available space.
    void set_item_size(const QSize& size);
    void set_minimum_item_width(int width);
    void set_item_spacing(int spacing);
    void set_prefetch_adjacent(bool enabled);
    void refresh_images();
    /// Logical windows remain queryable while hidden. demand_changed also
    /// fires on hide/show; the host withdraws demand when !isVisible().
    /// Requested indices are unique and include optional adjacent items.
    [[nodiscard]] QVector<int> requested_item_indices() const;
    [[nodiscard]] QVector<int> visible_item_indices() const;
    [[nodiscard]] QSize requested_item_size() const;

signals:
    /// Emitted only after the new count and dimensions are both settled.
    void demand_changed();

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void show_previous();
    void show_next();
    void rebuild_labels();
    void update_item_layout();
    bool update_visible_count();
    bool update_item_dimensions();
    void refresh_view();
    void clear_cached_images();
    void prune_cache();

    QVector<QPixmap> supplied_images_;
    QHash<int, QPixmap> cached_images;
    std::function<QPixmap(int, const QSize&)> image_provider;
    std::function<QString(int)> item_accessible_name_provider;
    QVector<QLabel*> item_labels;
    quint64 revision_ = 0;
    int first_index = 0;
    int visible_count_value = 5;
    int min_visible_count_value = 3;
    int max_visible_count_value = 5;
    int total_items_value = 0;
    int min_item_width_value = 88;
    int item_spacing_value = 0;
    bool prefetch_adjacent = true;
    double item_aspect_ratio = 1.0;
    QSize base_item_size;
    QSize item_size;
    QToolButton* previous_button;
    QToolButton* next_button;
    QWidget* items_container;
    QHBoxLayout* items_layout;
};
} // namespace shared_ui::qt

#endif
