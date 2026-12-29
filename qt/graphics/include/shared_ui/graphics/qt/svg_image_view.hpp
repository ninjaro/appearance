#ifndef SHARED_UI_GRAPHICS_QT_SVG_IMAGE_VIEW_HPP
#define SHARED_UI_GRAPHICS_QT_SVG_IMAGE_VIEW_HPP

#include "shared_ui/graphics/qt/raster_image_binding.hpp"
#include <QPixmap>
#include <QWidget>

class QPainter;

namespace shared_ui::qt {
/// Strict Rasterflow coverage of the fitted physical display. Never authorizes
/// an undersized image as a quality fallback.
[[nodiscard]] bool
raster_image_covers(const QImage& image, const QSize& logical_size, qreal dpr);
/// Display-sized, DPR-tagged pixmap for an existing Qt image provider. Owns no
/// cache; callers keep only their existing visible presentation resources.
[[nodiscard]] QPixmap
raster_image_pixmap(const QImage& image, const QSize& logical_size, qreal dpr);

/// Generic fit/alignment for hosts that paint inside an existing canvas.
void paint_raster_image(
    QPainter& painter, const QImage& image, const QRectF& area,
    Qt::AspectRatioMode fit = Qt::KeepAspectRatio,
    Qt::Alignment alignment = Qt::AlignCenter
);

/// Displays only the binding's current strict-coverage image. No source
/// loading, renderer, QPixmap conversion or retained raster cache. Inherits
/// scoped Appearance palette/material; host placeholders and semantic names are
/// optional.
class svg_image_view final : public QWidget {
    Q_OBJECT
public:
    explicit svg_image_view(
        rasterflow::qt::image_service& service, QWidget* parent = nullptr
    );

    void set_source(
        const rasterflow::qt::source_handle& source,
        const QString& element_id = {}, const QRectF& viewport = {}
    );

    /// The view owns active/visible state and logical size/DPR; hosts set
    /// source, element, viewport, priority/deadline and explicit speculative
    /// demand here.
    [[nodiscard]] raster_image_binding& binding() { return binding_; }

    [[nodiscard]] const raster_image_binding& binding() const {
        return binding_;
    }

    void set_fit(Qt::AspectRatioMode mode);
    void set_alignment(Qt::Alignment alignment);
    void set_placeholder(const QPixmap& placeholder);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void sync_geometry();
    void refresh();
    raster_image_binding binding_;
    Qt::AspectRatioMode fit_ = Qt::KeepAspectRatio;
    Qt::Alignment alignment_ = Qt::AlignCenter;
    QPixmap placeholder_;
};
} // namespace shared_ui::qt

#endif
