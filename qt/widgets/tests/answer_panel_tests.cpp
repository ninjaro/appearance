#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/answer_panel.hpp"
#include "shared_ui/qt/presentation.hpp"
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtTest>

using namespace shared_ui::qt;

namespace {
struct content {
    QSpinBox* input = new QSpinBox;
    QLabel* caption = new QLabel(QStringLiteral("Count"));
    QPushButton* check = new QPushButton(QStringLiteral("Check"));
    QPushButton* skip = new QPushButton(QStringLiteral("Skip"));
    QPushButton* proceed = new QPushButton(QStringLiteral("Continue"));
    QLabel* heading = new QLabel(QStringLiteral("Answer"));
    QLabel* message = new QLabel(QStringLiteral("A host-supplied outcome"));
    QPushButton* minus = new QPushButton(QStringLiteral("−1"));
    QPushButton* plus = new QPushButton(QStringLiteral("+1"));

    void configure(answer_panel& panel) const {
        input->setRange(-9999, 9999);
        panel.set_widgets(
            { caption, input, { check, skip }, heading, message, proceed }
        );
        panel.set_steps({ { minus, -1, false }, { plus, 1, false } });
        panel.set_available_area({ 720, 500 });
    }
};
}

void shared_ui_tests::answer_panel_composes_host_widgets() {
    for (const auto value :
         { material::system, material::felt, material::slate }) {
        QWidget host;
        auto* layout = new QVBoxLayout(&host);
        auto* panel = new answer_panel;
        layout->addWidget(panel);
        const content widgets;
        widgets.configure(*panel);
        widgets.input->setValue(-1234);
        widgets.input->setAccessibleName(QStringLiteral("Exact answer"));
        apply_presentation(host, { value, platform_profile::desktop_qt, {} });
        host.resize(900, 600);
        host.show();
        QCoreApplication::processEvents();
        const auto native_palette = QApplication::palette();
        for (const auto variant :
             { answer_variant::numeric, answer_variant::chips,
               answer_variant::numeric }) {
            panel->set_variants(variant, answer_feedback_variant::classic);
            QCoreApplication::processEvents();
            QCOMPARE(widgets.input->value(), -1234);
            QCOMPARE(widgets.input->minimum(), -9999);
            QCOMPARE(widgets.input->maximum(), 9999);
            QCOMPARE(
                widgets.input->accessibleName(), QStringLiteral("Exact answer")
            );
            const bool chips = variant == answer_variant::chips;
            const bool ring = chips && value == material::felt;
            QCOMPARE(panel->step_area()->isVisible(), chips);
            QCOMPARE(widgets.input->parentWidget() == panel->step_area(), ring);
            QVERIFY(widgets.input->isVisible());
            QCOMPARE(widgets.caption->buddy(), widgets.input);
            QCOMPARE(
                widgets.caption->maximumHeight(), ring ? 0 : QWIDGETSIZE_MAX
            );
        }
        apply_presentation(
            host, { material::system, platform_profile::desktop_qt, {} }
        );
        QCOMPARE(
            widgets.input->buttonSymbols(), QAbstractSpinBox::UpDownArrows
        );
        QVERIFY(widgets.input->styleSheet().isEmpty());
        apply_presentation(
            host, { material::felt, platform_profile::desktop_qt, {} }
        );
        auto scope = host.property("appearance_scope_object")
                         .value<QPointer<QObject>>();
        QVERIFY(scope);
        delete scope;
        QVERIFY(widgets.input->styleSheet().isEmpty());
        QCOMPARE(
            QApplication::palette(), native_palette
        ); // no process theme mutation
    }
    // Structural mobile control: no desktop ring/chip/stamp composition.
    // This is not Android device acceptance.
    answer_panel mobile;
    const content widgets;
    widgets.configure(mobile);
    const auto touch_sheet = QStringLiteral("QSpinBox { padding: 8px 12px; }");
    widgets.input->setStyleSheet(touch_sheet);
    widgets.input->setMinimumHeight(48);
    apply_presentation(
        mobile, { material::felt, platform_profile::android, {} }
    );
    mobile.set_variants(answer_variant::chips, answer_feedback_variant::stamp);
    mobile.set_feedback_fields(
        { { QStringLiteral("A"), QStringLiteral("1") },
          { QStringLiteral("B"), QStringLiteral("2") } }
    );
    QVERIFY(mobile.step_area()->isHidden());
    QVERIFY(mobile.feedback_band()->isHidden());
    QCOMPARE(widgets.input->buttonSymbols(), QAbstractSpinBox::UpDownArrows);
    QVERIFY(widgets.input->styleSheet().startsWith(touch_sheet));
    QCOMPARE(widgets.input->minimumHeight(), 48);
    // A profile-only update must propagate even if System's palette is equal.
    apply_presentation(
        mobile, { material::system, platform_profile::desktop_qt, {} }
    );
    QVERIFY(!mobile.step_area()->isHidden());
    apply_presentation(
        mobile, { material::system, platform_profile::android, {} }
    );
    QVERIFY(mobile.step_area()->isHidden());
}

void shared_ui_tests::answer_panel_preserves_exact_editors_and_focus() {
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    auto* panel = new answer_panel;
    layout->addWidget(panel);
    const content widgets;
    widgets.configure(*panel);
    auto* input = new QLineEdit;
    input->setAccessibleName(QStringLiteral("Signed integral draft"));
    panel->set_editor(input);
    apply_presentation(
        host, { material::felt, platform_profile::desktop_qt, {} }
    );
    host.resize(900, 600);
    host.show();
    host.activateWindow();
    QCoreApplication::processEvents();
    for (const auto& text : { QStringLiteral("9007199254740993"),
                              QStringLiteral("9223372036854775807"),
                              QStringLiteral("-9223372036854775808") }) {
        input->setText(text);
        for (const auto variant :
             { answer_variant::chips, answer_variant::numeric,
               answer_variant::chips }) {
            panel->set_variants(variant, answer_feedback_variant::stamp);
            panel->set_available_area({ 160, 120 });
            panel->set_available_area({ 720, 500 });
            QCOMPARE(input->text(), text);
        }
    }
    input->setFocus();
    QTest::keyClick(input, Qt::Key_Tab);
    QCOMPARE(QApplication::focusWidget(), widgets.minus);
    QTest::keyClick(widgets.minus, Qt::Key_Tab);
    QCOMPARE(QApplication::focusWidget(), widgets.plus);
    QSignalSpy clicked(widgets.plus, &QAbstractButton::clicked);
    QTest::keyClick(widgets.plus, Qt::Key_Return);
    QCOMPARE(clicked.size(), 1);
    QCOMPARE(
        input->text(), QStringLiteral("-9223372036854775808")
    ); // no implicit arithmetic
    QKeyEvent repeat(
        QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, {}, true
    );
    QApplication::sendEvent(widgets.plus, &repeat);
    QCOMPARE(clicked.size(), 1);
    panel->set_variants(
        answer_variant::numeric, answer_feedback_variant::classic
    );
    QCOMPARE(QApplication::focusWidget(), input);
    input->selectAll();
    QTest::keyClicks(input, "42");
    QCOMPARE(input->text(), QStringLiteral("42"));
    panel->set_variants(answer_variant::chips, answer_feedback_variant::stamp);
    widgets.plus->setEnabled(false);
    widgets.check->setEnabled(false);
    panel->set_available_area({ 180, 100 });
    QVERIFY(!widgets.plus->isEnabled() && !widgets.check->isEnabled());
    host.setLayoutDirection(Qt::RightToLeft);
    QCoreApplication::processEvents();
    QCOMPARE(input->text(), QStringLiteral("42"));
}

void shared_ui_tests::answer_panel_feedback_is_presentation_only() {
    answer_panel panel;
    const content widgets;
    widgets.configure(panel);
    apply_presentation(
        panel, { material::felt, platform_profile::desktop_qt, {} }
    );
    panel.resize(700, 350);
    panel.show();
    panel.set_variants(answer_variant::chips, answer_feedback_variant::stamp);
    panel.set_feedback_fields(
        { { QStringLiteral("YOU <"), QStringLiteral("−9223372036854775808") },
          { QStringLiteral("WAS &"), QStringLiteral("9223372036854775807") } }
    );
    panel.show_feedback(true);
    QCoreApplication::processEvents();
    QVERIFY(panel.feedback_band()->isVisible());
    QVERIFY(panel.feedback_band()->text().contains(
        QStringLiteral("−9223372036854775808")
    ));
    QVERIFY(panel.feedback_band()->text().contains(
        QStringLiteral("9223372036854775807")
    ));
    QVERIFY(panel.feedback_band()->text().contains(QStringLiteral("YOU &lt;")));
    QVERIFY(
        panel.feedback_band()->text().contains(QStringLiteral("WAS &amp;"))
    );
    QCOMPARE(
        widgets.message->text(), QStringLiteral("A host-supplied outcome")
    );
    widgets.proceed->setEnabled(false);
    panel.set_variants(
        answer_variant::numeric, answer_feedback_variant::classic
    );
    QVERIFY(panel.feedback_band()->isHidden());
    QVERIFY(widgets.heading->isHidden());
    QVERIFY(!widgets.proceed->isEnabled());
    panel.show_feedback(false);
    QVERIFY(widgets.input->isVisible());
    QVERIFY(!widgets.message->isVisible());
    panel.set_variants(answer_variant::chips, answer_feedback_variant::stamp);
    panel.show_feedback(true);
    apply_presentation(
        panel, { material::system, platform_profile::desktop_qt, {} }
    );
    QVERIFY(panel.feedback_band()->isHidden());
    QVERIFY(
        widgets.message->styleSheet().contains(QStringLiteral("border: 2px"))
    );
    panel.set_feedback_fields({});
    apply_presentation(
        panel, { material::felt, platform_profile::desktop_qt, {} }
    );
    QVERIFY(panel.feedback_band()->isHidden());
}

void shared_ui_tests::answer_panel_replaces_and_owns_editors() {
    QPointer<QLineEdit> replacement
        = new QLineEdit(QStringLiteral("unchanged"));
    QPointer<QSpinBox> original;
    {
        answer_panel panel;
        const content widgets;
        widgets.configure(panel);
        original = widgets.input;
        widgets.input->setValue(91);
        panel.set_editor(replacement);
        panel.show();
        QCoreApplication::processEvents();
        QVERIFY(original && original->isHidden());
        QCOMPARE(original->value(), 91);
        QVERIFY(replacement->isVisible());
        panel.set_editor(original);
        QVERIFY(replacement->isHidden());
        QCOMPARE(replacement->text(), QStringLiteral("unchanged"));
        QVERIFY(original->isVisible());
    }
    QVERIFY(!original && !replacement);
}
