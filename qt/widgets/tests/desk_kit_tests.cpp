#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/desk_kit.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QApplication>
#include <QLabel>
#include <QSignalSpy>
#include <QtTest>

using namespace shared_ui::qt;

void shared_ui_tests::desk_tokens_derive_from_the_dark_kit() {
    for (const auto value :
         { material::felt, material::slate, material::graphite }) {
        const auto touch = touch_tokens_for(value, QApplication::palette());
        const auto desk = desk_tokens_for(value, QApplication::palette());
        // Same kit: the desktop adds in-between tones only.
        QCOMPARE(desk.ground, touch.ground);
        QCOMPARE(desk.accent, touch.accent);
        QCOMPARE(desk.mono, touch.mono);
        QVERIFY(desk.hairline != desk.surface && desk.hairline != desk.line);
        QVERIFY(desk.recess.lightness() <= desk.surface.lightness());
        QVERIFY(desk.recess.lightness() >= desk.ground.lightness());
        // Captions stay readable on the nested groups they label.
        QVERIFY(contrast_ratio(desk.label, desk.recess) >= 4.5);
        QVERIFY(contrast_ratio(desk.on_accent, desk.accent) >= 4.5);
    }
}

void shared_ui_tests::desk_controls_choose_step_and_switch() {
    QWidget root;
    apply_presentation(
        root, { material::felt, platform_profile::desktop_qt, {} }
    );
    auto* choice = new desk_segmented(
        { QStringLiteral("Lives"), QStringLiteral("Block") }, &root
    );
    QSignalSpy chosen(choice, &desk_segmented::current_changed);
    QCOMPARE(choice->sizeHint().height(), 42);
    QTest::keyClick(choice, Qt::Key_Right);
    QCOMPARE(choice->current(), 1);
    QTest::keyClick(choice, Qt::Key_Right); // already last: no signal
    QCOMPARE(chosen.count(), 1);
    // A click on the first segment chooses it.
    QTest::mouseClick(
        choice, Qt::LeftButton, {}, QPoint(10, choice->height() / 2)
    );
    QCOMPARE(choice->current(), 0);
    QCOMPARE(chosen.count(), 2);

    auto* stepper = new desk_stepper(&root);
    stepper->set_range(1, 3);
    stepper->set_value(3);
    QSignalSpy stepped(stepper, &desk_stepper::value_changed);
    QTest::keyClick(stepper, Qt::Key_Up); // at maximum: nothing
    QCOMPARE(stepped.count(), 0);
    QTest::keyClick(stepper, Qt::Key_Down);
    QCOMPARE(stepper->value(), 2.0);
    QCOMPARE(stepped.count(), 1);
    stepper->set_value(99); // the host's value is clamped, never emitted
    QCOMPARE(stepper->value(), 3.0);
    QCOMPARE(stepped.count(), 1);

    auto* toggle = new desk_switch(&root);
    QCOMPARE(toggle->sizeHint(), QSize(44, 26));
    QVERIFY(toggle->isCheckable());
    toggle->click();
    QVERIFY(toggle->isChecked());
}

void shared_ui_tests::desk_rows_draw_text_in_window_text() {
    QWidget root;
    apply_presentation(
        root, { material::felt, platform_profile::desktop_qt, {} }
    );
    auto* row = new desk_row_button(&root);
    auto* label = desk_text(
        QStringLiteral("Hi-Lo"), 15, QFont::DemiBold, touch_face::sans,
        touch_ink::text, row
    );
    row->adopt_children();
    // Children of a button would otherwise paint in ButtonText.
    QCOMPARE(label->foregroundRole(), QPalette::WindowText);
    QVERIFY(label->testAttribute(Qt::WA_TransparentForMouseEvents));
    auto* list = new desk_list(&root);
    auto* first = list->add_row(QStringLiteral("Penalty"));
    auto* second
        = list->add_row(QStringLiteral("Lives"), QStringLiteral("1 to 12"));
    QVERIFY(first->hint_label()->isHidden());
    QVERIFY(!second->hint_label()->isHidden());
}
