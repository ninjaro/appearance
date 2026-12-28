#include "shared_ui/graphics/qt/raster_image_binding.hpp"

#include <QCoreApplication>
#include <QThread>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace shared_ui::qt {
QSize raster_physical_size(const QSize& logical, qreal dpr) {
    if (!std::isfinite(dpr) || dpr <= 0)
        throw std::invalid_argument("invalid image device pixel ratio");
    if (logical.isEmpty())
        return {};
    const auto width = std::ceil(logical.width() * dpr);
    const auto height = std::ceil(logical.height() * dpr);
    if (!std::isfinite(width) || !std::isfinite(height)
        || width > std::numeric_limits<int>::max()
        || height > std::numeric_limits<int>::max())
        throw std::invalid_argument(
            "image dimensions exceed physical pixel range"
        );
    return { static_cast<int>(width), static_cast<int>(height) };
}

namespace {
    void require_owner_thread(const QObject& object) {
        if (object.thread() != QThread::currentThread())
            throw std::logic_error("image binding requires its owner thread");
    }

    bool known_missing(const rasterflow::qt::image_request& request) {
        return request.source.is_inspected(request.element_id)
            && !request.source.contains(request.element_id);
    }

    // A retired service cannot validate admission. Still reject malformed
    // retained geometry, using its public size rules and immutable metadata.
    void
    validate_retained_geometry(const rasterflow::qt::image_request& request) {
        (void)rasterflow::normalized_size(
            request.physical_size.width(), request.physical_size.height(), 1
        );
        const auto& viewport = request.viewport;
        if (!viewport.isNull()
            && (viewport.isEmpty() || !std::isfinite(viewport.x())
                || !std::isfinite(viewport.y())
                || !std::isfinite(viewport.width())
                || !std::isfinite(viewport.height())))
            throw std::invalid_argument("invalid source viewport");
        if (request.source.is_inspected(request.element_id)
            && request.source.contains(request.element_id)) {
            const auto bounds = viewport.isNull()
                ? request.source.bounds(request.element_id)
                : viewport;
            (void)rasterflow::normalized_size(
                request.physical_size.width(), request.physical_size.height(),
                bounds.height() / bounds.width()
            );
        }
    }

    rasterflow::qt::metadata_request
    metadata_for(const rasterflow::qt::image_request& request) {
        return { .source = request.source,
                 .element_id = request.element_id,
                 .operation = rasterflow::job_operation::inspect_element,
                 .required = request.required,
                 .priority = request.priority,
                 .deadline_us = request.deadline_us,
                 .expected_use_us = request.expected_use_us };
    }

    rasterflow::qt::image_request
    request_for(const raster_image_target& target) {
        return { .source = target.source,
                 .element_id = target.element_id,
                 .physical_size = raster_physical_size(
                     target.logical_size, target.device_pixel_ratio
                 ),
                 .required = true,
                 .priority = target.priority,
                 .deadline_us = target.deadline_us,
                 .viewport = target.viewport,
                 .expected_use_us = target.expected_use_us };
    }
}

raster_image_binding::raster_image_binding(
    rasterflow::qt::image_service& service, QObject* parent
)
    : QObject(parent)
    , service_(&service)
    , consumer_(nullptr) {
    require_owner_thread(service);
    require_owner_thread(*this);
    consumer_ = service.create_consumer(this);
    connect(
        consumer_, &rasterflow::qt::image_consumer::images_changed, this,
        &raster_image_binding::changed
    );
    connect(&service, &QObject::destroyed, this, [this] {
        service_ = nullptr;
        emit changed();
    });
}

void raster_image_binding::set_target(const raster_image_target& target) {
    require_owner_thread(*this);
    const auto request = request_for(target);
    if (request.source.is_valid() && !request.physical_size.isEmpty())
        (void)request.resource();
    if (target_ == target)
        return;
    const auto previous_target = target_;
    const auto previous_request = request_;
    const QPointer<raster_image_binding> lifetime(this);
    const auto revision = revision_ + 1;
    target_ = target;
    request_ = request;
    try {
        submit();
    } catch (...) {
        if (lifetime && revision_ == revision) {
            target_ = previous_target;
            request_ = previous_request;
        }
        throw;
    }
}

void raster_image_binding::set_prefetch(
    std::vector<rasterflow::qt::image_request> requests
) {
    require_owner_thread(*this);
    for (const auto& request : requests) {
        if (request.required || !request.source.is_valid()
            || request.physical_size.isEmpty())
            throw std::invalid_argument(
                "prefetch requires explicit speculative image requests"
            );
        (void)request.resource();
    }
    if (prefetch_ == requests)
        return;
    auto previous = std::exchange(prefetch_, std::move(requests));
    const QPointer<raster_image_binding> lifetime(this);
    const auto revision = revision_ + 1;
    try {
        submit();
    } catch (...) {
        if (lifetime && revision_ == revision)
            prefetch_ = std::move(previous);
        throw;
    }
}

void raster_image_binding::set_active(bool active) {
    require_owner_thread(*this);
    if (active_ == active)
        return;
    const auto previous = active_;
    const QPointer<raster_image_binding> lifetime(this);
    const auto revision = revision_ + 1;
    active_ = active;
    try {
        submit();
    } catch (...) {
        if (lifetime && revision_ == revision)
            active_ = previous;
        throw;
    }
}

void raster_image_binding::submit() {
    const QPointer<raster_image_binding> lifetime(this);
    const auto revision = ++revision_;
    std::vector<rasterflow::qt::image_request> desired;
    std::vector<rasterflow::qt::metadata_request> inspections;
    const auto append = [&](const rasterflow::qt::image_request& request) {
        // Native raster submission rejects already-known missing elements.
        // Keep explicit metadata intent instead: resize/reopen remains an
        // honest Missing state and cannot request a whole-document fallback.
        if (known_missing(request))
            inspections.push_back(metadata_for(request));
        else
            desired.push_back(request);
    };
    if (service_ && active_) {
        if (request_.source.is_valid() && !request_.physical_size.isEmpty())
            append(request_);
        for (const auto& request : prefetch_)
            append(request);
    }
    if (service_)
        consumer_->replace_desired(std::move(desired), std::move(inspections));
    else if (active_) {
        if (request_.source.is_valid() && !request_.physical_size.isEmpty())
            validate_retained_geometry(request_);
        for (const auto& request : prefetch_)
            validate_retained_geometry(request);
    }
    if (lifetime && revision == revision_)
        emit changed();
}

QImage raster_image_binding::image() const {
    require_owner_thread(*this);
    if (!service_ || !active_ || !request_.source.is_valid()
        || request_.physical_size.isEmpty())
        return {};
    return consumer_->image_for(request_);
}

rasterflow::qt::image_status raster_image_binding::status() const {
    require_owner_thread(*this);
    if (!service_)
        return { rasterflow::qt::image_state::failed,
                 rasterflow::admission_constraint::none,
                 QCoreApplication::translate(
                     "shared_ui::qt::raster_image_binding",
                     "Image service unavailable"
                 ) };
    if (!active_ || !request_.source.is_valid()
        || request_.physical_size.isEmpty())
        return {};
    auto current = consumer_->status_for(request_);
    if (current.state == rasterflow::qt::image_state::withdrawn
        && known_missing(request_))
        return consumer_->status_for(metadata_for(request_));
    return current;
}

QSize raster_image_binding::requested_physical_size() const {
    require_owner_thread(*this);
    return request_.physical_size;
}
} // namespace shared_ui::qt
