#ifndef SHARED_UI_GRAPHICS_QT_RASTER_IMAGE_BINDING_HPP
#define SHARED_UI_GRAPHICS_QT_RASTER_IMAGE_BINDING_HPP

#include <rasterflow/qt/image_service.hpp>

namespace shared_ui::qt {
/// Checked logical-to-physical demand shared by bindings and custom canvases.
[[nodiscard]] QSize raster_physical_size(const QSize& logical, qreal dpr);

struct raster_image_target {
    rasterflow::qt::source_handle source;
    QString element_id;
    QRectF viewport;
    QSize logical_size;
    qreal device_pixel_ratio = 1.0;
    int priority = 0;
    std::optional<std::int64_t> deadline_us {};
    std::optional<std::int64_t> expected_use_us {};
    bool operator==(const raster_image_target&) const = default;
};

/// Owner-thread subscription to an EXTERNAL service. Acquires no source, owns
/// no worker/scheduler or image cache. image() borrows strict-coverage pixels
/// from Rasterflow; an insufficient cached master is never a quality fallback.
class raster_image_binding final : public QObject {
    Q_OBJECT
public:
    explicit raster_image_binding(
        rasterflow::qt::image_service& service, QObject* parent = nullptr
    );
    void set_target(const raster_image_target& target);

    [[nodiscard]] const raster_image_target& target() const { return target_; }

    /// Empty size/source withdraws the primary request. Speculative requests
    /// are explicit, physical-pixel Rasterflow requests and must be !required.
    void set_prefetch(std::vector<rasterflow::qt::image_request> requests);
    void set_active(bool active);

    [[nodiscard]] bool is_active() const { return active_; }

    [[nodiscard]] QImage image() const;
    [[nodiscard]] rasterflow::qt::image_status status() const;
    [[nodiscard]] QSize requested_physical_size() const;

signals:
    /// Current pixels OR status changed, including failure and service death.
    /// Read the current target only; this is never an old-result delivery.
    void changed();

private:
    void submit();
    QPointer<rasterflow::qt::image_service> service_;
    rasterflow::qt::image_consumer* consumer_;
    raster_image_target target_;
    rasterflow::qt::image_request request_;
    std::vector<rasterflow::qt::image_request> prefetch_;
    bool active_ = true;
    quint64 revision_ = 0;
};
} // namespace shared_ui::qt

#endif
