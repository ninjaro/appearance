#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/item_scene.hpp"
#include <QtTest>
#include <limits>
using namespace shared_ui::qt;

namespace {
QImage detailed_face() {
    QImage image(240, 360, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(Qt::black, 1.0));
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(QRectF(1, 1, 238, 358), 12, 12);
    painter.setPen(QPen(Qt::red, 1.0));
    for (int index = 10; index < 225; index += 7)
        painter.drawLine(QPointF(index, 18), QPointF(225, index + 90));
    painter.setPen(QPen(Qt::blue, 1.0));
    painter.drawRect(QRectF(15, 16, 31, 49));
    return image;
}
}

void shared_ui_tests::rotated_master_uses_smooth_single_transform_data() {
    QTest::addColumn<qreal>("angle");
    QTest::addColumn<QSize>("display");
    for (const auto& display : { QSize(32, 48), QSize(100, 150) })
        for (const qreal angle : { 0.0, 2.0, 3.5, 15.0, 90.0 })
            QTest::newRow(
                qPrintable(QStringLiteral("%1x%2-%3deg")
                               .arg(display.width())
                               .arg(display.height())
                               .arg(angle))
            ) << angle
              << display;
}

void shared_ui_tests::rotated_master_uses_smooth_single_transform() {
    QFETCH(qreal, angle);
    QFETCH(QSize, display);
    const QWidget widget;
    const qreal dpr = widget.devicePixelRatioF();
    const auto source = detailed_face();
    auto master = QPixmap::fromImage(source);
    master.setDevicePixelRatio(dpr);
    const auto canvas = [&] {
        QImage result(
            QSize(240, 240) * dpr, QImage::Format_ARGB32_Premultiplied
        );
        result.setDevicePixelRatio(dpr);
        result.fill(Qt::transparent);
        return result;
    };
    auto actual = canvas();
    auto expected = canvas();
    const QRectF destination(
        QPointF(120 - display.width() / 2.0, 120 - display.height() / 2.0),
        display
    );
    const QPointF offset(0.4, -0.2);
    {
        QPainter painter(&actual);
        painter.setRenderHint(QPainter::Antialiasing);
        item_scene scene;
        scene.content = item_content::image;
        scene.image = source;
        scene.transform = { angle, offset };
        item_geometry geometry;
        geometry.item = destination;
        geometry.jitter_limit = 1.0;
        paint_item_scene(painter, geometry, scene, item_scene_layer::content);
        QVERIFY(!painter.testRenderHint(QPainter::SmoothPixmapTransform));
    }
    {
        QPainter painter(&expected);
        painter.setRenderHint(QPainter::Antialiasing);
        item_scene base;
        base.content = item_content::image;
        base.transform = { angle, offset };
        item_geometry geometry;
        geometry.item = destination;
        geometry.jitter_limit = 1.0;
        paint_item_scene(painter, geometry, base, item_scene_layer::content);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.translate(destination.center() + offset);
        painter.rotate(angle);
        painter.translate(-destination.center());
        // One final scaling/rotation from the complete 2:3 master, with no
        // display-sized intermediate and no angle-dependent image identity.
        painter.drawPixmap(destination, master, QRectF(master.rect()));
    }
    QCOMPARE(actual, expected);
}

namespace {
QImage render_scene(
    const item_scene& scene, const item_geometry& geometry,
    item_scene_layer layer = item_scene_layer::all
) {
    QImage image(320, 420, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    paint_item_scene(painter, geometry, scene, layer);
    return image;
}
}

void shared_ui_tests::item_geometry_bounds_all_orientations() {
    for (const auto size : { QSizeF(16, 24), QSizeF(60, 42), QSizeF(300, 300),
                             QSizeF(1920, 1080), QSizeF(1080, 1920) }) {
        for (int angle = 0; angle <= 90; angle += 5) {
            const auto geometry = item_geometry_for(size, angle, { 1.2, -1.2 });
            QVERIFY(!geometry.item.isEmpty());
            for (qreal jitter : { -3.5, 0.0, 3.5 })
                for (const QPointF offset :
                     { QPointF(-12, 12), QPointF(12, -12) }) {
                    QTransform transform;
                    transform.translate(
                        geometry.item.center().x()
                            + geometry.bounded_offset(offset).x(),
                        geometry.item.center().y()
                            + geometry.bounded_offset(offset).y()
                    );
                    transform.rotate(angle + jitter);
                    transform.translate(
                        -geometry.item.center().x(), -geometry.item.center().y()
                    );
                    QVERIFY(geometry.frame.contains(
                        transform.mapRect(geometry.item)
                    ));
                }
            QCOMPARE(
                geometry.legend_clearance(item_frame::classic, size.height()), 0
            );
            QCOMPARE(
                geometry.legend_clearance(item_frame::thin, size.height()), 0
            );
            QCOMPARE(
                geometry.legend_clearance(item_frame::piping, size.height())
                    > 0,
                geometry.min_dim >= 64
            );
        }
    }
    for (const auto size : { QSizeF(), QSizeF(-1, 10), QSizeF(10, 0) })
        QVERIFY(item_geometry_for(size).item.isEmpty());
    QVERIFY(item_geometry_for({ 100, 150 }, -1).item.isEmpty());
    QVERIFY(item_geometry_for({ 100, 150 }, 91).item.isEmpty());
    QVERIFY(
        item_geometry_for({ 100, 150 }, std::numeric_limits<qreal>::quiet_NaN())
            .item.isEmpty()
    );
}

void shared_ui_tests::item_geometry_keeps_supplied_aspect() {
    // A portrait face (as rastered by the host) in landscape and portrait
    // slots of the face's own ratio: the uniform frame margins must not
    // stretch the item away from it, and jitter still stays in the frame.
    const QSizeF face(169, 245);
    const qreal ratio = face.height() / face.width();
    for (const auto& [size, angle] : { std::pair { QSizeF(580, 400), 90.0 },
                                       std::pair { QSizeF(260, 378), 0.0 },
                                       std::pair { QSizeF(378, 260), 45.0 } }) {
        const auto geometry = item_geometry_for(size, angle, {}, face);
        QVERIFY(!geometry.item.isEmpty());
        QVERIFY(
            std::abs(geometry.item.height() / geometry.item.width() - ratio)
            < 1e-9
        );
        for (qreal jitter : { -3.5, 3.5 }) {
            QTransform transform;
            transform.translate(
                geometry.item.center().x() + geometry.jitter_limit,
                geometry.item.center().y() - geometry.jitter_limit
            );
            transform.rotate(angle + jitter);
            transform.translate(
                -geometry.item.center().x(), -geometry.item.center().y()
            );
            QVERIFY(geometry.frame.contains(transform.mapRect(geometry.item)));
        }
        const auto deck
            = deck_geometry_for(size, angle, {}, QMarginsF(6, 36, 6, 12), face);
        QVERIFY(
            std::abs(deck.item.height() / deck.item.width() - ratio) < 1e-9
        );
    }
    // Without an aspect the item keeps the frame's inner box, as before.
    const auto plain = item_geometry_for({ 580, 400 }, 90.0);
    QVERIFY(std::abs(plain.item.height() / plain.item.width() - ratio) > 0.01);
    for (const auto invalid :
         { QSizeF(), QSizeF(0, 10), QSizeF(-1, 10),
           QSizeF(std::numeric_limits<qreal>::infinity(), 10) })
        QCOMPARE(
            item_geometry_for({ 580, 400 }, 90.0, {}, invalid).item, plain.item
        );
}

void shared_ui_tests::item_scene_layers_and_painter_state() {
    item_scene scene;
    scene.style.value = material::felt;
    scene.surface = QColor(8, 70, 35);
    scene.frame = item_frame::piping;
    scene.notch = QStringLiteral("ITEM 07");
    scene.leading_legend = QStringLiteral("Long localized description");
    scene.trailing_legend = QStringLiteral("3/12");
    scene.content = item_content::image;
    scene.image = detailed_face();
    scene.transform = { 3.5, { 0.4, -0.2 } };
    scene.underlays = { { -3.5, { -7, 7 } }, { 1.75, { 7, -7 } } };
    scene.annotations = { QStringLiteral("A supplied annotation") };
    scene.index = QStringLiteral("3/12");
    scene.marking_fallback = QStringLiteral("Host identity");
    const auto original = scene.image.copy();
    const auto geometry = item_geometry_for({ 320, 420 });
    const auto all = render_scene(scene, geometry);
    QImage split(all.size(), all.format());
    split.fill(Qt::transparent);
    {
        QPainter painter(&split);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Qt::cyan, 2.5));
        painter.setBrush(Qt::magenta);
        painter.setClipRect(split.rect());
        const auto pen = painter.pen();
        const auto brush = painter.brush();
        const auto font = painter.font();
        const auto clip = painter.clipRegion();
        const auto transform = painter.transform();
        const auto hints = painter.renderHints();
        paint_item_scene(painter, geometry, scene, item_scene_layer::frame);
        paint_item_scene(painter, geometry, scene, item_scene_layer::content);
        QCOMPARE(painter.pen(), pen);
        QCOMPARE(painter.brush(), brush);
        QCOMPARE(painter.font(), font);
        QCOMPARE(painter.clipRegion(), clip);
        QCOMPARE(painter.transform(), transform);
        QCOMPARE(painter.renderHints(), hints);
    }
    QCOMPARE(split, all);
    QCOMPARE(scene.image, original);
    scene.alert = true;
    QVERIFY(render_scene(scene, geometry) != all);
    scene.alert = false;
    QCOMPARE(render_scene(scene, geometry), all);
    scene.style.value = material::system;
    const auto native = render_scene(scene, geometry);
    QVERIFY(native != all);
    scene.style.value = material::felt;
    QCOMPARE(render_scene(scene, geometry), all);
    scene.style.context.felt_surface = QColor(100, 20, 20);
    scene.surface = scene.style.context.felt_surface;
    QVERIFY(render_scene(scene, geometry) != all);
}

void shared_ui_tests::item_scene_annotations_fallbacks_and_variants() {
    item_scene scene;
    scene.surface = QColor(8, 70, 35);
    scene.content = item_content::image;
    scene.fallback = QStringLiteral("Long translated item label");
    scene.annotations = { QStringLiteral("1234567890123456789"),
                          QStringLiteral("Additional information") };
    scene.index = QStringLiteral("7/12");
    scene.notch = QStringLiteral("07");
    const auto geometry = item_geometry_for({ 320, 420 });
    const auto classic = render_scene(scene, geometry);
    scene.frame = item_frame::thin;
    const auto thin = render_scene(scene, geometry);
    QVERIFY(thin != classic);
    scene.frame = item_frame::piping;
    const auto piping = render_scene(scene, geometry);
    QVERIFY(piping != thin);
    scene.frame = item_frame::classic;
    QCOMPARE(render_scene(scene, geometry), classic);
    scene.centered_fallback = true;
    QVERIFY(render_scene(scene, geometry) != classic);
    scene.content = item_content::annotations;
    const auto annotations = render_scene(scene, geometry);
    QVERIFY(annotations != classic);
    scene.image = detailed_face();
    QCOMPARE(
        render_scene(scene, geometry), annotations
    ); // hidden pixels stay hidden
    scene.content = item_content::empty;
    const auto empty = render_scene(scene, geometry);
    QVERIFY(empty != annotations);
    scene.tone = item_tone::negative;
    const auto negative = render_scene(scene, geometry);
    QVERIFY(negative != empty);
    scene.tone = item_tone::positive;
    QVERIFY(render_scene(scene, geometry) != negative);
    const auto positive = render_scene(scene, geometry);
    scene.selected = true;
    QVERIFY(render_scene(scene, geometry) != positive);
}
