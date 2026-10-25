#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

#include <QAccessible>
#include <QAction>
#include <QCheckBox>
#include <QLabel>
#include <QMenu>
#include <QSignalSpy>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>

#include <memory>

using shared_ui::qt::action_group;
using shared_ui::qt::action_variant;
using shared_ui::qt::glyph;
using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::settings_section;
using shared_ui::qt::status_kind;
using shared_ui::qt::stepper;
using shared_ui::qt::toggle_switch;

void shared_ui_tests::action_group_updates_after_layout_and_icon_changes() {
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    auto* group = new action_group(&host);
    layout->addWidget(group);
    QAction details(QStringLiteral("Details"), &host);
    QAction copy(QStringLiteral("Copy"), &host);
    const auto icon = shared_ui::qt::glyph_icon(glyph::plus, Qt::black, 16);
    details.setIcon(icon);
    details.setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    host.addAction(&details);
    copy.setCheckable(true);
    copy.setIcon(icon);
    group->set_actions({ &details, &copy });
    group->set_overflow(shared_ui::qt::action_overflow::host);
    group->set_variant(action_variant::compact);
    host.resize(180, 80);
    host.show();
    QCoreApplication::processEvents();
    auto* button = group->button_for(&details);
    host.activateWindow();
    button->setFocus();
    QCoreApplication::processEvents();
    QVERIFY(button->hasFocus());
    const int square = button->width();
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
    for (const auto& text :
         { QStringLiteral("Info"), QStringLiteral("Details about this card"),
           QStringLiteral("Details") }) {
        details.setText(text);
        details.setIcon({});
        QCoreApplication::processEvents();
        layout->activate();
        QCOMPARE(group->button_for(&details), button);
        QVERIFY(button->hasFocus());
        QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextOnly);
        QCOMPARE(button->accessibleName(), text);
        QCOMPARE(button->text(), details.iconText());
        QCOMPARE(button->maximumWidth(), QWIDGETSIZE_MAX);
        QVERIFY(group->geometry().width() >= group->minimumSizeHint().width());
        if (text.size() > 8)
            QVERIFY(group->sizeHint().width() > square * 2);
        details.setIcon(icon);
        QCoreApplication::processEvents();
        QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
        QCOMPARE(button->width(), square);
    }
    copy.setChecked(true);
    QVERIFY(group->button_for(&copy)->isChecked());
    for (const auto& text : { QStringLiteral("Cancel"), QStringLiteral("Set"),
                              QStringLiteral("Copy") }) {
        copy.setText(text);
        copy.setIcon({});
        QCoreApplication::processEvents();
        auto* command = group->button_for(&copy);
        QCOMPARE(command->toolButtonStyle(), Qt::ToolButtonTextOnly);
        QCOMPARE(command->accessibleName(), text);
        QVERIFY(command->isChecked());
        copy.setIcon(icon);
        QCoreApplication::processEvents();
        QCOMPARE(command->toolButtonStyle(), Qt::ToolButtonIconOnly);
        QVERIFY(button->hasFocus());
    }
    QCOMPARE(details.shortcut(), QKeySequence(Qt::CTRL | Qt::Key_D));
    group->set_overflow(shared_ui::qt::action_overflow::menu);
    copy.setIcon({});
    copy.setPriority(QAction::LowPriority);
    QVERIFY(group->overflow_actions().contains(&copy));
    copy.setPriority(QAction::NormalPriority);
    host.resize(800, 100);
    QCoreApplication::processEvents();
    QVERIFY(!group->overflow_actions().contains(&copy));
    copy.setVisible(false);
    QCoreApplication::processEvents();
    QVERIFY(!group->actions_shown().contains(&copy));
    copy.setVisible(true);
    QCoreApplication::processEvents();
    QVERIFY(group->actions_shown().contains(&copy));
    QSignalSpy triggered(&copy, &QAction::triggered);
    group->button_for(&copy)->click();
    QCOMPARE(triggered.count(), 1);
    QSignalSpy details_triggered(&details, &QAction::triggered);
    QTest::keyClick(&host, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(details_triggered.count(), 1);
}

namespace {
// Four host commands; the host keeps them alive, as a window would.
struct toolbar {
    QWidget host;
    QList<QAction*> actions;

    toolbar() {
        for (const char* text : { "Pause", "New game", "Finish", "Settings" })
            actions.append(new QAction(QString::fromLatin1(text), &host));
    }
};

QSet<QAction*> reachable(const action_group& group) {
    QSet<QAction*> all;
    for (QAction* a : group.actions_shown())
        all.insert(a);
    for (QAction* a : group.overflow_actions())
        all.insert(a);
    return all;
}

QAccessible::Role role_of(QObject* object) {
    QAccessibleInterface* face = QAccessible::queryAccessibleInterface(object);
    return face ? face->role() : QAccessible::NoRole;
}
} // namespace

void shared_ui_tests::status_colors_are_readable() {
    for (const material m :
         { material::system, material::felt, material::slate }) {
        const auto tokens = shared_ui::qt::tokens_for(
            m, platform_profile::desktop_qt, QPalette()
        );
        for (const status_kind kind :
             { status_kind::positive, status_kind::negative,
               status_kind::warning, status_kind::progress,
               status_kind::neutral, status_kind::live }) {
            const auto c = shared_ui::qt::status_colors_for(kind, tokens);
            QVERIFY2(
                shared_ui::qt::contrast_ratio(c.ink, c.fill) >= 4.5,
                qPrintable(QStringLiteral("material %1 kind %2")
                               .arg(static_cast<int>(m))
                               .arg(static_cast<int>(kind)))
            );
            // Warning differs by shape, not by colour alone.
            QCOMPARE(c.dashed, kind == status_kind::warning);
        }
    }
    shared_ui::qt::status_badge badge(
        status_kind::negative, QStringLiteral("Wrong")
    );
    QCOMPARE(badge.accessibleName(), QStringLiteral("Wrong"));
    badge.set_status(status_kind::positive, QStringLiteral("Correct"));
    QCOMPARE(badge.accessibleName(), QStringLiteral("Correct"));
    QVERIFY(badge.sizeHint().width() > 0);
}

void shared_ui_tests::action_group_keeps_every_action_reachable() {
    toolbar host;
    host.actions[3]->setVisible(false);
    action_group group;
    group.set_actions(host.actions);
    group.show();
    group.resize(2000, group.sizeHint().height());
    QCOMPARE(group.actions_shown().size(), 3);
    QVERIFY(group.overflow_actions().isEmpty());
    QVERIFY(group.overflow_button()->isHidden());

    QSignalSpy moved(&group, &action_group::overflow_changed);
    group.resize(group.minimumSizeHint().width(), group.sizeHint().height());
    QVERIFY(!group.overflow_actions().isEmpty());
    QVERIFY(!group.overflow_button()->isHidden());
    QVERIFY(moved.count() > 0);
    const QSet<QAction*> expected { host.actions[0], host.actions[1],
                                    host.actions[2] };
    QCOMPARE(reachable(group), expected);
    // The menu offers exactly the overflow, and the hidden command nowhere.
    QCOMPARE(
        group.overflow_button()->menu()->actions(), group.overflow_actions()
    );
    QVERIFY(!reachable(group).contains(host.actions[3]));
    QCOMPARE(role_of(&group), QAccessible::ToolBar);
    QCOMPARE(
        group.overflow_button()->accessibleName(),
        QStringLiteral("More actions")
    );
}

void shared_ui_tests::action_group_compact_follows_priority() {
    toolbar host;
    host.actions[0]->setIcon(
        shared_ui::qt::glyph_icon(glyph::pause, Qt::black)
    );
    host.actions[1]->setIcon(shared_ui::qt::glyph_icon(glyph::plus, Qt::black));
    host.actions[2]->setPriority(QAction::LowPriority);
    action_group group;
    group.set_actions(host.actions);
    group.set_variant(action_variant::compact);
    group.show();
    group.resize(2000, group.sizeHint().height());
    // Icons go icon-only, short text stays, low priority gives way.
    QCOMPARE(group.buttons()[0]->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(group.buttons()[3]->toolButtonStyle(), Qt::ToolButtonTextOnly);
    QCOMPARE(group.overflow_actions(), QList<QAction*> { host.actions[2] });
    QCOMPARE(group.actions_shown().size(), 3);
    // An icon-only button still carries the command's name.
    QCOMPARE(group.buttons()[0]->text(), QStringLiteral("Pause"));
}

void shared_ui_tests::action_group_follows_host_actions() {
    toolbar host;
    action_group group;
    group.set_actions(host.actions);
    group.show();
    group.resize(2000, group.sizeHint().height());
    host.actions[2]->setEnabled(false);
    QVERIFY(!group.buttons()[2]->isEnabled());
    QSignalSpy triggered(host.actions[1], &QAction::triggered);
    QTest::mouseClick(group.buttons()[1], Qt::LeftButton);
    QCOMPARE(triggered.count(), 1);
    host.actions[1]->setText(QStringLiteral("Restart"));
    QCOMPARE(group.buttons()[1]->text(), QStringLiteral("Restart"));
}

void shared_ui_tests::action_group_survives_owned_actions() {
    auto group = std::make_unique<action_group>();
    QList<QAction*> owned;
    for (int i = 0; i < 3; ++i)
        owned.append(new QAction(QStringLiteral("a%1").arg(i), group.get()));
    group->set_actions(owned);
    delete owned.takeLast();
    QCOMPARE(group->buttons().size(), 2);
    // Deleting the group deletes its child actions without calling back in.
    group.reset();
    QVERIFY(true);
}

void shared_ui_tests::action_pills_fall_back_on_system() {
    QVERIFY(!shared_ui::qt::action_variant_available(
        action_variant::pills, material::system
    ));
    QCOMPARE(
        shared_ui::qt::resolve_action_variant(
            action_variant::pills, material::system
        ),
        action_variant::labelled
    );
    toolbar host;
    action_group group;
    group.set_actions(host.actions);
    group.set_variant(action_variant::pills);
    QCOMPARE(group.variant(), action_variant::labelled);
    QVERIFY(group.styleSheet().isEmpty());
    group.set_presentation(material::felt, platform_profile::desktop_qt);
    QCOMPARE(group.variant(), action_variant::pills);
    QVERIFY(!group.styleSheet().isEmpty());
    group.set_presentation(material::felt, platform_profile::android);
    for (const QToolButton* button : group.buttons())
        QVERIFY(button->minimumHeight() >= 48);
}

void shared_ui_tests::stepper_clamps_and_steps() {
    stepper control;
    control.set_range(1, 8);
    control.set_value(6);
    control.setAccessibleName(QStringLiteral("Decks"));
    QSignalSpy changed(&control, &stepper::value_changed);
    control.show();
    QTest::keyClick(&control, Qt::Key_Up);
    QCOMPARE(control.value(), 7.0);
    QTest::keyClick(&control, Qt::Key_End);
    QCOMPARE(control.value(), 8.0);
    QTest::keyClick(&control, Qt::Key_Up);
    QCOMPARE(control.value(), 8.0);
    QTest::keyClick(&control, Qt::Key_Home);
    QCOMPARE(control.value(), 1.0);
    QTest::keyClick(&control, Qt::Key_PageUp);
    QCOMPARE(control.value(), 8.0);
    QCOMPARE(changed.count(), 4);
    control.set_value(42);
    QCOMPARE(control.value(), 8.0);

    QAccessibleInterface* face
        = QAccessible::queryAccessibleInterface(&control);
    QVERIFY(face);
    QCOMPARE(face->role(), QAccessible::SpinBox);
    QCOMPARE(face->text(QAccessible::Name), QStringLiteral("Decks"));
    QCOMPARE(face->text(QAccessible::Value), control.text());

    control.set_decimals(2);
    control.set_range(0, 1);
    control.set_step(0.05);
    control.set_value(0.5);
    QTest::keyClick(&control, Qt::Key_Down);
    QCOMPARE(control.text(), control.locale().toString(0.45, 'f', 2));
    QCOMPARE(shared_ui::qt::control_extent(platform_profile::desktop_qt), 26);
    control.set_presentation(material::felt, platform_profile::android);
    QCOMPARE(control.sizeHint().height(), 48);
}

void shared_ui_tests::stepper_mirrors_arrow_keys() {
    stepper control;
    control.set_range(0, 10);
    control.set_value(5);
    control.show();
    QTest::keyClick(&control, Qt::Key_Right);
    QCOMPARE(control.value(), 6.0);
    control.setLayoutDirection(Qt::RightToLeft);
    QTest::keyClick(&control, Qt::Key_Right);
    QCOMPARE(control.value(), 5.0);
}

void shared_ui_tests::toggle_switch_is_a_check_box() {
    toggle_switch toggle(QStringLiteral("Infinite shoe"));
    toggle.show();
    QVERIFY(toggle.isCheckable());
    QCOMPARE(role_of(&toggle), QAccessible::CheckBox);
    QTest::mouseClick(&toggle, Qt::LeftButton);
    QVERIFY(toggle.isChecked());
    QTest::keyClick(&toggle, Qt::Key_Space);
    QVERIFY(!toggle.isChecked());
    toggle.set_presentation(material::felt, platform_profile::android);
    QVERIFY(toggle.sizeHint().height() >= 48);
}

void shared_ui_tests::settings_section_reports_host_errors() {
    settings_section section(QStringLiteral("Slot 03"));
    auto* decks = new stepper;
    auto* shoe = new toggle_switch;
    const int row = section.add_row(QStringLiteral("Decks"), decks);
    section.add_row(QStringLiteral("Infinite shoe"), shoe);
    QCOMPARE(section.row_count(), 2);
    QCOMPARE(section.label(row)->buddy(), decks);
    QVERIFY(section.isAncestorOf(decks));
    QCOMPARE(decks->accessibleName(), QStringLiteral("Decks"));
    QCOMPARE(role_of(&section), QAccessible::Grouping);
    QCOMPARE(section.accessibleName(), QStringLiteral("Slot 03"));

    const QString message = QStringLiteral("The host accepts 1–8 decks.");
    section.set_row_error(row, message);
    QCOMPARE(section.row_error(row), message);
    QVERIFY(decks->accessibleDescription().contains(message));
    section.set_row_error(row, {});
    QVERIFY(section.row_error(row).isEmpty());
    QVERIFY(decks->accessibleDescription().isEmpty());

    QVERIFY(!section.on_card());
    section.set_presentation(material::felt, platform_profile::desktop_qt);
    QVERIFY(section.on_card());
    // Felt keeps the title's text for assistive technology.
    QCOMPARE(section.accessibleName(), QStringLiteral("Slot 03"));
}

void shared_ui_tests::readable_on_reaches_contrast() {
    const auto felt = shared_ui::qt::tokens_for(
        material::felt, platform_profile::desktop_qt, QPalette()
    );
    // Felt's pale error colour is unreadable on its paper as is.
    QVERIFY(shared_ui::qt::contrast_ratio(felt.negative, felt.card) < 4.5);
    const QColor error = shared_ui::qt::readable_on(felt.negative, felt.card);
    QVERIFY(shared_ui::qt::contrast_ratio(error, felt.card) >= 4.5);
    // Already readable colours are kept.
    QCOMPARE(
        shared_ui::qt::readable_on(Qt::black, Qt::white), QColor(Qt::black)
    );
}

void shared_ui_tests::glyph_icons_render() {
    const QIcon icon = shared_ui::qt::glyph_icon(glyph::check, Qt::black, 16);
    QVERIFY(!icon.isNull());
    const QImage normal = icon.pixmap(16).toImage();
    const QImage disabled = icon.pixmap(16, QIcon::Disabled).toImage();
    bool inked = false;
    for (int y = 0; y < normal.height() && !inked; ++y)
        for (int x = 0; x < normal.width() && !inked; ++x)
            inked = qAlpha(normal.pixel(x, y)) > 128;
    QVERIFY(inked);
    QVERIFY(normal != disabled);
}

void shared_ui_tests::action_group_presents_slot_commands() {
    // A host whose crowded slots open a separate window: Kcuckoounter's
    // Details, Swap, Copy and Copy all, with Copy all's scope kept beside its
    // icon in the compact column (its platform icon equals Copy's).
    QWidget host;
    QList<QAction*> actions;
    for (const char* name :
         { "slot_details", "slot_swap", "slot_copy", "slot_copy_all" }) {
        auto* action = new QAction(QString::fromLatin1(name).mid(5), &host);
        action->setObjectName(QString::fromLatin1(name));
        action->setIcon(shared_ui::qt::glyph_icon(glyph::plus, Qt::black, 14));
        action->setToolTip(action->text() + QStringLiteral(" description"));
        actions.append(action);
    }
    actions[1]->setCheckable(true);
    actions[1]->setChecked(true);
    action_group group(&host);
    group.set_actions(actions);
    group.set_overflow(shared_ui::qt::action_overflow::host);
    group.set_icons_visible(true);
    group.set_compact_text(actions[3], QStringLiteral("All"));
    // Buttons are named after their actions and follow them.
    auto* details = host.findChild<QToolButton*>("slot_details_button");
    QVERIFY(details && details == group.button_for(actions[0]));
    QCOMPARE(details->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    actions[0]->setText(QStringLiteral("Info"));
    QCOMPARE(details->accessibleName(), QStringLiteral("Info"));
    // The host's fallback, not a menu: nothing overflows and the minimum is
    // the full extent, so the host can tell when to move everything.
    group.resize(40, 30);
    QVERIFY(group.overflow_actions().isEmpty());
    QVERIFY(group.overflow_button()->isHidden());
    QCOMPARE(group.minimumSizeHint(), group.sizeHint());

    group.set_variant(action_variant::compact);
    group.set_orientation(Qt::Vertical);
    host.show();
    group.resize(group.sizeHint());
    auto* all = group.button_for(actions[3]);
    QCOMPARE(details->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(all->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    QCOMPARE(all->text(), QStringLiteral("All"));
    QCOMPARE(all->accessibleName(), QStringLiteral("copy_all"));
    // A column: one left edge, rising y, never narrower than the style draws.
    int y = -1;
    for (QAction* action : actions) {
        auto* button = group.button_for(action);
        QVERIFY(button->isVisible());
        QCOMPARE(button->x(), details->x());
        QVERIFY(button->y() > y);
        y = button->y();
        QVERIFY(button->width() >= button->minimumSizeHint().width());
    }
    QVERIFY(group.sizeHint().height() > group.sizeHint().width());
    // Checked state and enablement stay the host's, across forms.
    QVERIFY(group.button_for(actions[1])->isChecked());
    for (const auto variant : { action_variant::labelled, action_variant::pills,
                                action_variant::compact }) {
        group.set_variant(variant);
        for (const material m :
             { material::system, material::felt, material::slate }) {
            group.set_presentation(m, platform_profile::desktop_qt);
            QVERIFY(group.button_for(actions[1])->isChecked());
            QVERIFY(!group.button_for(actions[2])->isChecked());
        }
    }
    actions[2]->setVisible(false);
    QVERIFY(group.button_for(actions[2])->isHidden());
    QVERIFY(!group.actions_shown().contains(actions[2]));
    group.set_compact_text(actions[3], {});
    QCOMPARE(all->toolButtonStyle(), Qt::ToolButtonIconOnly);
}

void shared_ui_tests::settings_errors_restore_host_metadata() {
    using namespace shared_ui::qt;
    settings_section section(QStringLiteral("Input"));
    auto* field = new QLineEdit;
    field->setToolTip(QStringLiteral("Original help"));
    field->setAccessibleDescription(QStringLiteral("Original description"));
    const auto original = QStringLiteral("QLineEdit { padding: 3px; }");
    field->setStyleSheet(original);
    QFont native_font = section.font();
    native_font.setPointSize(17);
    section.setFont(native_font);
    const int row = section.add_row(QStringLiteral("Name"), field);
    section.set_row_error(row, QStringLiteral("<bad>: duplicate"));
    QCOMPARE(section.error_label(row)->textFormat(), Qt::PlainText);
    QCOMPARE(
        section.error_label(row)->font().pointSize(), native_font.pointSize()
    );
    QVERIFY(field->property("invalid").toBool());
    QVERIFY(field->accessibleDescription().contains(
        QStringLiteral("Original description")
    ));
    QVERIFY(field->accessibleDescription().contains(
        QStringLiteral("<bad>: duplicate")
    ));
    QVERIFY(field->styleSheet().contains(original));
    for (const auto material :
         { material::felt, material::slate, material::system }) {
        section.set_presentation(material, platform_profile::desktop_qt);
        QVERIFY(field->property("invalid").toBool());
        QVERIFY(!section.error_label(row)->text().isEmpty());
    }
    section.set_row_error(row, {});
    QCOMPARE(field->styleSheet(), original);
    QCOMPARE(field->toolTip(), QStringLiteral("Original help"));
    QCOMPARE(
        field->accessibleDescription(), QStringLiteral("Original description")
    );
    QVERIFY(!field->property("invalid").toBool());
    field->setAccessibleDescription(QStringLiteral("New host description"));
    section.set_row_error(row, QStringLiteral("Retry"));
    section.set_row_error(row, {});
    QCOMPARE(
        field->accessibleDescription(), QStringLiteral("New host description")
    );
}

void shared_ui_tests::settings_forms_wrap_hide_and_own_fields() {
    using namespace shared_ui::qt;
    auto* window = new QWidget;
    auto* layout = new QVBoxLayout(window);
    auto* section = new settings_section(QStringLiteral("Settings"), window);
    layout->addWidget(section);
    section->set_fields_expanding(true);
    auto* summary = new QLabel(QStringLiteral("Full-width summary"));
    section->add_full_width_row(summary);
    QPointer<QLineEdit> field = new QLineEdit;
    field->setMinimumWidth(80);
    field->setText(QStringLiteral("Retained draft"));
    const int row = section->add_row(
        QStringLiteral("Long translated field caption ").repeated(5), field
    );
    auto* spin = new QSpinBox;
    spin->setValue(16);
    section->add_row(QStringLiteral("Count"), spin);
    field->setEnabled(false);
    window->resize(240, 500);
    window->show();
    QCoreApplication::processEvents();
    QCOMPARE(window->width(), 240);
    QCOMPARE(summary->x(), section->label(row)->x());
    QVERIFY(section->isAncestorOf(field));
    QVERIFY(section->rect().contains(
        QRect(field->mapTo(section, QPoint()), field->size())
    ));
    const auto ltr = field->geometry();
    window->setLayoutDirection(Qt::RightToLeft);
    QCoreApplication::processEvents();
    QCOMPARE(field->width(), ltr.width());
    QCOMPARE(field->x(), field->parentWidget()->width() - ltr.right() - 1);
    section->set_row_error(row, QStringLiteral("Host error"));
    section->set_field_visible(field, false);
    QVERIFY(field->isHidden());
    QVERIFY(section->label(row)->isHidden());
    QVERIFY(section->error_label(row)->isHidden());
    section->set_field_visible(field, true);
    QVERIFY(!field->isHidden());
    QVERIFY(!section->error_label(row)->isHidden());
    QVERIFY(!field->isEnabled());
    QCOMPARE(field->text(), QStringLiteral("Retained draft"));
    QCOMPARE(spin->value(), 16);
    delete window;
    QVERIFY(field.isNull());
}
