#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/image_carousel.hpp"

#include "shared_ui/qt/presentation.hpp"
#include <QLabel>
#include <QPointer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest/QtTest>
#include <functional>
#include <utility>

static QPixmap test_item_pixmap(const QSize& size) {
    QPixmap pixmap(size);
    pixmap.fill(Qt::blue);
    return pixmap;
}

static QToolButton*
carousel_button(shared_ui::qt::image_carousel& carousel, Qt::ArrowType arrow) {
    const auto buttons = carousel.findChildren<QToolButton*>();
    for (auto* button : buttons) {
        if (button != nullptr && button->arrowType() == arrow) {
            return button;
        }
    }
    return nullptr;
}

static QPixmap provide_test_item_pixmap(
    QSet<int>* requested_indices, int index, const QSize& size
) {
    if (requested_indices != nullptr) {
        requested_indices->insert(index);
    }
    return test_item_pixmap(size);
}

void shared_ui_tests::carousel_default_prefetch_loads_adjacent_images() {
    shared_ui::qt::image_carousel carousel;
    carousel.resize(640, 200);
    carousel.set_visible_count(3);
    carousel.set_item_size(QSize(64, 96));

    QSet<int> requested_indices;
    carousel.set_image_provider(
        8, std::bind_front(provide_test_item_pixmap, &requested_indices)
    );

    QCOMPARE(carousel.visible_item_indices(), QVector<int>({ 0, 1, 2 }));
    QVERIFY(requested_indices.contains(0));
    QVERIFY(requested_indices.contains(1));
    QVERIFY(requested_indices.contains(2));
    QVERIFY(requested_indices.contains(7));
    QVERIFY(requested_indices.contains(3));
}

void shared_ui_tests::carousel_disabled_prefetch_only_loads_visible_images() {
    shared_ui::qt::image_carousel carousel;
    carousel.resize(640, 200);
    carousel.set_visible_count(3);
    carousel.set_prefetch_adjacent(false);
    carousel.set_item_size(QSize(64, 96));

    QSet<int> requested_indices;
    carousel.set_image_provider(
        8, std::bind_front(provide_test_item_pixmap, &requested_indices)
    );

    QCOMPARE(requested_indices.size(), 3);
    QVERIFY(requested_indices.contains(0));
    QVERIFY(requested_indices.contains(1));
    QVERIFY(requested_indices.contains(2));

    QToolButton* next_button = carousel_button(carousel, Qt::RightArrow);
    QVERIFY(next_button != nullptr);
    QVERIFY(next_button->isEnabled());
    next_button->click();

    QVERIFY(requested_indices.contains(3));
    QCOMPARE(requested_indices.size(), 4);
}

static QVector<QRgb>
carousel_colors(const shared_ui::qt::image_carousel& carousel) {
    QVector<QRgb> colors;
    for (const auto* label : carousel.findChildren<QLabel*>()) {
        const QImage image = label->pixmap().toImage();
        colors.append(image.isNull() ? QRgb { 0 } : image.pixel(0, 0));
    }
    return colors;
}

static QRgb item_color(int index) { return qRgb(index + 1, 0, 0); }

void shared_ui_tests::carousel_geometry_requests_use_settled_dimensions_data() {
    QTest::addColumn<QString>("transition");
    QTest::addColumn<bool>("prefetch");
    for (const char* transition :
         { "grow", "shrink", "range", "minimum-width", "spacing", "resize",
           "pending", "aspect", "unchanged", "no-size" }) {
        for (const bool prefetch : { false, true }) {
            const QByteArray name = QByteArray(transition)
                + (prefetch ? "-adjacent" : "-visible");
            QTest::newRow(name.constData())
                << QString::fromLatin1(transition) << prefetch;
        }
    }
}

void shared_ui_tests::carousel_geometry_requests_use_settled_dimensions() {
    QFETCH(QString, transition);
    QFETCH(bool, prefetch);

    shared_ui::qt::image_carousel carousel;
    carousel.setFixedSize(1000, 400);
    carousel.set_visible_count(
        transition == QStringLiteral("shrink")
                || transition == QStringLiteral("pending")
            ? 5
            : 3
    );
    carousel.set_prefetch_adjacent(prefetch);
    if (transition != QStringLiteral("no-size"))
        carousel.set_item_size(QSize(64, 96));
    if (transition == QStringLiteral("minimum-width")
        || transition == QStringLiteral("spacing")
        || transition == QStringLiteral("resize"))
        carousel.set_visible_range(3, 5);
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));

    QVector<int> requests;
    QVector<QSize> requested_sizes;
    carousel.set_image_provider(
        13,
        [&requests, &requested_sizes,
         &transition](int index, const QSize& size) {
            requests.append(index);
            requested_sizes.append(size);
            if (transition == QStringLiteral("pending"))
                return QPixmap();
            QPixmap pixmap(size.isValid() ? size : QSize(1, 1));
            pixmap.fill(item_color(index));
            return pixmap;
        }
    );
    const auto initial_labels = carousel.findChildren<QLabel*>();
    QVERIFY(!initial_labels.isEmpty());
    const QSize initial_size = initial_labels.front()->size();
    requests.clear();
    requested_sizes.clear();

    if (transition == QStringLiteral("grow")
        || transition == QStringLiteral("no-size"))
        carousel.set_visible_count(4);
    else if (transition == QStringLiteral("range"))
        carousel.set_visible_range(4, 5);
    else if (transition == QStringLiteral("minimum-width"))
        carousel.set_minimum_item_width(300);
    else if (transition == QStringLiteral("spacing"))
        carousel.set_item_spacing(240);
    else if (transition == QStringLiteral("resize"))
        carousel.setFixedSize(320, 400);
    else if (transition == QStringLiteral("aspect"))
        carousel.set_item_size(QSize(96, 64));
    else
        carousel.set_visible_count(3);

    const auto labels = carousel.findChildren<QLabel*>();
    QVERIFY(!labels.isEmpty());
    const int expected_count = transition == QStringLiteral("grow")
            || transition == QStringLiteral("no-size")
        ? 4
        : transition == QStringLiteral("range") ? 5
                                                : 3;
    QCOMPARE(labels.size(), expected_count);
    if (transition == QStringLiteral("unchanged")) {
        QVERIFY(requests.isEmpty());
        QCOMPARE(labels.front()->size(), initial_size);
    } else {
        QCOMPARE(requests, carousel.requested_item_indices());
        for (const QSize& size : requested_sizes) {
            if (transition == QStringLiteral("no-size"))
                QVERIFY(!size.isValid());
            else
                QCOMPARE(size, labels.front()->size());
        }
    }
    for (int index = 0; index < labels.size(); ++index) {
        if (transition == QStringLiteral("pending")) {
            QVERIFY(labels[index]->pixmap().isNull());
            continue;
        }
        QCOMPARE(
            labels[index]->pixmap().toImage().pixel(0, 0), item_color(index)
        );
        if (transition != QStringLiteral("no-size"))
            QCOMPARE(labels[index]->pixmap().size(), labels[index]->size());
    }
    requests.clear();
    requested_sizes.clear();
    if (transition != QStringLiteral("no-size")) {
        carousel.refresh_images();
        QCOMPARE(requests, carousel.requested_item_indices());
        for (const QSize& size : requested_sizes)
            QCOMPARE(size, labels.front()->size());
    }
}

static QVector<QRgb> expected_carousel_colors(int first, int total) {
    QVector<QRgb> colors;
    for (int offset = 0; offset < 3; ++offset)
        colors.append(item_color((first + offset) % total));
    return colors;
}

void shared_ui_tests::carousel_provider_window_releases_departed_images_data() {
    QTest::addColumn<bool>("prefetch");
    QTest::addColumn<int>("total");
    QTest::newRow("visible-only") << false << 13;
    QTest::newRow("visible-and-adjacent") << true << 13;
    QTest::newRow("short-visible-only") << false << 2;
    QTest::newRow("short-visible-and-adjacent") << true << 2;
}

void shared_ui_tests::carousel_provider_window_releases_departed_images() {
    QFETCH(bool, prefetch);
    QFETCH(int, total);
    shared_ui::qt::image_carousel carousel;
    carousel.resize(640, 200);
    carousel.set_visible_count(3);
    carousel.set_prefetch_adjacent(prefetch);
    carousel.set_item_size(QSize(64, 96));
    QVector<int> requests;
    carousel.set_image_provider(
        total, [&requests](int index, const QSize& size) {
            requests.append(index);
            QPixmap image(size);
            image.fill(QColor::fromRgb(item_color(index)));
            return image;
        }
    );
    QCOMPARE(
        requests,
        total == 2     ? QVector<int>({ 0, 1 })
            : prefetch ? QVector<int>({ 0, 1, 2, 12, 3 })
                       : QVector<int>({ 0, 1, 2 })
    );
    QCOMPARE(carousel_colors(carousel), expected_carousel_colors(0, total));
    auto* next = carousel_button(carousel, Qt::RightArrow);
    auto* previous = carousel_button(carousel, Qt::LeftArrow);
    QVERIFY(next != nullptr);
    QVERIFY(previous != nullptr);

    // Moving one position reuses the overlap and loads only the entering face.
    // Two circuits in both directions exercise eviction, return and wraparound.
    for (int step = 1; step <= 2 * total; ++step) {
        requests.clear();
        next->click();
        const int first = step % total;
        QCOMPARE(
            requests,
            total == 2 ? QVector<int>()
                       : QVector<int>({ (first + (prefetch ? 3 : 2)) % total })
        );
        QCOMPARE(
            carousel_colors(carousel), expected_carousel_colors(first, total)
        );
    }
    for (int step = 1; step <= 2 * total; ++step) {
        requests.clear();
        previous->click();
        const int first = (total - step % total) % total;
        QCOMPARE(
            requests,
            total == 2
                ? QVector<int>()
                : QVector<int>({ (first + total - (prefetch ? 1 : 0)) % total })
        );
        QCOMPARE(
            carousel_colors(carousel), expected_carousel_colors(first, total)
        );
    }
}

void shared_ui_tests::carousel_changing_prefetch_preserves_visible_images() {
    shared_ui::qt::image_carousel carousel;
    carousel.set_visible_count(3);
    carousel.set_item_size(QSize(64, 96));
    QVector<int> requests;
    carousel.set_image_provider(13, [&requests](int index, const QSize& size) {
        requests.append(index);
        return test_item_pixmap(size);
    });
    QCOMPARE(requests, QVector<int>({ 0, 1, 2, 12, 3 }));
    requests.clear();
    carousel.set_prefetch_adjacent(false);
    QVERIFY(requests.isEmpty());
    auto* next = carousel_button(carousel, Qt::RightArrow);
    auto* previous = carousel_button(carousel, Qt::LeftArrow);
    QVERIFY(next != nullptr);
    QVERIFY(previous != nullptr);
    next->click();
    QCOMPARE(requests, QVector<int>({ 3 }));
    requests.clear();
    carousel.set_prefetch_adjacent(true);
    QVERIFY(requests.isEmpty());
    next->click();
    QCOMPARE(requests, QVector<int>({ 4, 5 }));
    requests.clear();
    carousel.set_prefetch_adjacent(false);
    QVERIFY(requests.isEmpty());
    previous->click();
    QCOMPARE(requests, QVector<int>({ 1 }));
}

void shared_ui_tests::carousel_supplied_images_survive_window_navigation() {
    shared_ui::qt::image_carousel carousel;
    carousel.set_visible_count(3);
    carousel.set_prefetch_adjacent(false);
    QVector<QPixmap> images;
    for (int index = 0; index < 13; ++index) {
        QPixmap image(16, 24);
        image.fill(QColor::fromRgb(item_color(index)));
        images.append(image);
    }
    carousel.set_images(images);
    auto* next = carousel_button(carousel, Qt::RightArrow);
    QVERIFY(next != nullptr);
    for (int step = 0; step < 26; ++step) {
        QCOMPARE(
            carousel_colors(carousel), expected_carousel_colors(step % 13, 13)
        );
        next->click();
    }
    carousel.set_prefetch_adjacent(true);
    carousel.refresh_images();
    QCOMPARE(carousel_colors(carousel), expected_carousel_colors(0, 13));
}

void shared_ui_tests::
    carousel_navigation_controls_expose_accessible_semantics() {
    shared_ui::qt::image_carousel carousel;

    QToolButton* previous_button = carousel_button(carousel, Qt::LeftArrow);
    QToolButton* next_button = carousel_button(carousel, Qt::RightArrow);
    QVERIFY(previous_button != nullptr);
    QVERIFY(next_button != nullptr);
    QCOMPARE(
        previous_button->accessibleName(), QStringLiteral("Previous images")
    );
    QCOMPARE(next_button->accessibleName(), QStringLiteral("Next images"));
    QVERIFY(!previous_button->accessibleDescription().isEmpty());
    QVERIFY(!next_button->accessibleDescription().isEmpty());
    QVERIFY(!previous_button->toolTip().isEmpty());
    QVERIFY(!next_button->toolTip().isEmpty());
}

void shared_ui_tests::carousel_visible_images_expose_host_accessible_names() {
    shared_ui::qt::image_carousel carousel;
    carousel.resize(640, 200);
    carousel.set_visible_count(3);
    carousel.set_item_size(QSize(64, 96));
    carousel.set_item_accessible_name_provider([](int index) {
        return QStringLiteral("Sample image %1, exposure -1").arg(index + 1);
    });
    carousel.set_image_provider(4, [](int, const QSize& size) {
        return test_item_pixmap(size);
    });

    const auto labels = carousel.findChildren<QLabel*>();
    QVERIFY(labels.size() >= 3);
    int semantic_label_count = 0;
    for (const QLabel* label : labels) {
        if (label != nullptr
            && label->accessibleName().startsWith(
                QStringLiteral("Sample image")
            )) {
            ++semantic_label_count;
            QVERIFY(
                label->accessibleName().contains(QStringLiteral("exposure -1"))
            );
            QVERIFY(!label->accessibleDescription().isEmpty());
        }
    }
    QCOMPARE(semantic_label_count, 3);
}

void shared_ui_tests::carousel_empty_single_and_count_changes() {
    shared_ui::qt::image_carousel carousel;
    carousel.set_visible_count(3);
    carousel.set_item_size({ 64, 96 });
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    auto* next = carousel_button(carousel, Qt::RightArrow);
    QVERIFY(carousel.visible_item_indices().isEmpty());
    QVERIFY(!next->isEnabled());
    carousel.set_images({ test_item_pixmap({ 64, 96 }) });
    QCOMPARE(carousel.visible_item_indices(), QVector<int>({ 0 }));
    QVERIFY(!next->isEnabled());
    carousel.set_image_provider(8, [](int, const QSize& size) {
        return test_item_pixmap(size);
    });
    next->click();
    QCOMPARE(carousel.visible_item_indices(), QVector<int>({ 1, 2, 3 }));
    carousel.set_image_provider(2, [](int, const QSize& size) {
        return test_item_pixmap(size);
    });
    QCOMPARE(carousel.visible_item_indices(), QVector<int>({ 0, 1 }));
    carousel.set_image_provider(0, {});
    QVERIFY(carousel.visible_item_indices().isEmpty());
    for (const auto* label : carousel.findChildren<QLabel*>()) {
        QVERIFY(label->pixmap().isNull());
        QVERIFY(label->isHidden());
    }
    carousel.set_visible_range(-3, -1);
    carousel.set_images({ test_item_pixmap({ 64, 96 }) });
    QCOMPARE(carousel.findChildren<QLabel*>().size(), 1);
}

void shared_ui_tests::carousel_reentrant_callbacks_retire_old_results() {
    using shared_ui::qt::image_carousel;
    image_carousel carousel;
    carousel.set_visible_count(3);
    carousel.set_item_size({ 64, 96 });
    auto red = test_item_pixmap({ 64, 96 });
    red.fill(Qt::red);
    carousel.set_image_provider(8, [&carousel, red](int, const QSize& size) {
        carousel.set_images({ red });
        return test_item_pixmap(size);
    });
    QCOMPARE(carousel_colors(carousel), QVector<QRgb>(3, qRgb(255, 0, 0)));
    // Accessibility and demand callbacks can replace the data too.
    carousel.set_item_accessible_name_provider([&carousel, red](int) {
        carousel.set_item_accessible_name_provider({});
        carousel.set_images({ red });
        return QStringLiteral("obsolete");
    });
    QCOMPARE(carousel_colors(carousel), QVector<QRgb>(3, qRgb(255, 0, 0)));
    QVERIFY(
        !carousel.findChildren<QLabel*>().front()->accessibleName().contains(
            "obsolete"
        )
    );
    bool replaced = false;
    const auto connection = QObject::connect(
        &carousel, &image_carousel::demand_changed, &carousel, [&] {
            if (!std::exchange(replaced, true))
                carousel.set_images({ red });
        }
    );
    carousel.set_image_provider(8, [](int, const QSize& size) {
        return test_item_pixmap(size);
    });
    QObject::disconnect(connection);
    QCOMPARE(carousel_colors(carousel), QVector<QRgb>(3, qRgb(255, 0, 0)));
}

void shared_ui_tests::carousel_callbacks_can_destroy_owner() {
    using shared_ui::qt::image_carousel;
    for (int pass = 0; pass < 10; ++pass) {
        QPointer<image_carousel> carousel = new image_carousel;
        carousel->set_item_size({ 64, 96 });
        carousel->set_image_provider(8, [carousel](int, const QSize&) {
            delete carousel.data();
            return QPixmap();
        });
        QVERIFY(!carousel);
        carousel = new image_carousel;
        carousel->set_images({ test_item_pixmap({ 64, 96 }) });
        carousel->set_item_accessible_name_provider([carousel](int) {
            delete carousel.data();
            return QString();
        });
        QVERIFY(!carousel);
        carousel = new image_carousel;
        QObject::connect(
            carousel, &image_carousel::demand_changed, carousel,
            [carousel] { delete carousel.data(); }
        );
        carousel->refresh_images();
        QVERIFY(!carousel);
    }
}

void shared_ui_tests::carousel_pending_results_visibility_and_dpi() {
    shared_ui::qt::image_carousel carousel;
    carousel.set_visible_count(3);
    carousel.set_prefetch_adjacent(false);
    carousel.set_item_size({ 64, 96 });
    bool ready = false;
    int calls = 0;
    carousel.set_image_provider(8, [&](int, const QSize& logical) {
        ++calls;
        if (!ready)
            return QPixmap();
        QPixmap pixmap(QSizeF(logical * carousel.devicePixelRatioF()).toSize());
        pixmap.setDevicePixelRatio(carousel.devicePixelRatioF());
        pixmap.fill(Qt::green);
        return pixmap;
    });
    QSignalSpy demand(
        &carousel, &shared_ui::qt::image_carousel::demand_changed
    );
    carousel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&carousel));
    ready = true;
    carousel.refresh_images();
    for (const auto* label : carousel.findChildren<QLabel*>()) {
        QVERIFY(!label->pixmap().isNull());
        QCOMPARE(
            label->pixmap().devicePixelRatioF(), carousel.devicePixelRatioF()
        );
        QCOMPARE(
            label->pixmap().deviceIndependentSize().toSize(),
            carousel.requested_item_size()
        );
    }
    const int before = calls;
    QEvent change(QEvent::DevicePixelRatioChange);
    QApplication::sendEvent(&carousel, &change);
    QCOMPARE(calls, before + 3);
    const auto window = carousel.visible_item_indices();
    const auto signal_count = demand.size();
    carousel.hide();
    carousel.show();
    QVERIFY(demand.size() >= signal_count + 2);
    QCOMPARE(carousel.visible_item_indices(), window);
    carousel.refresh_images();
    QCOMPARE(calls, before + 6);
}

void shared_ui_tests::carousel_keyboard_material_and_rtl() {
    using namespace shared_ui::qt;
    QWidget window;
    auto* layout = new QVBoxLayout(&window);
    auto* carousel = new image_carousel(&window);
    layout->addWidget(carousel);
    carousel->set_visible_count(3);
    carousel->set_item_size({ 64, 96 });
    carousel->set_image_provider(8, [](int, const QSize& size) {
        return test_item_pixmap(size);
    });
    window.setFixedSize(640, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* next = carousel_button(*carousel, Qt::RightArrow);
    next->setFocus();
    QTest::keyClick(next, Qt::Key_Right);
    QCOMPARE(carousel->visible_item_indices().front(), 1);
    QTest::keyClick(next, Qt::Key_Left);
    QCOMPARE(carousel->visible_item_indices().front(), 0);
    for (auto profile :
         { platform_profile::desktop_qt, platform_profile::desktop_kde,
           platform_profile::android }) {
        for (auto value : materials_for(profile)) {
            apply_presentation(window, { value, profile, {} });
            QApplication::processEvents();
            const auto* previous = carousel->findChild<QToolButton*>(
                QStringLiteral("carousel_previous_button")
            );
            const int available
                = carousel->width() - previous->width() - next->width();
            QCOMPARE(
                carousel->requested_item_size().width(),
                std::max(88, available / 3)
            );
            QVERIFY(next->isEnabled());
            QCOMPARE(next->accessibleName(), QStringLiteral("Next images"));
            if (profile == platform_profile::android) {
                QVERIFY(next->minimumHeight() >= 48);
                QVERIFY(next->minimumWidth() >= 48);
            }
        }
    }
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    carousel->setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(next->arrowType(), Qt::LeftArrow);
    QTest::keyClick(next, Qt::Key_Left);
    QCOMPARE(carousel->visible_item_indices().front(), 1);
    QTest::keyClick(next, Qt::Key_Right);
    QCOMPARE(carousel->visible_item_indices().front(), 0);
    QVERIFY(next->hasFocus());
}
