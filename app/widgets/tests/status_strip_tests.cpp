#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/status_strip.hpp"

#include <QAccessible>
#include <QLabel>
#include <QLayout>
#include <QProgressBar>
#include <QSlider>
#include <QVBoxLayout>
#include <QtTest>

#include <limits>

using namespace shared_ui::qt;

void shared_ui_tests::status_strip_uses_explicit_fields() {
    status_strip strip;
    strip.set_variant(status_strip_variant::instruments);
    apply_presentation(
        strip, { material::felt, platform_profile::desktop_qt, {} },
        presentation_surface::instruments
    );
    const QList<status_field> fields { { QStringLiteral("Not parsed:  caption"),
                                         QStringLiteral("Active:  now"),
                                         {},
                                         status_kind::live },
                                       { QStringLiteral("Custom:  metric"),
                                         QStringLiteral("14"),
                                         QStringLiteral("/16"),
                                         {} } };
    const auto plain
        = QStringLiteral("Arbitrary accessible text without separators");
    strip.set_status(plain, fields);
    strip.set_readout(
        QStringLiteral("Interval:  400 ms"),
        { { QStringLiteral("Cadence"), QStringLiteral("400 ms"), {}, {} } }
    );
    QCOMPARE(strip.status_fields(), fields);
    QCOMPARE(strip.status_label()->text(), plain);
    auto* accessible
        = QAccessible::queryAccessibleInterface(strip.status_label());
    QVERIFY(accessible);
    QCOMPARE(accessible->text(QAccessible::Name), plain);
    strip.resize(900, 100);
    strip.show();
    QCoreApplication::processEvents();
    QVERIFY(!strip.grab().isNull());
    const auto status = strip.status_label();
    strip.set_status(
        QStringLiteral("Replaced"),
        { { QStringLiteral("Independent"), QStringLiteral("New"), {}, {} } }
    );
    QCOMPARE(strip.status_label(), status);
    QCOMPARE(strip.status_fields().front().value, QStringLiteral("New"));
    strip.set_status(QStringLiteral("Plain error"));
    QVERIFY(strip.status_fields().isEmpty());
    strip.set_variant(status_strip_variant::classic);
    QCOMPARE(strip.status_label()->text(), QStringLiteral("Plain error"));
}

void shared_ui_tests::status_strip_measures_before_layout() {
    for (const auto variant :
         { status_strip_variant::classic, status_strip_variant::instruments }) {
        QWidget window;
        QVBoxLayout layout(&window);
        status_strip strip(&window);
        layout.addWidget(&strip);
        strip.set_variant(variant);
        apply_presentation(
            strip, { material::felt, platform_profile::desktop_kde, {} },
            presentation_surface::instruments
        );
        const auto long_text
            = QStringLiteral("Long translated status:  ").repeated(8);
        strip.set_status(
            long_text,
            { { QStringLiteral("State"), long_text, {}, status_kind::live },
              { QStringLiteral("Metric"),
                QStringLiteral("14"),
                QStringLiteral("/16"),
                {} } }
        );
        strip.set_readout(
            QStringLiteral("Translated control interval: 735 ms"),
            { { QStringLiteral("Translated control interval"),
                QStringLiteral("735 ms"),
                {},
                {} } }
        );
        strip.control_slider()->setMaximumWidth(180);
        strip.progress_bar()->show();
        strip.trailing_label()->setText(QStringLiteral("00:01:05"));
        window.show();
        for (const bool visible : { true, false }) {
            strip.readout_label()->setVisible(visible);
            for (int width : { 1200, 640, 480, 320, 1200 }) {
                window.resize(width, 800);
                QCoreApplication::processEvents();
                const auto before = strip.status_label()->geometry();
                const auto measured
                    = strip.layout()->heightForWidth(strip.width());
                QCOMPARE(strip.status_label()->geometry(), before);
                QCOMPARE(window.width(), width);
                QVERIFY(measured > 0);
                QVERIFY(strip.height() >= measured);
                for (const auto* field :
                     { static_cast<QWidget*>(strip.status_label()),
                       static_cast<QWidget*>(strip.readout_label()),
                       static_cast<QWidget*>(strip.control_slider()),
                       static_cast<QWidget*>(strip.progress_bar()),
                       static_cast<QWidget*>(strip.trailing_label()) }) {
                    if (field->isHidden())
                        continue;
                    QVERIFY2(
                        strip.rect().contains(field->geometry()),
                        field->metaObject()->className()
                    );
                }
                QVERIFY(
                    strip.status_label()->height()
                    >= strip.status_label()->heightForWidth(
                        strip.status_label()->width()
                    )
                );
                if (variant == status_strip_variant::instruments
                    && width == 320)
                    QVERIFY(strip.status_label()->height() > 30);
            }
        }
    }
}

void shared_ui_tests::status_strip_preserves_control_and_scope() {
    QWidget window;
    QVBoxLayout layout(&window);
    status_strip strip(&window);
    layout.addWidget(&strip);
    auto* slider = strip.control_slider();
    slider->setRange(10, 900);
    slider->setValue(300);
    slider->setSingleStep(5);
    slider->setAccessibleName(QStringLiteral("Host interval"));
    strip.set_readout(
        QStringLiteral("Host interval: 300 ms"),
        { { QStringLiteral("Interval"), QStringLiteral("300 ms"), {}, {} } }
    );
    strip.set_status(
        QStringLiteral("Ready"),
        { { QStringLiteral("State"),
            QStringLiteral("Ready"),
            {},
            status_kind::live } }
    );
    strip.trailing_label()->setText(QStringLiteral("00:00"));
    window.resize(900, 140);
    window.show();
    slider->setFocus();
    QTRY_VERIFY(slider->hasFocus());
    QTest::keyClick(slider, Qt::Key_Right);
    QCOMPARE(slider->value(), 305);
    const auto original = slider;
    for (const auto material :
         { material::felt, material::slate, material::system }) {
        apply_presentation(
            window,
            { material, platform_profile::desktop_qt, { QColor("#104a78") } }
        );
        for (const auto variant : { status_strip_variant::instruments,
                                    status_strip_variant::classic }) {
            strip.set_variant(variant);
            QCoreApplication::processEvents();
            QCOMPARE(strip.control_slider(), original);
            QCOMPARE(slider->value(), 305);
            QCOMPARE(slider->minimum(), 10);
            QCOMPARE(slider->maximum(), 900);
            QCOMPARE(slider->singleStep(), 5);
            QVERIFY(slider->hasFocus());
            QCOMPARE(slider->accessibleName(), QStringLiteral("Host interval"));
            slider->setEnabled(false);
            QTest::keyClick(slider, Qt::Key_Right);
            QCOMPARE(slider->value(), 305);
            slider->setEnabled(true);
            slider->setFocus();
        }
    }
    strip.setLayoutDirection(Qt::LeftToRight);
    QCoreApplication::processEvents();
    const auto ltr = slider->geometry();
    strip.setLayoutDirection(Qt::RightToLeft);
    QCoreApplication::processEvents();
    QCOMPARE(slider->x(), strip.width() - ltr.right() - 1);
    QCOMPARE(slider->size(), ltr.size());
    QTest::keyClick(slider, Qt::Key_Right);
    QCOMPARE(slider->value(), 300);
    // The host supplies the range; the instrument must not overflow when
    // measuring any valid QSlider range.
    slider->setRange(
        std::numeric_limits<int>::min(), std::numeric_limits<int>::max()
    );
    slider->setValue(0);
    strip.set_variant(status_strip_variant::instruments);
    QVERIFY(!strip.grab().isNull());
}
