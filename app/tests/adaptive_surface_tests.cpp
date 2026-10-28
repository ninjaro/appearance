#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/adaptive_surface.hpp"
#include "shared_ui/qt/editor_panel.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include <QAccessible>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>

using namespace shared_ui::qt;

void shared_ui_tests::adaptive_surface_preserves_content_and_permissions() {
    QWidget home;
    auto* content = new QWidget(&home);
    auto* column = new QVBoxLayout(content);
    auto* input = new QLineEdit(QStringLiteral("unsaved draft"), content);
    input->setMinimumWidth(220);
    column->addWidget(input);
    auto* command = new QPushButton(QStringLiteral("Host command"), content);
    column->addWidget(command);
    QSignalSpy clicks(command, &QPushButton::clicked);
    adaptive_surface surface(home, *content);
    surface.set_description(
        QStringLiteral("…"), QStringLiteral("Show controls")
    );
    surface.set_preferred_focus(input);
    home.resize(600, 400);
    home.show();
    surface.place_in(home.rect());
    QVERIFY(content->isVisible());
    QVERIFY(!surface.trigger()->isVisible());
    input->setFocus();
    home.resize(90, 60);
    surface.place_in(home.rect(), true, false);
    QVERIFY(surface.trigger()->isVisible());
    QVERIFY(!surface.trigger()->isEnabled());
    surface.open();
    QVERIFY(!surface.window());
    surface.place_in(home.rect());
    bool permitted = false;
    surface.set_open_permission([&permitted] { return permitted; });
    surface.trigger()->click();
    QVERIFY(!surface.window()); // live permission, not cached display state
    permitted = true;
    surface.open();
    auto* window = surface.window();
    QVERIFY(window && window->isVisible());
    QCOMPARE(content->parentWidget(), window);
    QCOMPARE(input->text(), QStringLiteral("unsaved draft"));
    QCOMPARE(
        surface.trigger()->accessibleName(), QStringLiteral("Show controls")
    );
    QVERIFY(QAccessible::queryAccessibleInterface(surface.trigger()));
    command->click();
    QCOMPARE(clicks.size(), 1);
    home.resize(600, 400);
    surface.place_in(home.rect());
    QCOMPARE(surface.window(), window); // resize never steals the live draft
    window->reject();
    QVERIFY(!surface.window());
    QCOMPARE(content->parentWidget(), &home);
    QVERIFY(content->isVisible());
    QCOMPARE(input->text(), QStringLiteral("unsaved draft"));
    QCOMPARE(clicks.size(), 1);

    QWidget owner;
    auto* direct = new QLineEdit(&owner);
    owner.resize(300, 100);
    direct->setMinimumWidth(owner.width() + 1);
    adaptive_surface single(owner, *direct);
    single.set_preferred_focus(direct);
    owner.show();
    single.place_in(owner.rect());
    QVERIFY(single.trigger()->isVisible());
    single.open();
    QVERIFY(single.window());
    single.window()->activateWindow();
    QTRY_VERIFY(direct->hasFocus());
}

void shared_ui_tests::adaptive_surface_repeated_layout_and_scopes() {
    QWidget home;
    auto* content = new QWidget(&home);
    auto* column = new QVBoxLayout(content);
    auto* input = new QLineEdit(content);
    input->setMinimumWidth(180);
    column->addWidget(input);
    adaptive_surface surface(home, *content);
    home.show();
    for (auto value : { material::system, material::felt, material::slate }) {
        home.setLayoutDirection(Qt::RightToLeft);
        apply_presentation(home, { value, platform_profile::desktop_qt, {} });
        for (int i = 0; i < 4; ++i) {
            home.resize(90, 60);
            surface.place_in(home.rect());
            surface.open();
            QVERIFY(surface.window());
            QCOMPARE(presentation_for(*input).value, value);
            const auto changed
                = value == material::slate ? material::felt : material::slate;
            apply_presentation(
                home, { changed, platform_profile::desktop_qt, {} }
            );
            QTRY_COMPARE(presentation_for(*input).value, changed);
            apply_presentation(
                home, { value, platform_profile::desktop_qt, {} }
            );
            QTRY_COMPARE(presentation_for(*input).value, value);
            surface.window()->reject();
            home.resize(600, 400);
            surface.place_in(home.rect());
            QCOMPARE(presentation_for(*input).value, value);
            QVERIFY(content->isVisible());
            QVERIFY(!surface.trigger()->isVisible());
        }
    }
    surface.place_in(home.rect(), false, false);
    QVERIFY(!content->isVisible() && !surface.trigger()->isVisible());
}

void shared_ui_tests::adaptive_surface_teardown_is_safe() {
    auto* home = new QWidget;
    auto* content = new QLineEdit(home);
    content->setMinimumWidth(200);
    auto* surface = new adaptive_surface(*home, *content);
    home->resize(80, 60);
    home->show();
    surface->place_in(home->rect());
    surface->open();
    QPointer<QWidget> retained(content);
    QPointer<QDialog> window(surface->window());
    QVERIFY(window);
    delete home;
    QVERIFY(!retained && !window);

    QWidget other;
    auto* value = new QLineEdit(&other);
    value->setMinimumWidth(200);
    auto* attachment = new adaptive_surface(other, *value);
    other.resize(80, 60);
    attachment->place_in(other.rect());
    attachment->open();
    QPointer<QDialog> detached(attachment->window());
    delete value;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!detached);
    delete attachment;

    auto* owner = new QWidget;
    QPointer<editor_panel> panel = new editor_panel(owner);
    panel->set_content(new QLineEdit(QStringLiteral("owned draft")));
    panel->place_in(QRect(0, 0, 1, 1));
    QPointer<QDialog> editor_window(panel->detached_window());
    QVERIFY(editor_window);
    delete owner; // the attachment and window have different child order
    QVERIFY(!panel && !editor_window);

    auto* self = new QLineEdit;
    self->setMinimumWidth(200);
    auto* self_host
        = new adaptive_surface(*self, *self, surface_overflow::window);
    self_host->place_in(QRect(0, 0, 1, 1));
    QPointer<QDialog> unparented(self_host->window());
    QVERIFY(unparented);
    delete self;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!unparented);
}

void shared_ui_tests::settings_compound_rows_follow_profile() {
    settings_section section(QStringLiteral("Long translated section"));
    auto* control = section.add_control<QLineEdit>(
        QStringLiteral("Value"), QStringLiteral("host_value"),
        QStringLiteral("Host guidance")
    );
    QCOMPARE(control->objectName(), QStringLiteral("host_value"));
    QCOMPARE(control->accessibleDescription(), QStringLiteral("Host guidance"));
    section.set_row_error(0, QStringLiteral("Invalid value"));
    section.set_row_error(0, {});
    QCOMPARE(control->accessibleDescription(), QStringLiteral("Host guidance"));
    auto* first = new QRadioButton(QStringLiteral("First choice"));
    auto* second = new QRadioButton(QStringLiteral("Second choice"));
    first->setMinimumHeight(25);
    const int row
        = section.add_inline_row(QStringLiteral("Choice"), { first, second });
    QCOMPARE(section.field(row)->focusProxy(), first);
    auto* note = section.add_message(QStringLiteral("<plain guidance>"));
    QCOMPARE(note->textFormat(), Qt::PlainText);
    section.setLayoutDirection(Qt::RightToLeft);
    for (auto value : { material::system, material::felt, material::slate }) {
        section.set_presentation(value, platform_profile::android);
        section.show();
        QCoreApplication::processEvents();
        QVERIFY(first->minimumHeight() >= 48);
        QVERIFY(second->geometry().top() >= first->geometry().bottom());
        section.set_row_error(row, QStringLiteral("Host validation failed"));
        QVERIFY(!section.error_label(row)->isHidden());
        section.set_field_visible(section.field(row), false);
        QVERIFY(section.error_label(row)->isHidden());
        section.set_field_visible(section.field(row), true);
        section.set_presentation(value, platform_profile::desktop_qt);
        QCOMPARE(first->minimumHeight(), 25);
        QCOMPARE(second->minimumHeight(), 0);
        QCOMPARE(
            section.row_error(row), QStringLiteral("Host validation failed")
        );
        section.set_row_error(row, {});
    }
}

void shared_ui_tests::editor_scroll_retains_draft_and_footer() {
    editor_panel panel;
    auto* draft = new QLineEdit(QStringLiteral("same draft"));
    panel.set_content(draft);
    panel.resize(500, 300);
    panel.show();
    draft->setFocus();
    for (int i = 0; i < 3; ++i) {
        panel.set_scrollable(true);
        auto* scroll = panel.findChild<QScrollArea*>();
        QVERIFY(scroll);
        QCOMPARE(scroll->widget(), draft);
        QVERIFY(!scroll->isAncestorOf(panel.buttons()));
        panel.set_scrollable(false);
        QCOMPARE(panel.content(), draft);
        QCOMPARE(draft->text(), QStringLiteral("same draft"));
        QCOMPARE(draft->parentWidget(), &panel);
    }
    auto* owner = new editor_panel;
    owner->set_scrollable(true);
    QPointer<QLineEdit> retired = new QLineEdit;
    owner->set_content(retired);
    owner->set_content(new QLineEdit);
    delete owner; // teardown before DeferredDelete must own both widgets
    QVERIFY(retired.isNull());
}

void shared_ui_tests::adaptive_surface_android_uses_touch_window() {
    QWidget home;
    auto* input = new QLineEdit(QStringLiteral("exact draft"), &home);
    input->setMinimumWidth(220);
    apply_presentation(
        home, { material::system, platform_profile::android, {} }
    );
    adaptive_surface surface(home, *input);
    surface.set_preferred_focus(input);
    home.resize(90, 80);
    home.show();
    surface.place_in(home.rect());
    QVERIFY(surface.trigger()->isVisible());
    QVERIFY(surface.trigger()->height() >= 48);
    QVERIFY(surface.trigger()->width() >= 48);
    surface.trigger()->click();
    QVERIFY(surface.window());
    QVERIFY(surface.window()->isMaximized());
    QCOMPARE(presentation_for(*input).profile, platform_profile::android);
    auto* close = surface.window()->findChild<QDialogButtonBox*>()->button(
        QDialogButtonBox::Close
    );
    QVERIFY(close->minimumHeight() >= 48);
    surface.window()->reject();
    QCOMPARE(input->parentWidget(), &home);
    QCOMPARE(input->text(), QStringLiteral("exact draft"));
    QVERIFY(!surface.window());
    apply_presentation(
        home, { material::system, platform_profile::desktop_qt, {} }
    );
    surface.place_in(home.rect());
    QCOMPARE(surface.trigger()->minimumSize(), QSize(0, 0));
}

void shared_ui_tests::editor_footer_follows_platform() {
    QWidget home;
    auto* column = new QVBoxLayout(&home);
    auto* panel = new editor_panel(&home);
    column->addWidget(panel);
    auto* content = new QWidget;
    auto* fields = new QVBoxLayout(content);
    auto* draft = new QLineEdit(QStringLiteral("same draft"));
    fields->addWidget(draft);
    auto* nested = new editor_panel(content);
    fields->addWidget(nested);
    apply_presentation(
        *nested, { material::system, platform_profile::desktop_qt, {} }
    );
    const auto nested_native
        = nested->buttons()->button(QDialogButtonBox::Ok)->minimumHeight();
    panel->set_content(content);
    home.resize(320, 640);
    home.show();
    auto* ok = panel->buttons()->button(QDialogButtonBox::Ok);
    const auto native = ok->minimumHeight();
    apply_presentation(
        home, { material::system, platform_profile::android, {} }
    );
    QTRY_VERIFY(ok->height() >= 48);
    QCOMPARE(
        nested->buttons()->button(QDialogButtonBox::Ok)->minimumHeight(),
        nested_native
    );
    auto* late = panel->buttons()->addButton(
        QStringLiteral("Later"), QDialogButtonBox::ActionRole
    );
    QTRY_VERIFY(late->height() >= 48);
    QSignalSpy accepted(panel, &editor_panel::accept_requested);
    ok->click();
    QCOMPARE(accepted.size(), 1);
    QCOMPARE(draft->text(), QStringLiteral("same draft"));
    apply_presentation(
        home, { material::system, platform_profile::desktop_qt, {} }
    );
    QTRY_COMPARE(ok->minimumHeight(), native);
    QCOMPARE(late->minimumHeight(), 0);
}
