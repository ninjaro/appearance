#include "include/graphics_tests.hpp"
#include <shared_ui/graphics/qt/svg_image_view.hpp>
#include <shared_ui/qt/presentation.hpp>

#include <QPainter>
#include <QPointer>
#include <QSignalSpy>
#include <QSvgRenderer>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

using rasterflow::qt::image_service;
using rasterflow::qt::image_state;
using rasterflow::qt::source_handle;
using shared_ui::qt::raster_image_binding;
using shared_ui::qt::raster_image_target;
using shared_ui::qt::svg_image_view;

namespace {
const QByteArray artwork
    = "<svg xmlns='http://www.w3.org/2000/svg' width='200' height='100'>"
      "<g id='scene'><rect id='red' width='100' height='100' fill='red'/>"
      "<rect id='green' x='100' width='100' height='100' "
      "fill='lime'/></g></svg>";

source_handle
source_for(image_service& service, const QByteArray& bytes = artwork) {
    return service.register_source(
        bytes, {}, rasterflow::preparation_intent::deferred
    );
}

QColor centre(const QImage& image) {
    return image.pixelColor(image.width() / 2, image.height() / 2);
}

QByteArray slow_artwork() {
    QByteArray bytes = "<svg xmlns='http://www.w3.org/2000/svg' width='100' "
                       "height='100'><g id='red'>";
    for (int i = 0; i < 20000; ++i)
        bytes += "<rect width='100' height='100' fill='red'/>";
    return bytes + "</g></svg>";
}
}

void graphics_tests::initTestCase() {
#ifdef Q_OS_ANDROID
    // Multiple surviving/deleted windows share this one test activity.
    QApplication::setQuitOnLastWindowClosed(false);
#endif
}

void graphics_tests::shared_views_use_one_service_and_one_raster() {
    image_service service;
    const auto source = source_for(service);
    QWidget window;
    svg_image_view first(service, &window), second(service, &window);
    first.setGeometry(0, 0, 100, 100);
    second.setGeometry(100, 0, 100, 100);
    first.set_source(source, "red");
    second.set_source(source, "red");
    QCOMPARE(service.observations().scheduling.completed_jobs, 0U);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(
        !first.binding().image().isNull() && !second.binding().image().isNull()
    );
    QCOMPARE(
        first.binding().image().cacheKey(), second.binding().image().cacheKey()
    );
    QCOMPARE(centre(first.binding().image()), QColor(Qt::red));
    QCOMPARE(service.observations().scheduling.completed_jobs, 1U);
    QCOMPARE(service.observations().catalog_id_visits, 0U);
    QCOMPARE(service.observations().element_records, 1U);
    second.resize(300, 300);
    QVERIFY(second.binding().image().isNull());
    QTRY_VERIFY(!second.binding().image().isNull());
    QVERIFY(
        second.binding().image().width() > 300 * second.devicePixelRatioF()
    );
    QVERIFY(service.observations().scheduling.completed_jobs >= 2U);
}

void graphics_tests::strict_size_and_dpr_reject_insufficient_pixels() {
    image_service service;
    raster_image_binding binding(service);
    raster_image_target target { .source = source_for(service),
                                 .element_id = "red",
                                 .viewport = {},
                                 .logical_size = { 80, 80 } };
    binding.set_target(target);
    QTRY_VERIFY(!binding.image().isNull());
    const auto original = binding.image().cacheKey();
    target.logical_size = { 85, 85 };
    binding.set_target(target);
    QCOMPARE(binding.image().cacheKey(), original);
    target.device_pixel_ratio = 3;
    binding.set_target(target);
    QCOMPARE(binding.requested_physical_size(), QSize(255, 255));
    QVERIFY(binding.image().isNull());
    QTRY_VERIFY(!binding.image().isNull());
    QVERIFY(binding.image().width() > 255);
    target.device_pixel_ratio = 0;
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    QCOMPARE(binding.target().device_pixel_ratio, 3.0);
    target.device_pixel_ratio = std::numeric_limits<qreal>::max();
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    QCOMPARE(binding.target().device_pixel_ratio, 3.0);
    target = binding.target();
    target.logical_size = {};
    binding.set_target(target);
    QCOMPARE(binding.status().state, image_state::withdrawn);
    QVERIFY(binding.image().isNull());
}

void graphics_tests::hide_restore_and_withdraw_one_consumer() {
    image_service service;
    const auto source = source_for(service);
    QWidget window;
    auto first = std::make_unique<svg_image_view>(service, &window);
    svg_image_view second(service, &window);
    first->resize(100, 100);
    second.resize(100, 100);
    first->set_source(source, "red");
    second.set_source(source, "red");
    window.show();
    QTRY_VERIFY(
        !first->binding().image().isNull() && !second.binding().image().isNull()
    );
    const auto key = second.binding().image().cacheKey();
    const auto jobs = service.observations().scheduling.completed_jobs;
    first->hide();
    QCOMPARE(first->binding().status().state, image_state::withdrawn);
    QCOMPARE(second.binding().image().cacheKey(), key);
    first->show();
    QTRY_COMPARE(first->binding().image().cacheKey(), key);
    QCOMPARE(service.observations().scheduling.completed_jobs, jobs);
    first.reset();
    QCOMPARE(service.observations().scheduling.consumers, 1U);
    QCOMPARE(second.binding().image().cacheKey(), key);
}

void graphics_tests::stale_in_flight_source_is_rejected() {
    image_service service(
        nullptr, { 1, 128ULL * 1024 * 1024, 128ULL * 1024 * 1024 }
    );
    raster_image_binding binding(service);
    auto old = source_for(service, slow_artwork());
    auto latest = source_for(service);
    raster_image_target target { .source = old,
                                 .element_id = "red",
                                 .viewport = {},
                                 .logical_size = { 200, 200 } };
    binding.set_target(target);
    QTRY_VERIFY(service.observations().scheduling.running_jobs > 0);
    bool wrong = false;
    connect(&binding, &raster_image_binding::changed, &binding, [&] {
        const auto image = binding.image();
        if (!image.isNull())
            wrong |= centre(image) != QColor(Qt::green);
    });
    target.source = latest;
    target.element_id = "green";
    binding.set_target(target);
    QVERIFY(binding.image().isNull());
    QTRY_VERIFY(!binding.image().isNull());
    QTRY_COMPARE(service.observations().scheduling.running_jobs, 0U);
    QCOMPARE(centre(binding.image()), QColor(Qt::green));
    QVERIFY(!wrong);
}

void graphics_tests::destroyed_binding_retires_in_flight_work() {
    image_service service;
    const auto source = source_for(service, slow_artwork());
    auto binding = std::make_unique<raster_image_binding>(service);
    binding->set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 200, 200 } }
    );
    QTRY_VERIFY(service.observations().scheduling.running_jobs > 0);
    binding.reset();
    QCOMPARE(service.observations().scheduling.consumers, 0U);
    QTRY_COMPARE(service.observations().scheduling.running_jobs, 0U);
    // A new, independent consumer still obtains the same source after
    // retirement.
    raster_image_binding survivor(service);
    survivor.set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 100, 100 } }
    );
    QTRY_VERIFY(!survivor.image().isNull());
}

void graphics_tests::geometry_and_source_callbacks_can_retire_widgets() {
    image_service service;
    const auto source = source_for(service);
    for (int i = 0; i < 5; ++i) {
        auto view = std::make_unique<svg_image_view>(service);
        view->resize(100, 100);
        view->show();
        const QPointer<svg_image_view> lifetime(view.get());
        connect(
            &view->binding(), &raster_image_binding::changed, &service, [&] {
                if (view && !view->binding().image().isNull())
                    view.reset();
            }
        );
        view->set_source(source, "red");
        QTRY_VERIFY(!lifetime);
        // A pending queued notice cannot reach the destroyed widget.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
    }
    QCOMPARE(service.observations().scheduling.consumers, 0U);
}

void graphics_tests::explicit_prefetch_preserves_required_admission() {
    auto limits = rasterflow::scheduler_limits {};
    limits.resident_bytes = 0;
    image_service service(nullptr, limits);
    const auto source = source_for(service);
    raster_image_binding binding(service);
    rasterflow::qt::image_request speculative { .source = source,
                                                .element_id = "green",
                                                .physical_size = { 100, 100 },
                                                .required = false,
                                                .priority = 0,
                                                .deadline_us = {},
                                                .viewport = {} };
    binding.set_prefetch({ speculative });
    binding.set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 100, 100 },
          .device_pixel_ratio = 1,
          .priority = 8,
          .deadline_us = service.now_us(),
          .expected_use_us = service.now_us() }
    );
    QTRY_VERIFY(!binding.image().isNull());
    QCOMPARE(centre(binding.image()), QColor(Qt::red));
    speculative.required = true;
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ speculative })
    );
    binding.set_prefetch({});
    binding.set_active(false);
    QVERIFY(binding.image().isNull());
}

void graphics_tests::failures_missing_elements_and_service_retirement() {
    auto service = std::make_unique<image_service>();
    svg_image_view view(*service);
    view.resize(100, 100);
    view.show();
    const auto source = source_for(*service);
    view.set_source(source, "absent");
    QTRY_COMPARE(view.binding().status().state, image_state::missing);
    QVERIFY(view.binding().image().isNull());
    QVERIFY(!view.accessibleDescription().isEmpty());
    bool rejected_resize = false;
    try {
        view.resize(120, 120);
    } catch (const std::invalid_argument&) {
        rejected_resize = true;
    }
    QVERIFY2(
        !rejected_resize,
        "A missing element must remain a display state during resize"
    );
    QCOMPARE(view.binding().status().state, image_state::missing);
    view.set_source(source_for(*service, "not svg"));
    QTRY_COMPARE(view.binding().status().state, image_state::failed);
    view.set_source(source, "red");
    QTRY_VERIFY(!view.binding().image().isNull());
    service.reset();
    QCOMPARE(view.binding().status().state, image_state::failed);
    QVERIFY(view.binding().image().isNull());
    QVERIFY(view.accessibleDescription().contains("unavailable"));
}

void graphics_tests::view_fit_material_placeholder_and_viewport() {
    using namespace shared_ui::qt;
    image_service service;
    QWidget window;
    svg_image_view view(service, &window);
    view.setGeometry(0, 0, 200, 200);
    auto source = source_for(service);
    view.set_source(source, "scene");
    window.resize(200, 200);
    window.show();
    QTRY_VERIFY(!view.binding().image().isNull());
    const auto jobs = service.observations().scheduling.completed_jobs;
    for (auto value : { material::system, material::felt, material::slate }) {
        apply_presentation(window, { value, platform_profile::desktop_qt, {} });
        auto image = view.grab().toImage();
        QCOMPARE(image.pixelColor(30, 100), QColor(Qt::red));
        QVERIFY(image.pixelColor(30, 10) != QColor(Qt::red));
    }
    view.set_alignment(Qt::AlignLeft | Qt::AlignTop);
    QCOMPARE(view.grab().toImage().pixelColor(30, 10), QColor(Qt::red));
    view.set_fit(Qt::IgnoreAspectRatio);
    QCOMPARE(view.grab().toImage().pixelColor(30, 190), QColor(Qt::red));
    QCOMPARE(service.observations().scheduling.completed_jobs, jobs);
    view.set_source(source, "scene", QRectF(100, 0, 100, 100));
    QTRY_VERIFY(!view.binding().image().isNull());
    QCOMPARE(centre(view.binding().image()), QColor(Qt::green));
    QPixmap placeholder(20, 20);
    placeholder.fill(Qt::blue);
    view.set_placeholder(placeholder);
    view.set_source(source, "absent");
    QTRY_COMPARE(view.binding().status().state, image_state::missing);
    QCOMPARE(view.grab().toImage().pixelColor(30, 30), QColor(Qt::blue));
    QCOMPARE(view.accessibleName(), QStringLiteral("SVG image"));
}

void graphics_tests::retired_binding_updates_local_intent() {
    auto service = std::make_unique<image_service>();
    raster_image_binding binding(*service);
    const auto source = source_for(*service);
    raster_image_target target { .source = source,
                                 .element_id = "red",
                                 .viewport = {},
                                 .logical_size = { 80, 80 } };
    binding.set_target(target);
    QTRY_VERIFY(!binding.image().isNull());
    const auto consumer = binding.findChild<rasterflow::qt::image_consumer*>();
    QVERIFY(consumer);
    const QPointer<image_service> lifetime(service.get());
    service.reset();
    QVERIFY(!lifetime);
    QVERIFY(binding.image().isNull());
    QCOMPARE(binding.status().state, image_state::failed);
    QVERIFY(binding.status().reason.contains("unavailable"));
    rasterflow::qt::image_request prefetch { .source = source,
                                             .element_id = "green",
                                             .physical_size = { 40, 40 },
                                             .required = false,
                                             .priority = 0,
                                             .deadline_us = {},
                                             .viewport = {} };
    try {
        for (int i = 0; i < 4; ++i) {
            target.logical_size = QSize(90 + i, 90 + i);
            binding.set_target(target);
            QVERIFY(binding.target() == target);
            binding.set_active(false);
            QVERIFY(!binding.is_active());
            binding.set_prefetch({ prefetch });
            binding.set_prefetch({});
            binding.set_active(true);
            target.source = {};
            binding.set_target(target);
            QVERIFY(binding.target().source == source_handle {});
            target.source = source;
            binding.set_target(target);
            QVERIFY(binding.image().isNull());
            QCOMPARE(binding.status().state, image_state::failed);
        }
    } catch (const std::exception& error) {
        QFAIL(error.what());
    }
    QCOMPARE(binding.findChildren<rasterflow::qt::image_consumer*>().size(), 1);
    QCOMPARE(binding.findChild<rasterflow::qt::image_consumer*>(), consumer);
    QVERIFY(binding.findChildren<image_service*>().isEmpty());
    // Native retirement remains strict. Successful local updates above must
    // never reach this submission API, even when clearing all demand.
    QVERIFY_THROWS_EXCEPTION(std::logic_error, consumer->replace_desired({}));
}

void graphics_tests::retired_view_events_remain_unavailable() {
    using namespace shared_ui::qt;
    auto service = std::make_unique<image_service>();
    const auto source = source_for(*service);
    QWidget window;
    svg_image_view view(*service, &window);
    view.resize(100, 100);
    view.set_source(source, "red");
    window.show();
    QTRY_VERIFY(!view.binding().image().isNull());
    const auto ready_frame = view.grab().toImage();
    service.reset();
    QVERIFY(view.binding().image().isNull());
    QVERIFY(view.grab().toImage() != ready_frame);
    QPixmap placeholder(20, 20);
    placeholder.fill(Qt::blue);
    view.set_placeholder(placeholder);
    try {
        for (int i = 0; i < 4; ++i) {
            view.resize(120 + i, 120 + i);
            view.hide();
            view.show();
            view.set_source({}, "green");
            view.set_source(source, i % 2 == 0 ? "green" : "red");
            QEvent dpi(QEvent::DevicePixelRatioChange);
            QApplication::sendEvent(&view, &dpi);
            apply_presentation(
                view,
                { i % 2 == 0 ? material::felt : material::system,
                  platform_profile::desktop_qt,
                  {} }
            );
            QCoreApplication::processEvents();
            QVERIFY(view.binding().image().isNull());
            QCOMPARE(view.binding().status().state, image_state::failed);
            QVERIFY(view.accessibleDescription().contains("unavailable"));
            QCOMPARE(
                view.grab().toImage().pixelColor(30, 30), QColor(Qt::blue)
            );
        }
    } catch (const std::exception& error) {
        QFAIL(error.what());
    }
    // A new handle is presentation intent only, never an implicit attachment
    // to another service or a reason to create a replacement consumer.
    image_service other;
    const auto other_source = source_for(other);
    const auto before = other.observations().scheduling;
    view.set_source(other_source, "green");
    QCoreApplication::processEvents();
    QVERIFY(other.observations().scheduling == before);
    QVERIFY(view.binding().image().isNull());
    QVERIFY(view.accessibleDescription().contains("unavailable"));
}

void graphics_tests::retired_intent_still_rejects_invalid_geometry() {
    auto service = std::make_unique<image_service>();
    raster_image_binding binding(*service);
    const raster_image_target original { .source = source_for(*service),
                                         .element_id = "red",
                                         .viewport = {},
                                         .logical_size = { 80, 80 } };
    binding.set_target(original);
    QTRY_VERIFY(!binding.image().isNull());
    service.reset();
    const QSignalSpy changed(&binding, &raster_image_binding::changed);
    auto target = original;
    target.device_pixel_ratio = 0;
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    target.device_pixel_ratio = std::numeric_limits<qreal>::infinity();
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    target = original;
    target.logical_size = QSize(std::numeric_limits<int>::max(), 80);
    QVERIFY_THROWS_EXCEPTION(std::overflow_error, binding.set_target(target));
    target = original;
    target.viewport = QRectF(0, 0, 0, 10);
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    target.viewport = QRectF(0, 0, std::numeric_limits<qreal>::quiet_NaN(), 10);
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_target(target));
    QVERIFY(binding.target() == original);
    QCOMPARE(changed.size(), 0);

    rasterflow::qt::image_request prefetch { .source = original.source,
                                             .element_id = "red",
                                             .physical_size = { 40, 40 },
                                             .required = false,
                                             .priority = 0,
                                             .deadline_us = {},
                                             .viewport = {} };
    binding.set_prefetch({ prefetch });
    const auto notices = changed.size();
    auto invalid = prefetch;
    invalid.required = true;
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ invalid })
    );
    invalid = prefetch;
    invalid.source = {};
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ invalid })
    );
    invalid = prefetch;
    invalid.physical_size = {};
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ invalid })
    );
    invalid = prefetch;
    invalid.viewport = QRectF(0, 0, -1, 10);
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ invalid })
    );
    invalid = prefetch;
    invalid.physical_size = QSize(std::numeric_limits<int>::max(), 80);
    QVERIFY_THROWS_EXCEPTION(
        std::overflow_error, binding.set_prefetch({ invalid })
    );
    binding.set_prefetch({ prefetch });
    QCOMPARE(changed.size(), notices); // No rejected intent or notification.
    QVERIFY(binding.target() == original);

    // Inactive intent is validated on activation, just as with a live service.
    // This includes malformed geometry saved before the service retired.
    auto dormant_service = std::make_unique<image_service>();
    raster_image_binding dormant(*dormant_service);
    auto dormant_target = original;
    dormant_target.source = source_for(*dormant_service);
    dormant_target.viewport = QRectF(0, 0, -1, 10);
    dormant.set_active(false);
    dormant.set_target(dormant_target);
    dormant_service.reset();
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, dormant.set_active(true));
    QVERIFY(!dormant.is_active());
    dormant_target.viewport = {};
    dormant.set_target(dormant_target);
    prefetch.source = dormant_target.source;
    prefetch.viewport = QRectF(0, 0, -1, 10);
    dormant.set_prefetch({ prefetch });
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, dormant.set_active(true));
    QVERIFY(!dormant.is_active());
    dormant.set_prefetch({});
    dormant.set_active(true);
    QVERIFY(dormant.is_active());
    QVERIFY(dormant.image().isNull());
}

void graphics_tests::retirement_can_reenter_or_destroy_data() {
    QTest::addColumn<QString>("action");
    for (const auto* action :
         { "target", "active", "prefetch", "delete-binding", "delete-view" })
        QTest::newRow(action) << QString::fromLatin1(action);
}

void graphics_tests::retirement_can_reenter_or_destroy() {
    QFETCH(QString, action);
    auto service = std::make_unique<image_service>();
    const QPointer<image_service> service_lifetime(service.get());
    const auto source = source_for(*service);
    auto view = std::make_unique<svg_image_view>(*service);
    auto binding = std::make_unique<raster_image_binding>(*service);
    const QPointer<svg_image_view> view_lifetime(view.get());
    const QPointer<raster_image_binding> binding_lifetime(binding.get());
    const QPointer<rasterflow::qt::image_consumer> view_consumer(
        view->binding().findChild<rasterflow::qt::image_consumer*>()
    );
    const QPointer<rasterflow::qt::image_consumer> binding_consumer(
        binding->findChild<rasterflow::qt::image_consumer*>()
    );
    QObject context;
    bool retiring = false;
    bool handled = false;
    QString error;
    connect(binding.get(), &raster_image_binding::changed, &context, [&] {
        if (service_lifetime) {
            if (!retiring && !binding->image().isNull()) {
                retiring = true;
                service.reset(); // Actual retirement during publication.
            }
            return;
        }
        if (handled)
            return;
        handled = true;
        try {
            if (action == "delete-binding") {
                binding.reset();
            } else if (action == "delete-view") {
                view.reset();
            } else if (action == "target") {
                auto target = binding->target();
                target.element_id = "green";
                binding->set_target(target);
                view->set_source(source, "green");
                view->resize(120, 120);
            } else if (action == "active") {
                binding->set_active(false);
                binding->set_active(true);
                view->hide();
                view->show();
            } else {
                binding->set_prefetch(
                    { { .source = source,
                        .element_id = "green",
                        .physical_size = { 40, 40 },
                        .required = false,
                        .priority = 0,
                        .deadline_us = {},
                        .viewport = {} } }
                );
                binding->set_prefetch({});
            }
        } catch (const std::exception& failure) {
            error = QString::fromUtf8(failure.what());
        }
    });
    view->resize(100, 100);
    view->show();
    view->set_source(source, "red");
    binding->set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 80, 80 } }
    );
    QTRY_VERIFY(handled);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QVERIFY(!service_lifetime);
    if (binding) {
        QVERIFY(binding->image().isNull());
        QCOMPARE(binding->status().state, image_state::failed);
        if (action == "target")
            QCOMPARE(binding->target().element_id, QStringLiteral("green"));
    }
    if (view) {
        QVERIFY(view->binding().image().isNull());
        QVERIFY(view->accessibleDescription().contains("unavailable"));
    }
    view.reset();
    binding.reset();
    QVERIFY(!view_lifetime && !binding_lifetime);
    QVERIFY(!view_consumer && !binding_consumer);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
}

void graphics_tests::rapid_resize_and_dpi_invalidation() {
    image_service service;
    QWidget window;
    svg_image_view view(service, &window);
    view.resize(100, 100);
    window.show();
    view.set_source(source_for(service), "red");
    for (int i = 0; i < 100; ++i)
        view.resize(100 + i, 100 + i);
    QEvent dpr(QEvent::DevicePixelRatioChange);
    QApplication::sendEvent(&view, &dpr);
    const int physical
        = static_cast<int>(std::ceil(199 * view.devicePixelRatioF()));
    QCOMPARE(
        view.binding().requested_physical_size(), QSize(physical, physical)
    );
    QTRY_VERIFY(!view.binding().image().isNull());
    QVERIFY(view.binding().image().width() > physical);
    QCOMPARE(service.observations().scheduling.consumers, 1U);
}

void graphics_tests::renderer_matches_reference_and_preserves_snapshots() {
    image_service service;
    const QByteArray bytes
        = "<svg xmlns='http://www.w3.org/2000/svg' width='100' "
          "height='50'><rect width='100' height='50' fill='red'/></svg>";
    QImage snapshot;
    {
        raster_image_binding binding(service);
        binding.set_target(
            { .source = source_for(service, bytes),
              .element_id = {},
              .viewport = {},
              .logical_size = { 80, 120 } }
        );
        QTRY_VERIFY(!binding.image().isNull());
        snapshot = binding.image();
        QImage reference(snapshot.size(), QImage::Format_ARGB32_Premultiplied);
        reference.fill(Qt::transparent);
        QPainter painter(&reference);
        QSvgRenderer renderer(bytes);
        renderer.render(&painter, QRectF(QPointF(), QSizeF(reference.size())));
        painter.end();
        QCOMPARE(snapshot, reference);
        QCOMPARE(snapshot.width(), snapshot.height() * 2);
        auto target = binding.target();
        target.logical_size = {};
        binding.set_target(target);
        QVERIFY(binding.image().isNull());
    }
    QVERIFY(!snapshot.isNull());
    QCOMPARE(centre(snapshot), QColor(Qt::red));
}

void graphics_tests::publication_can_retarget_or_destroy_data() {
    QTest::addColumn<QString>("change");
    for (const char* change :
         { "size", "source", "clear-size", "clear-source", "destroy" })
        QTest::newRow(change) << QString::fromLatin1(change);
}

void graphics_tests::publication_can_retarget_or_destroy() {
    QFETCH(QString, change);
    image_service service;
    auto binding = std::make_unique<raster_image_binding>(service);
    const auto source = source_for(service);
    bool changed = false;
    connect(binding.get(), &raster_image_binding::changed, &service, [&] {
        if (changed || binding->image().isNull())
            return;
        changed = true;
        auto target = binding->target();
        if (change == "size")
            target.logical_size = { 300, 300 };
        else if (change == "source")
            target.element_id = "green";
        else if (change == "clear-size")
            target.logical_size = {};
        else if (change == "clear-source")
            target.source = {};
        else {
            binding.reset();
            return;
        }
        binding->set_target(target);
    });
    binding->set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 80, 80 } }
    );
    QTRY_VERIFY(changed);
    if (!binding)
        return;
    if (change.startsWith("clear"))
        QVERIFY(binding->image().isNull());
    else {
        QTRY_VERIFY(!binding->image().isNull());
        if (change == "size")
            QVERIFY(binding->image().width() > 300);
        else
            QCOMPARE(centre(binding->image()), QColor(Qt::green));
    }
}

void graphics_tests::invalid_native_requests_preserve_current_intent() {
    image_service service, other;
    raster_image_binding binding(service);
    raster_image_target original { .source = source_for(service),
                                   .element_id = "red",
                                   .viewport = {},
                                   .logical_size = { 100, 100 } };
    binding.set_target(original);
    QTRY_VERIFY(!binding.image().isNull());
    const auto key = binding.image().cacheKey();
    auto invalid = original;
    invalid.source = source_for(other);
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_target(invalid)
    );
    QVERIFY(binding.target() == original);
    QCOMPARE(binding.image().cacheKey(), key);
    auto missing = original;
    missing.element_id = "absent";
    binding.set_target(missing);
    QTRY_COMPARE(binding.status().state, image_state::missing);
    binding.set_target(original);
    QTRY_VERIFY(!binding.image().isNull());
    binding.set_target(missing);
    QCOMPARE(binding.status().state, image_state::missing);
    QVERIFY(binding.image().isNull());
    binding.set_target(original);
    rasterflow::qt::image_request foreign { .source = invalid.source,
                                            .element_id = "green",
                                            .physical_size = { 100, 100 },
                                            .required = false,
                                            .priority = 0,
                                            .deadline_us = {},
                                            .viewport = {} };
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, binding.set_prefetch({ foreign })
    );
    binding.set_active(false);
    binding.set_active(true);
    QTRY_VERIFY(!binding.image().isNull());
    // Hidden intent can be invalid without reaching the service until
    // activated.
    binding.set_active(false);
    binding.set_target(invalid);
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, binding.set_active(true));
    QVERIFY(!binding.is_active());
    binding.set_target(original);
    binding.set_active(true);
    QTRY_VERIFY(!binding.image().isNull());
}

void graphics_tests::overlapping_prefetch_preserves_required_size() {
    auto limits = rasterflow::scheduler_limits {};
    limits.resident_bytes = 0;
    image_service service(nullptr, limits);
    raster_image_binding binding(service);
    const auto source = source_for(service);
    rasterflow::qt::image_request future { .source = source,
                                           .element_id = "red",
                                           .physical_size = { 1000, 1000 },
                                           .required = false,
                                           .priority = 0,
                                           .deadline_us = {},
                                           .viewport = {} };
    binding.set_prefetch({ future });
    binding.set_target(
        { .source = source,
          .element_id = "red",
          .viewport = {},
          .logical_size = { 100, 100 } }
    );
    QTRY_VERIFY(!binding.image().isNull());
    QCOMPARE(binding.requested_physical_size(), QSize(100, 100));
    QVERIFY(binding.image().width() < 1000);
}

void graphics_tests::
    display_projection_checks_quality_without_mutating_pixels() {
    using namespace shared_ui::qt;
    QImage master(120, 180, QImage::Format_ARGB32_Premultiplied);
    master.fill(Qt::red);
    master.setPixelColor(20, 30, Qt::blue);
    // Upstream image metadata must not alter physical-byte coverage.
    master.setDevicePixelRatio(3);
    const auto snapshot = master.copy();
    const auto key = master.cacheKey();
    QCOMPARE(raster_physical_size({ 41, 61 }, 1.25), QSize(52, 77));
    QVERIFY(raster_image_covers(master, { 40, 60 }, 1.5));
    const auto pixmap = raster_image_pixmap(master, { 40, 60 }, 1.5);
    auto reference = QPixmap::fromImage(master).scaled(
        QSize(60, 90), Qt::KeepAspectRatio, Qt::SmoothTransformation
    );
    reference.setDevicePixelRatio(1.5);
    QCOMPARE(pixmap.toImage(), reference.toImage());
    QCOMPARE(pixmap.devicePixelRatio(), 1.5);
    QCOMPARE(master, snapshot);
    QCOMPARE(master.cacheKey(), key);
    QVERIFY(!raster_image_covers(master, { 400, 600 }, 1));
    QVERIFY(raster_image_pixmap(master, { 400, 600 }, 1).isNull());
    QVERIFY(raster_image_pixmap(master, {}, 1).isNull());
    QVERIFY(!raster_image_covers({}, { 40, 60 }, 1));
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, (void)raster_physical_size({ 40, 60 }, 0)
    );
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument,
        (void)raster_physical_size(
            { 40, 60 }, std::numeric_limits<qreal>::infinity()
        )
    );
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument,
        (void)raster_image_pixmap(
            master, { 40, 60 }, std::numeric_limits<qreal>::max()
        )
    );
}
QTEST_MAIN(graphics_tests)
