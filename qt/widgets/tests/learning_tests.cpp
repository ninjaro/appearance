#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/learning_guide.hpp"
#include "shared_ui/qt/learning_spotlight.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QShortcut>
#include <QtTest>

using namespace shared_ui::qt;

namespace {
QScrollArea* containing_scroll(QWidget* child) {
    for (auto* parent = child->parentWidget(); parent;
         parent = parent->parentWidget())
        if (auto* area = qobject_cast<QScrollArea*>(parent))
            return area;
    return nullptr;
}
}

void shared_ui_tests::scrolling_past_a_lesson_does_not_start_it() {
    learning_guide guide(QStringLiteral("Example"), nullptr);
    guide.introduce(QString("Read this first. ").repeated(90), "Rules", true);
    guide.resize(320, 400);
    guide.show();
    QVERIFY(QTest::qWaitForWindowExposed(&guide));
    auto* start = guide.findChild<QAbstractButton*>("learning_start");
    QVERIFY(start);
    auto* area = containing_scroll(start);
    QVERIFY(area);
    auto* bar = area->verticalScrollBar();
    QTRY_VERIFY(bar->maximum() > 0);
    bar->setValue(bar->maximum());
    const int initial = bar->value();
    const auto point = start->mapTo(&guide, start->rect().center());
    QVERIFY(guide.rect().contains(point));
    QSignalSpy opened(&guide, &learning_guide::tutorial_requested);
    auto* device = QTest::createTouchDevice();
    QTest::touchEvent(&guide, device).press(0, point);
    for (int dy = 8; dy <= 96; dy += 8) {
        QTest::qWait(16);
        QTest::touchEvent(&guide, device).move(0, point + QPoint(0, dy));
    }
    QTest::touchEvent(&guide, device).release(0, point + QPoint(0, 96));
    QTRY_VERIFY(bar->value() < initial);
    QScroller::scroller(area->viewport())->stop();
    QCOMPARE(opened.size(), 0);
    QVERIFY(!start->isDown());

    bar->setValue(initial);
    QTest::touchEvent(&guide, device).press(0, point);
    QTest::touchEvent(&guide, device).release(0, point);
    QTRY_COMPARE(opened.size(), 1);
}

void shared_ui_tests::learning_targets_follow_the_surface_and_gate_input() {
    QPushButton surface;
    surface.resize(240, 160);
    QSignalSpy ordinary(&surface, &QAbstractButton::clicked);
    QShortcut shortcut(QKeySequence(Qt::Key_P), &surface);
    QSignalSpy shortcuts(&shortcut, &QShortcut::activated);
    learning_spotlight gate(surface);
    QSignalSpy actions(&gate, &learning_spotlight::activated);
    bool available = true;
    surface.show();
    gate.point_to(
        { { "First", [] { return QRectF(8, 8, 48, 48); } },
          { "Last", [&] {
               return available ? QRectF(surface.width() - 56, 8, 48, 48)
                                : QRectF {};
           } } }
    );
    QTRY_VERIFY(gate.hasFocus());
    QCOMPARE(gate.accessibleName(), QString("First"));
    QTest::mouseClick(&gate, Qt::LeftButton, {}, { 95, 25 });
    QTest::mouseClick(&surface, Qt::LeftButton);
    QTest::keyClick(&surface, Qt::Key_Space);
    QTest::keyClick(&gate, Qt::Key_P);
    QCOMPARE(ordinary.size(), 0);
    QCOMPARE(shortcuts.size(), 0);
    QCOMPARE(actions.size(), 0);

    QTest::mouseClick(&gate, Qt::LeftButton, {}, { 24, 24 });
    QCOMPARE(actions.takeFirst().front().toInt(), 0);
    QTest::mousePress(&gate, Qt::LeftButton, {}, { 208, 24 });
    surface.resize(330, 165);
    QCOMPARE(gate.geometry(), surface.rect());
    QTest::mouseRelease(&gate, Qt::LeftButton, {}, { 298, 24 });
    QTest::mouseClick(&gate, Qt::LeftButton, {}, { 208, 24 });
    QTest::mousePress(&gate, Qt::LeftButton, {}, { 24, 24 });
    QTest::mouseMove(&gate, { 100, 50 });
    QTest::mouseRelease(&gate, Qt::LeftButton, {}, { 24, 24 });
    QTest::mousePress(&gate, Qt::LeftButton, {}, { 24, 24 });
    QEvent inactive(QEvent::WindowDeactivate);
    QApplication::sendEvent(&gate, &inactive);
    QTest::mouseRelease(&gate, Qt::LeftButton, {}, { 24, 24 });
    QCOMPARE(actions.size(), 0);
    QTest::keyClick(&gate, Qt::Key_Right);
    QCOMPARE(gate.accessibleName(), QString("Last"));
    QTest::keyClick(&gate, Qt::Key_Enter);
    QCOMPARE(actions.takeFirst().front().toInt(), 1);
    auto* device = QTest::createTouchDevice();
    QTest::touchEvent(&gate, device).press(0, { 98, 24 });
    QTest::touchEvent(&gate, device).release(0, { 298, 24 });
    QTest::touchEvent(&gate, device).press(0, { 298, 24 });
    QTest::touchEvent(&gate, device).move(0, { 150, 48 });
    QTest::touchEvent(&gate, device).release(0, { 298, 24 });
    QCOMPARE(actions.size(), 0);
    QTest::touchEvent(&gate, device).press(0, { 298, 24 });
    QTest::touchEvent(&gate, device).release(0, { 298, 24 });
    QTRY_COMPARE(actions.size(), 1);
    QCOMPARE(actions.takeFirst().front().toInt(), 1);

    available = false;
    QTest::keyClick(&gate, Qt::Key_Space);
    QTest::mouseClick(&gate, Qt::LeftButton, {}, { 298, 24 });
    QCOMPARE(actions.size(), 0);
    gate.clear();
    QTest::mouseClick(&surface, Qt::LeftButton);
    QTest::keyClick(&surface, Qt::Key_P);
    QCOMPARE(ordinary.size(), 1);
    QCOMPARE(shortcuts.size(), 1);
}

void shared_ui_tests::learning_help_preserves_focus_and_controls() {
    QWidget owner;
    apply_presentation(
        owner, { material::felt, platform_profile::android, {} }
    );
    owner.show();
    learning_guide guide(QStringLiteral("Example"), &owner);
    auto palette = guide.palette();
    palette.setColor(QPalette::Window, Qt::white);
    guide.setPalette(palette);
    auto* surface = new QWidget;
    guide.set_exercise(*surface);
    guide.introduce(
        "A short exercise", QString("Read this rule. ").repeated(200), true
    );
    guide.show();
    auto control = [&](const char* name) {
        return guide.findChild<QAbstractButton*>(name);
    };
    QVERIFY(control("learning_reset")->isVisible());
    QCOMPARE(
        guide.grab().toImage().pixelColor(2, 2), touch_tokens_for(guide).ground
    );
    guide.show_step(2, 3, QString("Select the marked target. ").repeated(2));
    auto* gate = new learning_spotlight(*surface);
    gate->point_to({ { "Target", [] { return QRectF(20, 20, 48, 48); } } });
    QTRY_VERIFY(gate->hasFocus());
    // A drag starting on Previous must not retarget the next Space press.
    auto* previous = control("learning_previous");
    QTest::mousePress(previous, Qt::LeftButton);
    QTest::mouseRelease(previous, Qt::LeftButton, {}, { -2, -2 });
    QVERIFY(gate->hasFocus());
    QSignalSpy activation(gate, &learning_spotlight::activated);
    QTest::keyClick(guide.focusWidget(), Qt::Key_Space);
    QCOMPARE(activation.size(), 1);
    QTest::keyClick(gate, Qt::Key_Tab);
    QVERIFY(!gate->hasFocus());

    const auto initial = touch_text_scale();
    const auto reset = qScopeGuard([&] { set_touch_text_scale(initial); });
    for (auto scale : { 1.0, 1.7 }) {
        set_touch_text_scale(scale);
        for (auto size : { QSize(320, 592), QSize(640, 272) }) {
            guide.resize(size);
            QCoreApplication::processEvents();
            QCOMPARE(guide.size(), size);
            QVERIFY(surface->width() >= 240 && surface->height() >= 240);
            for (auto* button : guide.findChildren<QAbstractButton*>())
                if (button->isVisible())
                    QVERIFY2(
                        button->height() >= 44, qPrintable(button->objectName())
                    );
            auto* help = control("learning_help");
            help->setFocus();
            help->click();
            auto* text = guide.findChild<QLabel*>("learning_rulebook");
            QVERIFY(text->isVisible());
            QCoreApplication::processEvents();
            QVERIFY(!surface->isVisible());
            auto* back = control("learning_rules_back");
            auto* scroll = containing_scroll(text);
            QVERIFY(scroll && scroll->verticalScrollBar()->maximum() > 0);
            scroll->verticalScrollBar()->setValue(
                scroll->verticalScrollBar()->maximum()
            );
            QVERIFY(!back->visibleRegion().isEmpty());
            QTest::keyClick(&guide, Qt::Key_Back);
            QTRY_VERIFY(surface->isVisible());
            QVERIFY(help->hasFocus());
            QCOMPARE(
                guide.findChild<QLabel*>("learning_progress")->text(),
                QString("Step 2 of 3")
            );
        }
    }
    QTest::keyClick(&guide, Qt::Key_Escape);
    QVERIFY(!guide.isVisible());

    // On a resumed step the highlighted target owns keyboard focus. Android
    // Back must dismiss the guide once and leave the underlying window up.
    guide.show();
    gate->point_to({ { "Target", [] { return QRectF(20, 20, 48, 48); } } });
    QTRY_VERIFY(gate->hasFocus());
    QSignalSpy exits(&guide, &QDialog::rejected);
    QTest::keyClick(gate, Qt::Key_Back);
    QCOMPARE(exits.size(), 1);
    QVERIFY(!guide.isVisible());
    QVERIFY(owner.isVisible());
}
