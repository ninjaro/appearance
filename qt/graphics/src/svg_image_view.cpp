#include "shared_ui/graphics/qt/svg_image_view.hpp"
#include <QCoreApplication>
#include <shared_ui/qt/presentation.hpp>

#include <QEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>

namespace shared_ui::qt {
namespace {
    QRectF fitted_rect(
        const QSizeF& image, const QRectF& area, Qt::AspectRatioMode fit,
        Qt::Alignment alignment
    ) {
        const auto size = image.scaled(area.size(), fit);
        const auto x = alignment.testFlag(Qt::AlignRight)
            ? area.right() - size.width()
            : alignment.testFlag(Qt::AlignHCenter)
            ? area.center().x() - size.width() / 2
            : area.left();
        const auto y = alignment.testFlag(Qt::AlignBottom)
            ? area.bottom() - size.height()
            : alignment.testFlag(Qt::AlignVCenter)
            ? area.center().y() - size.height() / 2
            : area.top();
        return { QPointF(x, y), size };
    }
}

bool raster_image_covers(
    const QImage& image, const QSize& logical_size, qreal dpr
) {
    const auto physical = raster_physical_size(logical_size, dpr);
    return !image.isNull() && !physical.isEmpty()
        && rasterflow::satisfies(
            { image.width(), image.height() },
            { physical.width(), physical.height() }
        );
}

QPixmap
raster_image_pixmap(const QImage& image, const QSize& logical_size, qreal dpr) {
    if (!raster_image_covers(image, logical_size, dpr))
        return {};
    auto pixmap = QPixmap::fromImage(image).scaled(
        raster_physical_size(logical_size, dpr), Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );
    pixmap.setDevicePixelRatio(dpr);
    return pixmap;
}

void paint_raster_image(
    QPainter& painter, const QImage& image, const QRectF& area,
    Qt::AspectRatioMode fit, Qt::Alignment alignment
) {
    if (!image.isNull() && !area.isEmpty())
        painter.drawImage(
            fitted_rect(image.size(), area, fit, alignment), image
        );
}

svg_image_view::svg_image_view(
    rasterflow::qt::image_service& service, QWidget* parent
)
    : QWidget(parent)
    , binding_(service) {
    binding_.set_active(false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName(
        QCoreApplication::translate(
            "shared_ui::qt::svg_image_view", "SVG image"
        )
    );
    connect(
        &binding_, &raster_image_binding::changed, this,
        &svg_image_view::refresh
    );
    sync_geometry();
    refresh();
}

void svg_image_view::set_source(
    const rasterflow::qt::source_handle& source, const QString& element_id,
    const QRectF& viewport
) {
    auto target = binding_.target();
    target.source = source;
    target.element_id = element_id;
    target.viewport = viewport;
    binding_.set_target(target);
}

void svg_image_view::set_fit(Qt::AspectRatioMode mode) {
    fit_ = mode;
    update();
}

void svg_image_view::set_alignment(Qt::Alignment alignment) {
    alignment_ = alignment;
    update();
}

void svg_image_view::set_placeholder(const QPixmap& placeholder) {
    placeholder_ = placeholder;
    update();
}

void svg_image_view::sync_geometry() {
    auto target = binding_.target();
    target.logical_size = contentsRect().size();
    target.device_pixel_ratio = devicePixelRatioF();
    binding_.set_target(target);
}

bool svg_image_view::event(QEvent* event) {
    const QPointer<svg_image_view> lifetime(this);
    const auto result = QWidget::event(event);
    if (!lifetime)
        return result;
    if (event->type() == QEvent::Show) {
        sync_geometry();
        if (lifetime)
            binding_.set_active(true);
    } else if (event->type() == QEvent::Hide) {
        binding_.set_active(false);
    } else if (
        event->type() == QEvent::Resize
        || event->type() == QEvent::DevicePixelRatioChange
        || event->type() == QEvent::ContentsRectChange
    ) {
        sync_geometry();
    } else if (
        event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::LayoutDirectionChange
    ) {
        update();
    }
    return result;
}

void svg_image_view::refresh() {
    const auto status = binding_.status();
    QString description = status.reason;
    if (description.isEmpty()) {
        switch (status.state) {
        case rasterflow::qt::image_state::withdrawn:
            description = QCoreApplication::translate(
                "shared_ui::qt::svg_image_view", "No image requested"
            );
            break;
        case rasterflow::qt::image_state::ready:
            description = QCoreApplication::translate(
                "shared_ui::qt::svg_image_view", "Image ready"
            );
            break;
        case rasterflow::qt::image_state::missing:
            description = QCoreApplication::translate(
                "shared_ui::qt::svg_image_view", "Image element missing"
            );
            break;
        case rasterflow::qt::image_state::failed:
            description = QCoreApplication::translate(
                "shared_ui::qt::svg_image_view", "Image failed"
            );
            break;
        default:
            description = QCoreApplication::translate(
                "shared_ui::qt::svg_image_view", "Loading image"
            );
            break;
        }
    }
    setAccessibleDescription(description);
    update();
}

void svg_image_view::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    QStyleOption option;
    option.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);
    const auto area = QRectF(contentsRect());
    painter.setClipRect(area);
    const auto alignment
        = QStyle::visualAlignment(layoutDirection(), alignment_);
    const auto image = binding_.image();
    if (!image.isNull()) {
        paint_raster_image(painter, image, area, fit_, alignment);
    } else if (!placeholder_.isNull()) {
        painter.drawPixmap(
            fitted_rect(
                placeholder_.deviceIndependentSize(), area, fit_, alignment
            ),
            placeholder_, placeholder_.rect()
        );
    } else {
        const auto tokens = material_for(*this);
        const auto state = binding_.status().state;
        painter.setPen(
            state == rasterflow::qt::image_state::failed
                    || state == rasterflow::qt::image_state::missing
                ? tokens.negative
                : tokens.muted
        );
        painter.drawText(
            area, Qt::AlignCenter | Qt::TextWordWrap, accessibleDescription()
        );
    }
}
} // namespace shared_ui::qt
